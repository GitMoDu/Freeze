#ifndef _TEMPERATURE_TASK_h
#define _TEMPERATURE_TASK_h

#include <Arduino.h>
#include <TScheduler.hpp>
#include <InertiaDrivers.h>
#include "../Device.h"
#include "../ProjectConstants.h"
#include "../TemperatureValue.h"

using TemperatureBus = Inertia::Drivers::HardwareInterface::OneWire::BitBangDriver<Device::Pins::TemperatureData>;
using TemperatureBusError = Inertia::Drivers::HardwareInterface::OneWire::Error;
using TemperatureSensor = Inertia::Drivers::Temperature::Ds18b20::Driver<TemperatureBus>;
using TemperatureError = Inertia::Drivers::Temperature::Ds18b20::Error;
static_assert(ProjectConstants::TemperatureSamplingPeriod >= TemperatureSensor::ConversionMillis, "Temperature sampling period must allow a full DS18B20 conversion.");
static_assert(ProjectConstants::TemperatureTaskPeriod > 0, "Temperature task period must be positive.");
static_assert(Device::Pins::TemperatureData != UINT8_MAX, "Set Device::Pins::TemperatureData in Device.h for the DS18B20.");

class TemperatureTask : public TS::Task
{
private:
	using PublishCallback = bool (*)(int16_t);
	TemperatureBus& Bus;
	TemperatureSensor& Sensor;
	PublishCallback Publish;
	uint32_t LastStart = 0;
	bool Started = false;
	bool BusStarted = false;
	bool Pending = false;
#if defined(SERIAL_LOG)
	uint32_t LastReport = 0;
	bool ReportNeeded = true;
	bool HasReading = false;
	int16_t LatestReading = 0;
	TemperatureError LastError = TemperatureError::None;
	TemperatureBusError LastBusError = TemperatureBusError::None;

	void ReportStatus(const uint32_t now)
	{
		if (!ReportNeeded && static_cast<uint32_t>(now - LastReport) < ProjectConstants::TemperatureLogPeriod) return;
		LastReport = now;
		ReportNeeded = false;
		Serial.print(F("DS18B20 pin "));
		Serial.print(Device::Pins::TemperatureData);
		if (LastError != TemperatureError::None || LastBusError != TemperatureBusError::None)
		{
			if (LastError != TemperatureError::None)
			{
				Serial.print(F(": error "));
				switch (LastError)
				{
				case TemperatureError::NoPresence: Serial.print(F("no presence")); break;
				case TemperatureError::NotReady: Serial.print(F("conversion not ready")); break;
				case TemperatureError::Checksum: Serial.print(F("scratchpad CRC")); break;
				case TemperatureError::InvalidReading: Serial.print(F("invalid reading")); break;
				case TemperatureError::Transport: Serial.print(F("bus transfer failed")); break;
				default: Serial.print(F("unknown")); break;
				}
			}
			if (LastBusError != TemperatureBusError::None)
			{
				Serial.print(F("; OneWire error: "));
				switch (LastBusError)
				{
				case TemperatureBusError::NotStarted: Serial.print(F("not started")); break;
				case TemperatureBusError::InvalidPin: Serial.print(F("invalid pin")); break;
				case TemperatureBusError::NoPresence: Serial.print(F("no presence (check wiring/pull-up)")); break;
				case TemperatureBusError::StuckLow: Serial.print(F("stuck low (check wiring/pull-up)")); break;
				default: Serial.print(F("unknown")); break;
				}
			}
			Serial.println();
		}
		else if (HasReading)
		{
			char text[Temperature::TextCapacity];
			Temperature::Format(LatestReading, text);
			Serial.print(F(": "));
			Serial.print(text);
			Serial.println(F(" C"));
		}
		else Serial.println(F(": waiting for first reading"));
	}

	void SetStatus(const TemperatureError error, const TemperatureBusError busError)
	{
		if (LastError != error || LastBusError != busError) ReportNeeded = true;
		LastError = error;
		LastBusError = busError;
	}
#endif

public:
	TemperatureTask(TS::Scheduler& scheduler, TemperatureBus& bus, TemperatureSensor& sensor, PublishCallback publish)
		: TS::Task(ProjectConstants::TemperatureTaskPeriod, TASK_FOREVER, &scheduler, false), Bus(bus), Sensor(sensor), Publish(publish) {}

	bool Callback() override
	{
		const uint32_t now = millis();
		if (Pending && static_cast<uint32_t>(now - LastStart) >= TemperatureSensor::ConversionMillis)
		{
			Pending = false;
			int16_t raw = 0;
			if (Sensor.Read(raw))
			{
				const int16_t centiDegrees = Temperature::FromSixteenths(raw);
				if (!Publish(centiDegrees)) return false;
#if defined(SERIAL_LOG)
				if (!HasReading) ReportNeeded = true;
				HasReading = true;
				LatestReading = centiDegrees;
				SetStatus(TemperatureError::None, TemperatureBusError::None);
#endif
			}
#if defined(SERIAL_LOG)
			else SetStatus(Sensor.GetError(), Bus.GetError());
#endif
		}
		if (!Pending && (!Started || static_cast<uint32_t>(now - LastStart) >= ProjectConstants::TemperatureSamplingPeriod))
		{
			Started = true;
			if (!BusStarted) BusStarted = Bus.Start();
			if (BusStarted) Pending = Sensor.BeginConversion();
			LastStart = millis();
#if defined(SERIAL_LOG)
			if (!BusStarted) SetStatus(TemperatureError::None, Bus.GetError());
			else if (!Pending) SetStatus(Sensor.GetError(), Bus.GetError());
#endif
		}
#if defined(SERIAL_LOG)
		ReportStatus(millis());
#endif
		return true;
	}
};

#endif
