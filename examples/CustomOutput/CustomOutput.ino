// CustomOutput: send log lines to any Print target instead of Serial.
//
// Here a small Print class keeps the most recent log text in RAM. The same
// approach works for Serial1, a BLE serial, a WiFi client, an SD file, ...
#include <logger.h>

class MemoryPrint : public Print {
public:
  size_t write(uint8_t c) override {
    if (_length < sizeof(_data) - 1) {
      _data[_length++] = static_cast<char>(c);
      _data[_length] = '\0';
    }
    return 1;
  }
  size_t write(const uint8_t* buffer, size_t size) override {
    for (size_t i = 0; i < size; i++) { write(buffer[i]); }
    return size;
  }
  const char* text() const { return _data; }
  void clear() { _length = 0; _data[0] = '\0'; }
private:
  char _data[160] = {0};
  size_t _length = 0;
};

MemoryPrint memoryLog;

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  // 1) Global output: every LOGx() call now goes to memoryLog.
  logSetOutput(memoryLog);
  LOGI("stored in memory");
  LOGW("also stored, value=%d", 42);
  logSetOutput(Serial);          // back to Serial (the default)

  Serial.println(F("Captured text:"));
  Serial.print(memoryLog.text());

  // 2) Explicit destination without touching the global output (see WrapperFunction).
  LOGI("this goes to Serial again");
}

void loop() {}
