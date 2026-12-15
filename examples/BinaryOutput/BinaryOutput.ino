// BinaryOutput: the optional %b specifier.
//
// %b is only available when the library is built with LOGGER_ENABLE_BINARY. Because the
// library is compiled separately from the sketch, the flag must be a compiler flag, e.g.
//   PlatformIO:    build_flags = -DLOGGER_ENABLE_BINARY
//   arduino-cli:   --build-property "compiler.cpp.extra_flags=-DLOGGER_ENABLE_BINARY"
#include <logger.h>

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

#ifdef LOGGER_ENABLE_BINARY
  uint8_t  status = 0xA5;
  uint16_t word   = 0x1234;

  LOGI("status  = %b", status);        // 8 bits:  10100101
  LOGI("padded  = %012b", status);     // width 12, zero padded
  LOGI("left    = [%-10b]", status);   // left aligned
  LOGI("word    = %hb", word);         // 16 bits: 0001001000110100
  LOGI("long    = %lb", 5UL);          // sizeof(long) bits
#else
  Serial.println(F("Rebuild with -DLOGGER_ENABLE_BINARY to enable %b."));
  char bits[9];
  uint8ToBinaryString(bits, 0xA5);     // always available
  LOGI("uint8ToBinaryString(0xA5) = %s", bits);
#endif
}

void loop() {}
