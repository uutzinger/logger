# Logger Library for Embedded Systems such as Arduino

Logger provides simple logging (`Print` output macros, defaulting to `Serial`) with:

- `LOG`
- `LOGln` 
- `LOGI` (Info)
- `LOGW` (Warning)
- `LOGE` (Error)
- `LOGD` (Debug, only if `LOGGER_ENABLE_DEBUG` (or legacy `DEBUG`) is defined)
- `LOGIS`, `LOGIC`, `LOGIE`

functions.

By default the platform `vsnprintf()` is used, so the usual `printf` specifiers work (what is available depends on the platform, e.g. AVR has no `%f` unless the sketch links the full printf library). With GCC the log functions are checked against their format strings at compile time.

The optional `%b` specifier (see *Build options*) prints a fixed-width binary string: 8 bits by default (`%b`, `%hhb`), `%hb` = 16 bits, `%lb` = `long`, `%llb` = 64 bits. It supports the `-` and `0` flags and a width, e.g. `%016hb`. With this formatter `%n` and unsupported specifiers (e.g. `%ls`, `%1$d`) are printed literally, along with every later specifier in that message.

Each line is built in one buffer and written with a single `write()`. Lines longer than the buffer end in `...`.

In your main program you set the level with: 
```
logSetLevel(LOG_LEVEL_DEBUG);
```
or any of the following `LOG_LEVEL_INFO`, `LOG_LEVEL_WARN`, `LOG_LEVEL_ERROR`, `LOG_LEVEL_NONE`
and then you can log with the `LOG` functions. 

If the current level is `INFO`, `WARNING` and `ERROR` messages will also be printed. If it is level `NONE`, no logging will occur.
The `LOG_LEVEL_*` macro values match NimBLE/Mynewt (`DEBUG` is `0`, `NONE` is `5`) to avoid redefinition warnings when both libraries are used. Use the named constants rather than raw numbers.

`LOG` and `LOGln` omit `[LOG LEVEL]` in the output, and it will occur regardless of the current log level.

Existing sketches that assign `currentLogLevel` directly continue to work, but `logSetLevel()` is the preferred API for new code.

By default logs are written to `Serial`. To write to another Arduino `Print` implementation, such as BLESerial, set the output once:
```
logSetOutput(bleSerial);
LOGI("Logging over BLE");
```

Libraries that already manage a `va_list` can format a leveled line directly to
any `Print`, without reading or changing the global output, using
`logVPrintLevellnTo()`.

In your program if you set
```
#define DEBUG
```
LOGD will be compiled into the program and if its not set it will be omitted. This will reduce the overhead once only INFO, WARNING or ERROR logging is wanted.

If you use the `Arduino Audio library` and want to avoid conflicts with its `LOGE`, `LOGI`, `LOGW`, and related macros, define
```
#define USE_AUDIO_LOGGING
```
before including `logger.h`. In that mode `LOG`, `LOGln`, `logPrint`, and `logPrintln` remain available, but the level macros, level constants, `currentLogLevel`, `logSetLevel()`, and `logGetLevel()` are not declared by this library.

# Implementation
The library uses compact macros as log-level gates. This avoids formatting the log text when the log level is not met.

# Build options
These options affect `logger.cpp`, which is compiled separately from your sketch, so set them as compiler flags (PlatformIO `build_flags`, or Arduino `compiler.cpp.extra_flags` / `build.extra_flags`), not with `#define` in the sketch.

| Option | Default | Effect |
|---|---|---|
| `LOGGER_ENABLE_BINARY` | off | Use the built-in formatter that adds `%b`. Costs about 4 KB flash on AVR and disables compile-time format checking. Without it the platform `vsnprintf()` is used. |
| `LOGGER_BUFFER_SIZE` | 96 (AVR), 128 (ESP8266), 256 (others) | Bytes of stack used for each log line. Longer lines are truncated with `...`. |
| `LOGGER_USE_FLASH_STRINGS` | 1 on AVR/ESP8266, 0 elsewhere | `LOGE/LOGW/LOGI/LOGD/LOGIS/LOGIC/LOGIE` keep their format string and level name in flash with `F()`. The format must then be a string literal; set to `0` to pass a variable. |
| `LOGGER_ENABLE_DEBUG` | off | Compile `LOGD` (legacy `DEBUG` also works). |

`LOG()`/`LOGln()` pass their arguments through unchanged. Use `LOG(F("text %d\n"), value)` to keep their format string in flash. The flash-string overloads of `logPrint*`/`logVPrint*` need both level and format to be `F()` strings when a level is given.

On AVR/ESP8266 with `LOGGER_ENABLE_BINARY`, a flash format string is copied to the stack (`LOGGER_BUFFER_SIZE` bytes) before parsing.

Migration from v2.x: `%b` now needs `-DLOGGER_ENABLE_BINARY`, and the old `LOGGER_USE_SIMPLE_VSNPRINTF` is no longer needed (simple `vsnprintf()` is the default).

# Installation
url=https://github.com/uutzinger/logger
or use the Arduino library manager.

# Examples
See the `examples` folder: `BasicLogging`, `CustomOutput`, `WrapperFunction` and `BinaryOutput`.

Host-side tests (no hardware needed) live in `extras/tests`; run `extras/tests/run_tests.sh`.

# Example Use
```
/////////////////////////////////////////////////////////////////////////////////////////
// Example Program using Logger
/////////////////////////////////////////////////////////////////////////////////////////

#include <Arduino.h>
#include <logger.h>

/////////////////////////////////////////////////////////////////////////////////////////
// Select the  default log level, you can change this at runtime also
// #define LOG_LEVEL LOG_LEVEL_NONE 
// #define LOG_LEVEL LOG_LEVEL_ERROR
// #define LOG_LEVEL LOG_LEVEL_WARN 
#define LOG_LEVEL LOG_LEVEL_INFO 
// #define LOG_LEVEL LOG_LEVEL_DEBUG
//
#define BAUDRATE 500000 // Up to 2,000,000 on ESP32, however more than 500 kBaud might be unreliable
/////////////////////////////////////////////////////////////////////////////////////////

...

void setup()
{
  logSetLevel(LOG_LEVEL);

  Serial.begin(BAUDRATE);
  while ( !Serial ){ delay(100); }

  // Optional: route logs to any Print target instead of Serial.
  // logSetOutput(bleSerial);

  LOGI("mySensor");
  ...

  LOGI("Reading AFE Info");
  while (!mySensor.readInfo()){
    LOGE("Sensor: failed to read ID, please make sure all the pins are connected");
    delay(1000);
  }

  LOGI("Initializing  ...");
  mySensor.begin();
}

void loop() {
    data = mySensor.get ...;    
    LOGln("Data: %ld", data);
}

```
# Dependencies
None

# Contributing
OpenAI Codex

# License

See [License](License.txt).
