#ifndef _ESP32_ONE_WIRE_BUS_h
#define _ESP32_ONE_WIRE_BUS_h

#include <Arduino.h>
#include <OneWire.h>
#include <Components/HardwareInterface/OneWire/Model.h>

namespace Device
{
	template<uint8_t DataPin>
	class Esp32OneWireBus
	{
		using Error = Inertia::Components::HardwareInterface::OneWire::Error;
		OneWire Wire;
		bool Started = false;
		Error LastError = Error::NotStarted;

		bool Ready()
		{
			if (!Started) { LastError = Error::NotStarted; return false; }
			if (digitalRead(DataPin) == LOW) { LastError = Error::StuckLow; return false; }
			LastError = Error::None;
			return true;
		}

	public:
		static_assert(DataPin < 34, "OneWire requires an output-capable ESP32 GPIO.");

		Error GetError() const { return LastError; }

		bool Start()
		{
			Wire.begin(DataPin);
			Started = true;
			delayMicroseconds(10);
			if (!Ready()) { Started = false; return false; }
			return true;
		}

		void Stop()
		{
			if (Started) pinMode(DataPin, INPUT);
			Started = false;
			LastError = Error::NotStarted;
		}

		bool Reset()
		{
			if (!Ready()) return false;
			const bool presence = Wire.reset() != 0;
			if (!Ready()) return false;
			LastError = presence ? Error::None : Error::NoPresence;
			return presence;
		}

		bool Write(const uint8_t value)
		{
			if (!Ready()) return false;
			Wire.write(value);
			return Ready();
		}

		bool Read(uint8_t& value)
		{
			if (!Ready()) return false;
			const uint8_t result = Wire.read();
			if (!Ready()) return false;
			value = result;
			return true;
		}

		bool WriteBit(const uint8_t value)
		{
			if (!Ready()) return false;
			Wire.write_bit(value);
			pinMode(DataPin, INPUT);
			return Ready();
		}

		bool ReadBit(uint8_t& value)
		{
			if (!Ready()) return false;
			const uint8_t result = Wire.read_bit();
			if (!Ready()) return false;
			value = result;
			return true;
		}
	};
}

#endif
