# Changelog

## v3.0.0 - 2026-12-15
- removed appendCharToBuffer
- added logVPrintTo, logVPrintlnTo, logVPrintLevelTo
- fixed build errors and made `va_list` handling portable (`va_copy`)
- removed `%n` support (it wrote through caller-supplied pointers)
- unsupported or unknown format specifiers (e.g. `%ls`, `%1$d`) are now printed literally and all later specifiers in that message are printed literally too, so arguments are never misread
- each log line (prefix, message, newline) is built in one buffer and sent with a single `write()` so lines from different tasks do not interleave
- messages longer than the buffer now end in `...`
- `%b` now honors length modifiers (`%b`/`%hhb` = 8 bits, `%hb` = 16, `%lb` = `long`, `%llb` = 64), plus `-`/`0` flags and width
- added `LOGGER_ENABLE_DEBUG` to enable `LOGD`; the `DEBUG` macro still works
- **Breaking:** the platform `vsnprintf()` is now the default formatter; the custom formatter with `%b` is opt-in with the `LOGGER_ENABLE_BINARY` build flag (`LOGGER_USE_SIMPLE_VSNPRINTF` is obsolete)
- formatted directly into the line buffer: no 256-byte chunk buffer, total stack per call drops from about 600 bytes to the line buffer size
- added configurable `LOGGER_BUFFER_SIZE` (defaults: 96 on AVR, 128 on ESP8266, 256 elsewhere)
- added flash-string (`F()`) overloads of all `logPrint*`/`logVPrint*` functions; on AVR and ESP8266 the `LOGx` macros now keep format strings and level names in flash (`LOGGER_USE_FLASH_STRINGS`, the format must be a string literal)
- log functions now carry `printf` format attributes for compile-time checks unless `LOGGER_ENABLE_BINARY` is set
- added examples (`BasicLogging`, `CustomOutput`, `WrapperFunction`, `BinaryOutput`) and host-side tests in `extras/tests` (`run_tests.sh`)
- keywords, library description and README license link updated
- `logSetLevel()` clamps its argument to `LOG_LEVEL_DEBUG..LOG_LEVEL_NONE`

## v2.2.1 - 2026-08-01
- Added destination-explicit `logVPrintLevellnTo()` so a library can format to a supplied `Print` without reading or changing the global logger output.

## v2.2.0 - 2026-08-01
- Changed `LOG_LEVEL_*` macro values to match NimBLE/Mynewt (`DEBUG` = 0 through `NONE` = 5) to avoid macro redefinition warnings when both libraries are included.
- Inverted logger threshold comparisons so named log levels keep the same runtime behavior: `DEBUG` prints all enabled levels, `INFO` prints info/warn/error, `WARN` prints warn/error, `ERROR` prints error only, and `NONE` prints nothing.
- Added `LOG_LEVEL_CRITICAL` for compatibility with NimBLE/Mynewt level names.
- Migration note: code using raw numeric log levels or direct numeric comparisons should switch to the named `LOG_LEVEL_*` constants.

## v2.1.1 - 2026-07-31
- Added configurable `Print` output with `logSetOutput()` and `logGetOutput()`, while keeping `Serial` as the default.
- Added `logSetLevel()` and `logGetLevel()` as the preferred log-level API while preserving direct `currentLogLevel` compatibility.
- Added `logVPrint*()` variants for callers that already manage `va_list` arguments.
- Added optional `LOGGER_USE_SIMPLE_VSNPRINTF` support for builds that prefer the platform formatter over the custom `%b` implementation.
- Updated Arduino library metadata, keywords, and README examples for the new APIs and Arduino Library Manager compatibility.

## v2.0.0 - 2026-03-13
- Restored standard `printf` formatting while keeping `%b` as a custom 8-bit binary formatter.
- Replaced the duplicated formatter with one bounded implementation to avoid truncation-related memory corruption.
- Aligned `USE_AUDIO_LOGGING` so the library can coexist with the Arduino Audio logging macros.

## v1.0.0 - 2025-02-24
- First release.
