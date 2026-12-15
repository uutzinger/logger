#include "logger.h"

#include <limits.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Line buffer size (stack, per call). Override with -DLOGGER_BUFFER_SIZE=N.
#ifndef LOGGER_BUFFER_SIZE
    #if defined(__AVR__)
        #define LOGGER_BUFFER_SIZE 96
    #elif defined(ESP8266)
        #define LOGGER_BUFFER_SIZE 128
    #else
        #define LOGGER_BUFFER_SIZE 256
    #endif
#endif
#if LOGGER_BUFFER_SIZE < 16
    #error "LOGGER_BUFFER_SIZE must be at least 16"
#endif

// Platforms where string literals live in flash and need special accessors.
#if defined(__AVR__) || defined(ESP8266)
    #define LOGGER_HAS_PROGMEM 1
#else
    #define LOGGER_HAS_PROGMEM 0
#endif

namespace {

static const size_t LOGGER_LINE_SIZE = LOGGER_BUFFER_SIZE;

// Appends up to `length` bytes; returns false if the data had to be truncated.
// The buffer is always left NUL terminated.
static bool appendToBuffer(char* buffer, size_t bufferSize, size_t& index, const char* data, size_t length) {
    if (bufferSize == 0) {
        return false;
    }
    if (length == 0) {
        return true;
    }

    size_t available = 0;
    if (index < (bufferSize - 1)) {
        available = (bufferSize - 1) - index;
    }

    size_t copyLength = length;
    if (copyLength > available) {
        copyLength = available;
    }

    if (copyLength > 0) {
        memcpy(buffer + index, data, copyLength);
        index += copyLength;
    }

    buffer[index] = '\0';
    return copyLength == length;
}

#if LOGGER_HAS_PROGMEM
// Same as appendToBuffer() for a NUL terminated string stored in flash.
static bool appendProgmemString(char* buffer, size_t bufferSize, size_t& index, const char* data) {
    if (bufferSize == 0) {
        return false;
    }

    size_t length = strlen_P(data);
    size_t available = 0;
    if (index < (bufferSize - 1)) {
        available = (bufferSize - 1) - index;
    }

    size_t copyLength = length;
    if (copyLength > available) {
        copyLength = available;
    }

    if (copyLength > 0) {
        memcpy_P(buffer + index, data, copyLength);
        index += copyLength;
    }

    buffer[index] = '\0';
    return copyLength == length;
}
#endif

static bool appendLevel(char* buffer, size_t bufferSize, size_t& index, const char* level, bool levelInFlash) {
#if LOGGER_HAS_PROGMEM
    if (levelInFlash) {
        return appendProgmemString(buffer, bufferSize, index, level);
    }
#else
    (void)levelInFlash;
#endif
    return appendToBuffer(buffer, bufferSize, index, level, strlen(level));
}

// ---------------------------------------------------------------------------
// Default formatter: platform vsnprintf()
// ---------------------------------------------------------------------------
#ifndef LOGGER_ENABLE_BINARY

// Formats into `buffer` (always NUL terminated). Returns true if the output was truncated.
static bool formatMessage(char* buffer, size_t bufferSize, const char* format, bool formatInFlash, va_list args) {
    if (bufferSize == 0) {
        return false;
    }

    buffer[0] = '\0';
    if (format == NULL) {
        return false;
    }

    int result;
#if LOGGER_HAS_PROGMEM
    if (formatInFlash) {
        result = vsnprintf_P(buffer, bufferSize, format, args);
    } else
#else
    (void)formatInFlash;
#endif
    {
        result = vsnprintf(buffer, bufferSize, format, args);
    }

    buffer[bufferSize - 1] = '\0';
    if (result < 0) {
        buffer[0] = '\0';
        return false;
    }
    return static_cast<size_t>(result) >= bufferSize;
}

#else  // LOGGER_ENABLE_BINARY

// ---------------------------------------------------------------------------
// Optional formatter with %b support (LOGGER_ENABLE_BINARY)
// ---------------------------------------------------------------------------

static const size_t LOGGER_FORMAT_SIZE = 32;

#if SIZE_MAX == UINT_MAX
typedef int logger_signed_size_t;
#elif SIZE_MAX == ULONG_MAX
typedef long logger_signed_size_t;
#elif defined(ULLONG_MAX) && (SIZE_MAX == ULLONG_MAX)
typedef long long logger_signed_size_t;
#else
typedef ptrdiff_t logger_signed_size_t;
#endif

enum LengthModifier {
    LENGTH_NONE,
    LENGTH_HH,
    LENGTH_H,
    LENGTH_L,
    LENGTH_LL,
    LENGTH_J,
    LENGTH_Z,
    LENGTH_T,
    LENGTH_CAPITAL_L
};

struct FormatSpecifier {
    const char* begin;
    const char* end;
    bool widthFromArg;
    bool precisionFromArg;
    LengthModifier length;
    char specifier;
};

static bool isDigitChar(char value) {
    return (value >= '0') && (value <= '9');
}

static bool parseFormatSpecifier(const char* format, FormatSpecifier& spec) {
    if ((format == NULL) || (*format != '%')) {
        return false;
    }

    const char* cursor = format + 1;
    spec.begin = format;
    spec.widthFromArg = false;
    spec.precisionFromArg = false;
    spec.length = LENGTH_NONE;
    spec.specifier = '\0';
    spec.end = format;

    while ((*cursor == '-') || (*cursor == '+') || (*cursor == ' ') || (*cursor == '#') || (*cursor == '0')) {
        ++cursor;
    }

    if (*cursor == '*') {
        spec.widthFromArg = true;
        ++cursor;
    } else {
        while (isDigitChar(*cursor)) {
            ++cursor;
        }
    }

    if (*cursor == '.') {
        ++cursor;
        if (*cursor == '*') {
            spec.precisionFromArg = true;
            ++cursor;
        } else {
            while (isDigitChar(*cursor)) {
                ++cursor;
            }
        }
    }

    if ((cursor[0] == 'h') && (cursor[1] == 'h')) {
        spec.length = LENGTH_HH;
        cursor += 2;
    } else if (*cursor == 'h') {
        spec.length = LENGTH_H;
        ++cursor;
    } else if ((cursor[0] == 'l') && (cursor[1] == 'l')) {
        spec.length = LENGTH_LL;
        cursor += 2;
    } else if (*cursor == 'l') {
        spec.length = LENGTH_L;
        ++cursor;
    } else if (*cursor == 'j') {
        spec.length = LENGTH_J;
        ++cursor;
    } else if (*cursor == 'z') {
        spec.length = LENGTH_Z;
        ++cursor;
    } else if (*cursor == 't') {
        spec.length = LENGTH_T;
        ++cursor;
    } else if (*cursor == 'L') {
        spec.length = LENGTH_CAPITAL_L;
        ++cursor;
    }

    if (*cursor == '\0') {
        return false;
    }

    spec.specifier = *cursor;
    spec.end = cursor + 1;
    return true;
}

static bool copySpecifierWithReplacement(char* destination, size_t destinationSize, const FormatSpecifier& spec, char replacementSpecifier) {
    if (destinationSize == 0) {
        return false;
    }

    size_t length = static_cast<size_t>(spec.end - spec.begin);
    if ((length == 0) || (length >= destinationSize)) {
        destination[0] = '\0';
        return false;
    }

    memcpy(destination, spec.begin, length);
    destination[length - 1] = replacementSpecifier;
    destination[length] = '\0';
    return true;
}

template <typename T>
static int formatValue(char* buffer, size_t bufferSize, const char* format, bool widthFromArg, bool precisionFromArg, int width, int precision, T value) {
    if (widthFromArg && precisionFromArg) {
        return snprintf(buffer, bufferSize, format, width, precision, value);
    }
    if (widthFromArg) {
        return snprintf(buffer, bufferSize, format, width, value);
    }
    if (precisionFromArg) {
        return snprintf(buffer, bufferSize, format, precision, value);
    }
    return snprintf(buffer, bufferSize, format, value);
}

// Custom %b: prints a fixed-width binary number. Width is set by the length modifier:
// none/hh = 8 bits, h = 16, l = sizeof(long) bits, ll = 64. Supports '-' and '0' flags
// and a width (digits or '*'). Precision is ignored.
// Writes at most outSize-1 characters plus a NUL and returns the untruncated length (like snprintf).
static int formatBinarySpecifier(char* out, size_t outSize, const FormatSpecifier& spec, int width, va_list& args) {
    unsigned int bits = 8;
    unsigned long long value = 0;

    switch (spec.length) {
        case LENGTH_H:
            bits = 16;
            value = static_cast<uint16_t>(va_arg(args, int));
            break;
        case LENGTH_L:
            bits = static_cast<unsigned int>(sizeof(long) * CHAR_BIT);
            value = static_cast<unsigned long long>(va_arg(args, unsigned long));
            break;
        case LENGTH_LL:
            bits = 64;
            value = va_arg(args, unsigned long long);
            break;
        case LENGTH_HH:
        case LENGTH_NONE:
        default:
            bits = 8;
            value = static_cast<uint8_t>(va_arg(args, int));
            break;
    }

    bool leftAlign = false;
    bool zeroPad = false;
    const char* cursor = spec.begin + 1;
    while ((*cursor == '-') || (*cursor == '+') || (*cursor == ' ') || (*cursor == '#') || (*cursor == '0')) {
        if (*cursor == '-') {
            leftAlign = true;
        } else if (*cursor == '0') {
            zeroPad = true;
        }
        ++cursor;
    }

    long fieldWidth = 0;
    if (spec.widthFromArg) {
        if (width < 0) {
            leftAlign = true;
            fieldWidth = -static_cast<long>(width);
        } else {
            fieldWidth = width;
        }
    } else {
        while (isDigitChar(*cursor)) {
            if (fieldWidth < 10000) {
                fieldWidth = (fieldWidth * 10) + (*cursor - '0');
            }
            ++cursor;
        }
    }
    if (fieldWidth > static_cast<long>(LOGGER_LINE_SIZE)) {
        fieldWidth = static_cast<long>(LOGGER_LINE_SIZE);  // the line can't be longer anyway
    }

    size_t pad = 0;
    if (static_cast<size_t>(fieldWidth) > bits) {
        pad = static_cast<size_t>(fieldWidth) - bits;
    }
    const size_t total = pad + bits;
    const char padChar = (zeroPad && !leftAlign) ? '0' : ' ';

    for (size_t i = 0; (i < total) && ((i + 1) < outSize); ++i) {
        char c;
        if (leftAlign) {
            c = (i < bits) ? 'x' : ' ';
        } else {
            c = (i < pad) ? padChar : 'x';
        }
        if (c == 'x') {
            const size_t bitIndex = leftAlign ? i : (i - pad);
            c = ((value >> (bits - 1 - bitIndex)) & 1ULL) ? '1' : '0';
        }
        out[i] = c;
    }
    if (outSize > 0) {
        out[(total < (outSize - 1)) ? total : (outSize - 1)] = '\0';
    }
    return static_cast<int>(total);
}

// True if formatOneSpecifier() can handle this conversion/length combination.
// Checked before any va_arg is consumed so unsupported specifiers cannot desynchronise the arguments.
static bool isSupportedSpecifier(const FormatSpecifier& spec) {
    switch (spec.specifier) {
        case 'd':
        case 'i':
        case 'u':
        case 'o':
        case 'x':
        case 'X':
            return spec.length != LENGTH_CAPITAL_L;
        case 'f':
        case 'F':
        case 'e':
        case 'E':
        case 'g':
        case 'G':
        case 'a':
        case 'A':
            return (spec.length == LENGTH_NONE) || (spec.length == LENGTH_L) || (spec.length == LENGTH_CAPITAL_L);
        case 'c':
        case 's':
        case 'p':
            return spec.length == LENGTH_NONE;
        case 'b':
            return (spec.length == LENGTH_NONE) || (spec.length == LENGTH_HH) || (spec.length == LENGTH_H) ||
                   (spec.length == LENGTH_L) || (spec.length == LENGTH_LL);
        default:
            return false;
    }
}

// Formats one specifier straight into `out` (no intermediate buffer). Returns the untruncated
// length like snprintf, or -1 on failure. Only call for specifiers accepted by isSupportedSpecifier().
static int formatOneSpecifier(char* out, size_t outSize, const FormatSpecifier& spec, va_list& args) {
    int width = 0;
    int precision = 0;
    char formatBuffer[LOGGER_FORMAT_SIZE];

    if (spec.specifier != 'b') {
        if (!copySpecifierWithReplacement(formatBuffer, sizeof(formatBuffer), spec, spec.specifier)) {
            return -1;
        }
    }

    if (spec.widthFromArg) {
        width = va_arg(args, int);
    }
    if (spec.precisionFromArg) {
        precision = va_arg(args, int);
    }

    const bool wa = spec.widthFromArg;
    const bool pa = spec.precisionFromArg;

    switch (spec.specifier) {
        case 'd':
        case 'i':
            switch (spec.length) {
                case LENGTH_HH:
                case LENGTH_H:
                case LENGTH_NONE:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, int));
                case LENGTH_L:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, long));
                case LENGTH_LL:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, long long));
                case LENGTH_J:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, intmax_t));
                case LENGTH_Z:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, logger_signed_size_t));
                case LENGTH_T:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, ptrdiff_t));
                default:
                    return -1;
            }

        case 'u':
        case 'o':
        case 'x':
        case 'X':
            switch (spec.length) {
                case LENGTH_HH:
                #if UCHAR_MAX <= INT_MAX
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, int));
                #else
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, unsigned int));
                #endif
                case LENGTH_H:
                #if USHRT_MAX <= INT_MAX
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, int));
                #else
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, unsigned int));
                #endif
                case LENGTH_NONE:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, unsigned int));
                case LENGTH_L:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, unsigned long));
                case LENGTH_LL:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, unsigned long long));
                case LENGTH_J:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, uintmax_t));
                case LENGTH_Z:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, size_t));
                case LENGTH_T:
                    return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, static_cast<size_t>(va_arg(args, ptrdiff_t)));
                default:
                    return -1;
            }

        case 'f':
        case 'F':
        case 'e':
        case 'E':
        case 'g':
        case 'G':
        case 'a':
        case 'A':
            if (spec.length == LENGTH_CAPITAL_L) {
                return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, long double));
            }
            return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, double));

        case 'c':
            return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, int));

        case 's': {
            const char* value = va_arg(args, const char*);
            if (value == NULL) {
                value = "(null)";
            }
            return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, value);
        }

        case 'p':
            return formatValue(out, outSize, formatBuffer, wa, pa, width, precision, va_arg(args, void*));

        case 'b':
            return formatBinarySpecifier(out, outSize, spec, width, args);

        default:
            return -1;
    }
}

// Formats a RAM format string into `buffer`. Returns true if the output was truncated.
static bool formatMessageRam(char* buffer, size_t bufferSize, const char* format, va_list args) {
    size_t index = 0;
    const char* cursor = format;
    bool truncated = false;
    // Once an unsupported specifier is seen the remaining arguments can no longer be
    // matched to specifiers, so all later specifiers are copied literally.
    bool argsValid = true;

    // va_list may decay to a pointer when passed as a parameter, so work on a local copy
    // that can be passed by reference.
    va_list argsCopy;
    va_copy(argsCopy, args);

    while ((*cursor != '\0') && (index < (bufferSize - 1))) {
        if (*cursor != '%') {
            size_t run = strcspn(cursor, "%");
            truncated |= !appendToBuffer(buffer, bufferSize, index, cursor, run);
            cursor += run;
            continue;
        }

        if (*(cursor + 1) == '%') {
            truncated |= !appendToBuffer(buffer, bufferSize, index, cursor, 1);
            cursor += 2;
            continue;
        }

        FormatSpecifier spec;
        if (!parseFormatSpecifier(cursor, spec)) {
            truncated |= !appendToBuffer(buffer, bufferSize, index, cursor, 1);
            ++cursor;
            continue;
        }

        if (!argsValid || !isSupportedSpecifier(spec)) {
            argsValid = false;
            truncated |= !appendToBuffer(buffer, bufferSize, index, spec.begin, static_cast<size_t>(spec.end - spec.begin));
            cursor = spec.end;
            continue;
        }

        const size_t remaining = bufferSize - index;  // >= 2 because of the loop condition
        int written = formatOneSpecifier(buffer + index, remaining, spec, argsCopy);
        if (written < 0) {
            argsValid = false;
            buffer[index] = '\0';
            truncated |= !appendToBuffer(buffer, bufferSize, index, spec.begin, static_cast<size_t>(spec.end - spec.begin));
        } else if (static_cast<size_t>(written) >= remaining) {
            truncated = true;
            index = bufferSize - 1;
            buffer[index] = '\0';
        } else {
            index += static_cast<size_t>(written);
        }

        cursor = spec.end;
    }

    va_end(argsCopy);

    if (*cursor != '\0') {
        truncated = true;
    }
    buffer[index] = '\0';
    return truncated;
}

#if LOGGER_HAS_PROGMEM
// The custom parser reads the format byte by byte, so a flash format is first copied to the
// stack. Kept in its own function so the extra stack is only used for flash formats.
static bool formatMessageFlash(char* buffer, size_t bufferSize, const char* format, va_list args) __attribute__((noinline));
static bool formatMessageFlash(char* buffer, size_t bufferSize, const char* format, va_list args) {
    char formatCopy[LOGGER_LINE_SIZE];
    strncpy_P(formatCopy, format, sizeof(formatCopy) - 1);
    formatCopy[sizeof(formatCopy) - 1] = '\0';
    bool truncated = formatMessageRam(buffer, bufferSize, formatCopy, args);
    if (strlen_P(format) >= sizeof(formatCopy)) {
        truncated = true;
    }
    return truncated;
}
#endif

// Formats into `buffer` (always NUL terminated). Returns true if the output was truncated.
static bool formatMessage(char* buffer, size_t bufferSize, const char* format, bool formatInFlash, va_list args) {
    if (bufferSize == 0) {
        return false;
    }

    buffer[0] = '\0';
    if (format == NULL) {
        return false;
    }

#if LOGGER_HAS_PROGMEM
    if (formatInFlash) {
        return formatMessageFlash(buffer, bufferSize, format, args);
    }
#else
    (void)formatInFlash;
#endif
    return formatMessageRam(buffer, bufferSize, format, args);
}

#endif  // LOGGER_ENABLE_BINARY

// ---------------------------------------------------------------------------
// Output
// ---------------------------------------------------------------------------

static Print* logOutput = NULL;

static Print& activeLogOutput() {
    if (logOutput != NULL) {
        return *logOutput;
    }
    return Serial;
}

// Builds "[LEVEL] message[\r\n]" in one buffer and sends it with a single write so lines
// from different tasks cannot interleave. Truncated messages end in "...".
static void writeLine(Print& output, const char* level, bool levelInFlash, const char* format, bool formatInFlash, va_list args, bool newline) {
    char buffer[LOGGER_LINE_SIZE];
    const size_t reserve = newline ? 2 : 0;
    const size_t limit = sizeof(buffer) - reserve;  // room for the message and its NUL
    size_t index = 0;
    bool truncated = false;

    buffer[0] = '\0';
    if (level != NULL) {
        truncated |= !appendToBuffer(buffer, limit, index, "[", 1);
        truncated |= !appendLevel(buffer, limit, index, level, levelInFlash);
        truncated |= !appendToBuffer(buffer, limit, index, "] ", 2);
    }

    truncated |= formatMessage(buffer + index, limit - index, format, formatInFlash, args);

    size_t length = strlen(buffer);
    if (truncated && (length >= 3)) {
        memcpy(buffer + length - 3, "...", 3);
    }
    if (newline) {
        buffer[length++] = '\r';
        buffer[length++] = '\n';
    }
    output.write(reinterpret_cast<const uint8_t*>(buffer), length);
}

static inline const char* flashChars(const __FlashStringHelper* text) {
    return reinterpret_cast<const char*>(text);
}

}  // namespace

#ifndef USE_AUDIO_LOGGING
int currentLogLevel = LOG_LEVEL_DEBUG; // Default log level

void logSetLevel(int level) {
    if (level < LOG_LEVEL_DEBUG) {
        level = LOG_LEVEL_DEBUG;
    } else if (level > LOG_LEVEL_NONE) {
        level = LOG_LEVEL_NONE;
    }
    currentLogLevel = level;
}

int logGetLevel() {
    return currentLogLevel;
}
#endif

void logSetOutput(Print& output) {
    logOutput = &output;
}

Print& logGetOutput() {
    return activeLogOutput();
}

void uint8ToBinaryString(char *buffer, uint8_t value) {
    for (int i = 7; i >= 0; i--) {
        buffer[7 - i] = ((value >> i) & 1) ? '1' : '0';
    }
    buffer[8] = '\0'; // Null-terminate the string
}

// --- va_list variants (RAM strings) ---------------------------------------

void logVPrintLevel(const char* level, const char* format, va_list args) {
    writeLine(activeLogOutput(), level, false, format, false, args, false);
}

void logVPrintLevelln(const char* level, const char* format, va_list args) {
    writeLine(activeLogOutput(), level, false, format, false, args, true);
}

void logVPrint(const char* format, va_list args) {
    writeLine(activeLogOutput(), NULL, false, format, false, args, false);
}

void logVPrintln(const char* format, va_list args) {
    writeLine(activeLogOutput(), NULL, false, format, false, args, true);
}

void logVPrintLevelTo(Print& output, const char* level, const char* format, va_list args) {
    writeLine(output, level, false, format, false, args, false);
}

void logVPrintLevellnTo(Print& output, const char* level, const char* format, va_list args) {
    writeLine(output, level, false, format, false, args, true);
}

void logVPrintTo(Print& output, const char* format, va_list args) {
    writeLine(output, NULL, false, format, false, args, false);
}

void logVPrintlnTo(Print& output, const char* format, va_list args) {
    writeLine(output, NULL, false, format, false, args, true);
}

// --- va_list variants (flash strings) -------------------------------------

void logVPrintLevel(const __FlashStringHelper* level, const __FlashStringHelper* format, va_list args) {
    writeLine(activeLogOutput(), flashChars(level), true, flashChars(format), true, args, false);
}

void logVPrintLevelln(const __FlashStringHelper* level, const __FlashStringHelper* format, va_list args) {
    writeLine(activeLogOutput(), flashChars(level), true, flashChars(format), true, args, true);
}

void logVPrint(const __FlashStringHelper* format, va_list args) {
    writeLine(activeLogOutput(), NULL, false, flashChars(format), true, args, false);
}

void logVPrintln(const __FlashStringHelper* format, va_list args) {
    writeLine(activeLogOutput(), NULL, false, flashChars(format), true, args, true);
}

void logVPrintLevelTo(Print& output, const __FlashStringHelper* level, const __FlashStringHelper* format, va_list args) {
    writeLine(output, flashChars(level), true, flashChars(format), true, args, false);
}

void logVPrintLevellnTo(Print& output, const __FlashStringHelper* level, const __FlashStringHelper* format, va_list args) {
    writeLine(output, flashChars(level), true, flashChars(format), true, args, true);
}

void logVPrintTo(Print& output, const __FlashStringHelper* format, va_list args) {
    writeLine(output, NULL, false, flashChars(format), true, args, false);
}

void logVPrintlnTo(Print& output, const __FlashStringHelper* format, va_list args) {
    writeLine(output, NULL, false, flashChars(format), true, args, true);
}

// --- variadic variants -----------------------------------------------------

void logPrintLevel(const char* level, const char* format, ...) {
    va_list args;
    va_start(args, format);
    logVPrintLevel(level, format, args);
    va_end(args);
}

void logPrintLevelln(const char* level, const char* format, ...) {
    va_list args;
    va_start(args, format);
    logVPrintLevelln(level, format, args);
    va_end(args);
}

void logPrint(const char* format, ...) {
    va_list args;
    va_start(args, format);
    logVPrint(format, args);
    va_end(args);
}

void logPrintln(const char* format, ...) {
    va_list args;
    va_start(args, format);
    logVPrintln(format, args);
    va_end(args);
}

void logPrintLevel(const __FlashStringHelper* level, const __FlashStringHelper* format, ...) {
    va_list args;
    va_start(args, format);
    logVPrintLevel(level, format, args);
    va_end(args);
}

void logPrintLevelln(const __FlashStringHelper* level, const __FlashStringHelper* format, ...) {
    va_list args;
    va_start(args, format);
    logVPrintLevelln(level, format, args);
    va_end(args);
}

void logPrint(const __FlashStringHelper* format, ...) {
    va_list args;
    va_start(args, format);
    logVPrint(format, args);
    va_end(args);
}

void logPrintln(const __FlashStringHelper* format, ...) {
    va_list args;
    va_start(args, format);
    logVPrintln(format, args);
    va_end(args);
}
