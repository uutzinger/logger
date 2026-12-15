// WrapperFunction: build your own printf-style log function on top of the va_list API.
//
// logVPrintLevellnTo() formats one leveled line to a Print you choose and does not read or
// change the global logger output, so a library can log to its own stream.
#include <logger.h>

#if defined(__GNUC__)
void appLog(const char* format, ...) __attribute__((format(printf, 1, 2)));
#endif

void appLog(const char* format, ...) {
  va_list args;
  va_start(args, format);
  logVPrintLevellnTo(Serial, "APP", format, args);
  va_end(args);
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  appLog("sensor value %d at %lu ms", 123, (unsigned long)millis());
  appLog("no arguments");
}

void loop() {}
