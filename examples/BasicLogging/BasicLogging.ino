// BasicLogging: log levels, runtime level changes and multi-part lines.
//
// LOGD is only compiled in when LOGGER_ENABLE_DEBUG is defined as a build flag
// (e.g. -DLOGGER_ENABLE_DEBUG); otherwise it is removed from the program.
#include <logger.h>

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  logSetLevel(LOG_LEVEL_INFO);   // DEBUG, INFO, WARN, ERROR, CRITICAL or NONE

  LOGI("Logger started, level=%d", logGetLevel());
  LOGW("A warning with a float: %.2f", 3.14159);
  LOGE("An error with a string: %s", "something failed");
  LOGD("Debug output, only visible with LOGGER_ENABLE_DEBUG and level DEBUG");

  // Build one line from several calls (all gated by the INFO level).
  LOGIS("Values:");              // prints "[INFO] Values:" without a newline
  for (int i = 0; i < 3; i++) {
    LOGIC(" %d", i);             // continues the line
  }
  LOGIE(" done");                // finishes the line

  // Without a level prefix:
  LOGln("Plain line, uptime %lu ms", (unsigned long)millis());
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 2000) {
    last = millis();
    LOGI("tick %lu", (unsigned long)(last / 1000));
    if ((last / 1000) % 10 == 0) {
      // Change the threshold at runtime: only errors from now on.
      logSetLevel(LOG_LEVEL_ERROR);
      LOGI("this INFO line is suppressed");
      LOGE("errors are still shown");
      logSetLevel(LOG_LEVEL_INFO);
    }
  }
}
