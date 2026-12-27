/*
*/

#define SERIAL_LOG // Enable serial logging.
#define DEBUG // Extra serial logging for debug builds.

#ifndef USE_MOCK_TEMPERATURE
#define USE_MOCK_TEMPERATURE 0 // Set to 1 to use mock sensor readings.
#endif

#ifndef USE_MOCK_BATTERY
#define USE_MOCK_BATTERY 1 // Set to 0 when supplying real battery readings.
#endif

//#define USE_DYNAMIC_FRAME_BUFFER // Enable dynamic allocation of framebuffer.

#if !defined(ARDUINO_ARCH_AVR)
#define USE_DOUBLE_FRAME_BUFFER // Enable double framebuffer.
#endif

//#define USE_FPS_DISPLAY // Enable FPS display module.
#define USE_PERFORMANCE_LOG_TASK // Enable performance logging task.

#define INTEGERGLASS_PERFORMANCE_LOG // Enable performance logging for INTEGERGLASS engine.
//#define INTEGERGLASS_PERFORMANCE_LOG_DETAIL // Enable detailed performance logging for INTEGERGLASS engine.

#define _TASK_OO_CALLBACKS
#include <TScheduler.hpp>

// INTEGERGLASS display engine and modules.
#include <IntegerGlassDisplayEngine.h>
#include <IntegerGlassModules.h>

// platform and display configuration.
#include "DisplayConfiguration.h"
#include "ProjectConstants.h"

#if USE_MOCK_TEMPERATURE
#include "Tasks/MockTemperatureTask.h"
#else
#include "Tasks/TemperatureTask.h"
#endif
#if USE_MOCK_BATTERY
#include "Tasks/MockBatteryTask.h"
#else
#include "Tasks/BatteryTask.h"
#endif

// Custom renderers with auto-layout.
#include "Display/Screen.h"

// Process scheduler.
TS::Scheduler SchedulerBase{};
Battery::Data BatteryData{};

// Display communication instance.
auto& DisplayInterface(DisplayConfig::Interface());

// Screen driver instance.
ScreenDriverType ScreenDriver(DisplayInterface);

// In-memory frame-buffer. Optionally allocated dynamically. Double-buffering is also optional.
#if defined(USE_DYNAMIC_FRAME_BUFFER)
uint8_t* Buffer = nullptr;
// Frame buffer instance.
#if defined(USE_DOUBLE_FRAME_BUFFER)
uint8_t* Buffer2 = nullptr;
IntegerGlass::TemplateDoubleBufferedFramebuffer<FramebufferType> Framebuffer;
#else
FramebufferType Framebuffer;
#endif
#else
uint8_t Buffer[FramebufferType::BufferSize]{};
#if defined(USE_DOUBLE_FRAME_BUFFER)
uint8_t AltBuffer[FramebufferType::BufferSize]{};
IntegerGlass::TemplateDoubleBufferedFramebuffer<FramebufferType> Framebuffer(Buffer, AltBuffer);
#else
FramebufferType Framebuffer(Buffer);
#endif
#endif

// INTEGERGLASS display engine task.
IntegerGlass::DisplayEngineTask<FramebufferType, ScreenDriverType> DisplayEngine(
	SchedulerBase, Framebuffer, ScreenDriver, ProjectConstants::DisplayPeriod);

// The layout of the demos within the screen area.
struct Layout
{
	static constexpr IntegerGlass::pixel_t X() { return 0; }
	static constexpr IntegerGlass::pixel_t Y() { return 0; }
	static constexpr IntegerGlass::pixel_t Width() { return FramebufferType::FrameWidth; }
	static constexpr IntegerGlass::pixel_t Height() { return FramebufferType::FrameHeight; }
};


// Is the framebuffer monochrome? Will affect demo rendering.
static constexpr bool Monochrome = FramebufferType::ColorDepth == 1;

using DisplayViewType = Display::View<Layout, ProjectConstants::PlotMinimum, ProjectConstants::PlotMaximum>;
DisplayViewType::TemperatureDataType TemperatureData{};

#if defined(USE_FPS_DISPLAY)
// Wrap the demo view with FPS display, using the specified layout and demo view type.
using FpsCompositeViewType = IntegerGlass::Modules::FpsDisplay::View::CompositeWithFps<
	Layout,
	IntegerGlass::Modules::FpsDisplay::FpsDrawerPosition::TopLeft,
	DisplayViewType>;
#else
using FpsCompositeViewType = DisplayViewType;
#endif

// View adapter for the display engine, using the FPS composite view type.
using EngineViewType = IntegerGlass::Framework::View::ViewAdapter<FpsCompositeViewType>;

// View instance for the display engine, using the FPS composite view type.
EngineViewType DemoView{};

// Call from the cooperative scheduler with centi-degrees Celsius, not an interrupt.
bool PublishTemperature(const int16_t centiDegrees)
{
	return TemperatureData.Publish(centiDegrees);
}

#if USE_MOCK_TEMPERATURE
MockTemperatureTask MockTemperature(SchedulerBase, Display::Layout::History<Layout>::Width(), PublishTemperature);
#else
TemperatureBus SensorBus;
TemperatureSensor Sensor(SensorBus);
TemperatureTask SensorTask(SchedulerBase, SensorBus, Sensor, PublishTemperature);
#endif

// Level is normalized to 0-255. Call from the cooperative scheduler.
void PublishBattery(const uint8_t level, const bool charging)
{
	BatteryData.Publish(level, charging);
}

#if USE_MOCK_BATTERY
MockBatteryTask MockBattery(SchedulerBase, PublishBattery);
#else
BatteryTask RealBattery(SchedulerBase, BatteryData);
#endif

#if defined(USE_PERFORMANCE_LOG_TASK) // Optional performance logging task.
IntegerGlass::PerformanceLogTask<2000> EngineLog(SchedulerBase, DisplayEngine, Serial);
#endif

void BufferTaskCallback(void* parameter);

bool StartBacklight()
{
	if (Device::Pins::Backlight == UINT8_MAX)
	{
		if (DisplayConfig::BACKLIGHT != UINT8_MAX)
		{
			pinMode(DisplayConfig::BACKLIGHT, OUTPUT);
			digitalWrite(DisplayConfig::BACKLIGHT, HIGH);
		}
#if defined(SERIAL_LOG)
		else Serial.println(F("PWM backlight not configured."));
#endif
		return true;
	}
#if defined(ARDUINO_ARCH_STM32F1)
	const uint8_t pin = Device::Pins::Backlight;
	if (pin >= BOARD_NR_GPIO_PINS || PIN_MAP[pin].timer_device == nullptr || PIN_MAP[pin].timer_channel == 0
		|| pin == Device::Pins::TemperatureData || pin == DisplayConfig::CS || pin == DisplayConfig::DC
		|| pin == DisplayConfig::RESET || pin == BOARD_SPI1_MOSI_PIN || pin == BOARD_SPI1_MISO_PIN || pin == BOARD_SPI1_SCK_PIN)
	{
#if defined(SERIAL_LOG)
		Serial.println(F("Backlight PWM pin invalid or in use."));
#endif
		return false;
	}
	const uint8_t duty = ProjectConstants::BacklightDutyPercent;
	if (duty == 0 || duty == 100)
	{
		pinMode(pin, OUTPUT);
		digitalWrite(pin, (duty == 100) == Device::BacklightActiveHigh ? HIGH : LOW);
	}
	else
	{
		static_assert(ProjectConstants::BacklightPwmFrequencyHz > 0, "Backlight PWM frequency must be positive.");
		constexpr uint32_t frequency = ProjectConstants::BacklightPwmFrequencyHz;
		constexpr uint32_t ticks = frequency > 0 ? (F_CPU / frequency + ((F_CPU % frequency) >= (frequency / 2 + frequency % 2))) : 0;
		static_assert(ticks >= 100 && ticks <= 65536, "Backlight PWM frequency is outside the supported range.");
		const uint32_t activeTicks = (ticks * duty + 50u) / 100u;
		const uint16_t compare = static_cast<uint16_t>(Device::BacklightActiveHigh ? activeTicks : ticks - activeTicks);
		timer_dev* const timer = PIN_MAP[pin].timer_device;
		timer_pause(timer);
		timer_set_prescaler(timer, 0);
		timer_set_reload(timer, static_cast<uint16_t>(ticks - 1));
		pinMode(pin, PWM);
		timer_set_compare(timer, PIN_MAP[pin].timer_channel, compare);
		timer_generate_update(timer);
		timer_resume(timer);
	}
	return true;
#else
#if defined(SERIAL_LOG)
	Serial.println(F("Backlight PWM is unsupported on this platform."));
#endif
	return false;
#endif
}

void halt()
{
	// Clean up dynamic memory, if used.
#if defined(USE_DYNAMIC_FRAME_BUFFER)
	delete[] Buffer;
#if defined(USE_DOUBLE_FRAME_BUFFER)
	delete[] Buffer2;
#endif
#endif
#if defined(SERIAL_LOG)
	Serial.println(F("Startup failed."));
#endif
	while (true)
		;
}

void setup()
{
#if defined(SERIAL_LOG)
	Serial.begin(Device::SerialBaudRate);
#endif


#if defined(USE_DYNAMIC_FRAME_BUFFER)
	// Allocate memory and set frame buffer.
	Buffer = new uint8_t[FramebufferType::BufferSize]{};
	Framebuffer.SetBuffer(Buffer);
#if defined(USE_DOUBLE_FRAME_BUFFER)
	Buffer2 = new uint8_t[FramebufferType::BufferSize]{};
	Framebuffer.SetAltBuffer(Buffer2);
#endif
#else
	// Static buffer - nothing to do.
#endif

#if defined(USE_FPS_DISPLAY)
	DemoView.ViewInstance.template view<0>().Bind(TemperatureData, BatteryData);
#else
	DemoView.ViewInstance.Bind(TemperatureData, BatteryData);
#endif

#if USE_MOCK_TEMPERATURE
	MockTemperature.Callback();
	MockTemperature.enableDelayed(ProjectConstants::MockTemperatureSamplingPeriod);
#else
	SensorTask.Callback();
	SensorTask.enableDelayed(ProjectConstants::TemperatureTaskPeriod);
#endif

#if USE_MOCK_BATTERY
	MockBattery.Callback();
	MockBattery.enableDelayed(ProjectConstants::BatterySamplingPeriod);
#else
	RealBattery.Callback();
	RealBattery.enableDelayed(ProjectConstants::BatterySamplingPeriod);
#endif

	// Set the demo view as the drawer for the display engine.
	DisplayEngine.SetDrawer(&DemoView);

	if (!StartBacklight()) halt();

	// Initialize display communications.
	//DisplayInterface.begin();

	// Set I2C max clock speed for AVR platforms.
#if defined(ARDUINO_ARCH_AVR)
	Wire.setClock(Device::DisplayI2cClockHz);
#endif

	// Optional callback for RTOS driver variants.
	DisplayEngine.SetBufferTaskCallback(BufferTaskCallback);

	// Start INTEGERGLASS display engine.
	if (!DisplayEngine.Start())
	{
		halt();
	}

	// Set the Display Sync Type.
	DisplayEngine.SetSyncType(IntegerGlass::DisplaySyncType::Vrr);

#if defined(SERIAL_LOG)
#if defined(USE_PERFORMANCE_LOG_TASK) // Start performance logging task.
	EngineLog.Start();
#endif
#endif
}

void loop()
{
	SchedulerBase.execute();
}

void BufferTaskCallback(void* parameter)
{
	DisplayEngine.BufferTaskCallback(parameter);
}