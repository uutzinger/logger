// Host tests for the logger. Build/run with run_tests.sh.
#include <Arduino.h>
#include <logger.h>
#include <stdio.h>
#include <string>

struct CapturePrint : Print {
    std::string text;
    int writes = 0;
    size_t write(const uint8_t* b, size_t n) override {
        text.append(reinterpret_cast<const char*>(b), n);
        ++writes;
        return n;
    }
    void clear() { text.clear(); writes = 0; }
};

static CapturePrint capture;
Print& Serial = capture;

static int failures = 0;
static int checks = 0;

#define CHECK_EQ(expected, actual) do { \
    ++checks; \
    std::string e_ = (expected), a_ = (actual); \
    if (e_ != a_) { ++failures; printf("FAIL %s:%d\n  expected: [%s]\n  actual:   [%s]\n", __FILE__, __LINE__, e_.c_str(), a_.c_str()); } \
} while (0)

#define CHECK(cond) do { ++checks; if (!(cond)) { ++failures; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static std::string take() { std::string s = capture.text; capture.clear(); return s; }

static void vlog(Print& out, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    logVPrintLevellnTo(out, "T", fmt, args);
    va_end(args);
}

int main() {
    logSetOutput(capture);
    logSetLevel(LOG_LEVEL_DEBUG);

    // Basic formatting and prefix, single write per line
    LOGI("x=%d %s %5.2f 100%%", 5, "hi", 3.14159);
    CHECK_EQ("[INFO] x=5 hi  3.14 100%\r\n", take());
    CHECK(capture.writes == 0);
    LOGW("one write");
    CHECK(capture.writes == 1);
    take();

    LOGE("no args");
    CHECK_EQ("[ERROR] no args\r\n", take());

    // Continuation macros
    LOGIS("a"); LOGIC("%d", 1); LOGIE("z");
    CHECK_EQ("[INFO] a1z\r\n", take());

    LOGln("plain %u", 7u);
    CHECK_EQ("plain 7\r\n", take());
    LOG("no newline");
    CHECK_EQ("no newline", take());

    // Level filtering and clamping
    logSetLevel(LOG_LEVEL_WARN);
    LOGI("hidden");
    CHECK_EQ("", take());
    LOGW("shown");
    CHECK_EQ("[WARN] shown\r\n", take());
    logSetLevel(100);
    CHECK(logGetLevel() == LOG_LEVEL_NONE);
    logSetLevel(-5);
    CHECK(logGetLevel() == LOG_LEVEL_DEBUG);
    logSetLevel(LOG_LEVEL_DEBUG);

#ifdef LOGGER_ENABLE_DEBUG
    LOGD("dbg %d", 1);
    CHECK_EQ("[DEBUG] dbg 1\r\n", take());
#endif

    // Truncation: the line never exceeds the buffer and ends with "..."
    {
        std::string big(1000, 'A');
        LOGE("%s", big.c_str());
        std::string out = take();
        CHECK(out.size() <= (size_t)LOGGER_BUFFER_SIZE_FOR_TEST);
        CHECK(out.size() > 8);
        CHECK_EQ("...\r\n", out.substr(out.size() - 5));
    }

    // Flash string overloads
    logPrintln(F("flash %d"), 3);
    CHECK_EQ("flash 3\r\n", take());
    logPrintLevelln(F("LVL"), F("flash %s"), "x");
    CHECK_EQ("[LVL] flash x\r\n", take());

    // va_list wrapper to an explicit Print
    {
        CapturePrint other;
        vlog(other, "v=%d", 9);
        CHECK_EQ("[T] v=9\r\n", other.text);
        CHECK_EQ("", capture.text);
    }

    // Helper
    {
        char bits[9];
        uint8ToBinaryString(bits, 0xA5);
        CHECK_EQ("10100101", bits);
    }

#ifdef LOGGER_ENABLE_BINARY
    LOGI("%b|%08b|%-6b|%hb", 5, 5, 5, 0x1234);
    CHECK_EQ("[INFO] 00000101|00000101|00000101|0001001000110100\r\n", take());
    LOGI("%*b|", 10, 5);
    CHECK_EQ("[INFO]   00000101|\r\n", take());
#if LOGGER_BUFFER_SIZE_FOR_TEST >= 128
    LOGI("%lb", 1UL);
    CHECK_EQ("[INFO] " + std::string(sizeof(long) * 8 - 1, '0') + "1\r\n", take());
    LOGI("%llb", 3ULL);
    CHECK_EQ("[INFO] " + std::string(62, '0') + "11\r\n", take());
#endif
    int n = 42;
    LOGI("n %n a=%d b=%s", &n, 1, "z");
    CHECK_EQ("[INFO] n %n a=%d b=%s\r\n", take());
    CHECK(n == 42);                       // %n must never write
    LOGI("wide %ls a=%d %%", L"x", 1);
    CHECK_EQ("[INFO] wide %ls a=%d %\r\n", take());
    LOGI("%d %ls %d", 1, L"x", 2);        // unsupported specifier: rest is literal
    CHECK_EQ("[INFO] 1 %ls %d\r\n", take());
    LOGI("%5d|%-5d|%05d|%x|%c|%s", 42, 42, 42, 255, 'q', "s");
    CHECK_EQ("[INFO]    42|42   |00042|ff|q|s\r\n", take());
#endif

    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
