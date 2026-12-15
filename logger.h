#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>
#include <stdarg.h>
#include <stdint.h>

// ---------------------------------------------------------------------------
// Build options (define via build flags, e.g. -DLOGGER_ENABLE_BINARY)
//
//   LOGGER_ENABLE_BINARY      Use the built-in formatter that adds %b (binary output).
//                             Default: off, the platform vsnprintf() is used instead
//                             (smaller, and the compiler can check format strings).
//   LOGGER_BUFFER_SIZE        Size in bytes of the per-call line buffer on the stack.
//                             Default: 96 on AVR, 128 on ESP8266, 256 otherwise.
//   LOGGER_USE_FLASH_STRINGS  Keep the LOGx() format strings and level names in flash via F().
//                             Default: 1 on AVR and ESP8266, 0 elsewhere. When on, the
//                             format argument of LOGE/LOGW/LOGI/LOGD/LOGIS/LOGIC/LOGIE must be a
//                             string literal. Set to 0 to pass a variable instead.
//   LOGGER_ENABLE_DEBUG       Compile LOGD (the legacy DEBUG macro is still honored).
// ---------------------------------------------------------------------------

#ifndef LOGGER_USE_FLASH_STRINGS
    #if defined(__AVR__) || defined(ESP8266)
        #define LOGGER_USE_FLASH_STRINGS 1
    #else
        #define LOGGER_USE_FLASH_STRINGS 0
    #endif
#endif

#if LOGGER_USE_FLASH_STRINGS
    #define LOGGER_STR(x) F(x)
#else
    #define LOGGER_STR(x) x
#endif

// printf-style compile-time checking (not possible with the custom %b formatter)
#if defined(__GNUC__) && !defined(LOGGER_ENABLE_BINARY)
    #define LOGGER_PRINTF(fmt, args) __attribute__((format(printf, fmt, args)))
#else
    #define LOGGER_PRINTF(fmt, args)
#endif

#ifndef USE_AUDIO_LOGGING

// Current log level. Prefer logSetLevel() in new sketches.
extern int currentLogLevel;

// Log levels. Values match NimBLE/Mynewt to avoid macro redefinition warnings.
#define LOG_LEVEL_DEBUG    (0)
#define LOG_LEVEL_INFO     (1)
#define LOG_LEVEL_WARN     (2)
#define LOG_LEVEL_ERROR    (3)
#define LOG_LEVEL_CRITICAL (4)
#define LOG_LEVEL_NONE     (5)

// Log level configuration. Defaults to DEBUG. Values are clamped to DEBUG..NONE.
void logSetLevel(int level);
int logGetLevel();

// Macros for logging
#define LOGE(fmt, ...) do { if (currentLogLevel <= LOG_LEVEL_ERROR) logPrintLevelln(LOGGER_STR("ERROR"), LOGGER_STR(fmt), ##__VA_ARGS__); } while (0)
#define LOGW(fmt, ...) do { if (currentLogLevel <= LOG_LEVEL_WARN)  logPrintLevelln(LOGGER_STR("WARN"),  LOGGER_STR(fmt), ##__VA_ARGS__); } while (0)
#define LOGI(fmt, ...) do { if (currentLogLevel <= LOG_LEVEL_INFO)  logPrintLevelln(LOGGER_STR("INFO"),  LOGGER_STR(fmt), ##__VA_ARGS__); } while (0)

// LOGD is compiled in only when LOGGER_ENABLE_DEBUG is defined (the legacy DEBUG macro is
// still honored). Otherwise LOGD expands to nothing and logSetLevel(LOG_LEVEL_DEBUG) has no
// effect on it.
#if defined(LOGGER_ENABLE_DEBUG) || defined(DEBUG)
    #define LOGD(fmt, ...) do { if (currentLogLevel <= LOG_LEVEL_DEBUG) logPrintLevelln(LOGGER_STR("DEBUG"), LOGGER_STR(fmt), ##__VA_ARGS__); } while (0)
#else
    #define LOGD(...) do { } while (0)
#endif

// Continuous info logging on the same line with multiple calls
#define LOGIS(fmt, ...) do { if (currentLogLevel <= LOG_LEVEL_INFO) logPrintLevel(LOGGER_STR("INFO"), LOGGER_STR(fmt), ##__VA_ARGS__); } while (0)
#define LOGIC(fmt, ...) do { if (currentLogLevel <= LOG_LEVEL_INFO) logPrint(LOGGER_STR(fmt), ##__VA_ARGS__); } while (0)
#define LOGIE(fmt, ...) do { if (currentLogLevel <= LOG_LEVEL_INFO) logPrintln(LOGGER_STR(fmt), ##__VA_ARGS__); } while (0)

#endif // USE_AUDIO_LOGGING

// Simple log macros (arguments are passed through unchanged; wrap the format in F() to keep it in flash)
#define LOG(...) logPrint(__VA_ARGS__)
#define LOGln(...) logPrintln(__VA_ARGS__)

// Output stream configuration. Defaults to Serial.
void logSetOutput(Print& output);
Print& logGetOutput();

// Functions to print log messages
void logPrintLevel(const char* level, const char* format, ...)   LOGGER_PRINTF(2, 3);
void logPrintLevelln(const char* level, const char* format, ...) LOGGER_PRINTF(2, 3);
void logPrint(const char* format, ...)                           LOGGER_PRINTF(1, 2);
void logPrintln(const char* format, ...)                         LOGGER_PRINTF(1, 2);

void logVPrint(const char* format, va_list args)                           LOGGER_PRINTF(1, 0);
void logVPrintln(const char* format, va_list args)                         LOGGER_PRINTF(1, 0);
void logVPrintLevel(const char* level, const char* format, va_list args)   LOGGER_PRINTF(2, 0);
void logVPrintLevelln(const char* level, const char* format, va_list args) LOGGER_PRINTF(2, 0);

void logVPrintTo(Print& output, const char* format, va_list args)                            LOGGER_PRINTF(2, 0);
void logVPrintlnTo(Print& output, const char* format, va_list args)                          LOGGER_PRINTF(2, 0);
void logVPrintLevelTo(Print& output, const char* level, const char* format, va_list args)    LOGGER_PRINTF(3, 0);
void logVPrintLevellnTo(Print& output, const char* level, const char* format, va_list args)  LOGGER_PRINTF(3, 0);

// Flash-string overloads (F("...")). On AVR and ESP8266 the strings stay in flash; on other
// platforms F() is a plain pointer and these behave like the overloads above.
// When a level is given, the level and the format must both be flash strings.
void logPrintLevel(const __FlashStringHelper* level, const __FlashStringHelper* format, ...);
void logPrintLevelln(const __FlashStringHelper* level, const __FlashStringHelper* format, ...);
void logPrint(const __FlashStringHelper* format, ...);
void logPrintln(const __FlashStringHelper* format, ...);

void logVPrint(const __FlashStringHelper* format, va_list args);
void logVPrintln(const __FlashStringHelper* format, va_list args);
void logVPrintLevel(const __FlashStringHelper* level, const __FlashStringHelper* format, va_list args);
void logVPrintLevelln(const __FlashStringHelper* level, const __FlashStringHelper* format, va_list args);

void logVPrintTo(Print& output, const __FlashStringHelper* format, va_list args);
void logVPrintlnTo(Print& output, const __FlashStringHelper* format, va_list args);
void logVPrintLevelTo(Print& output, const __FlashStringHelper* level, const __FlashStringHelper* format, va_list args);
void logVPrintLevellnTo(Print& output, const __FlashStringHelper* level, const __FlashStringHelper* format, va_list args);

// Binary conversion function (buffer must hold at least 9 bytes)
void uint8ToBinaryString(char *buffer, uint8_t value);

#endif // LOGGER_H
