#include <Arduino.h>

constexpr uint8_t LED_FAST_PIN = 2;   // Red LED (250 ms)
constexpr uint8_t LED_SLOW_PIN = 4;   // Green LED (1000 ms)

constexpr TickType_t FAST_PERIOD_MS   = 250;
constexpr TickType_t SLOW_PERIOD_MS   = 1000;
constexpr TickType_t LOGGER_PERIOD_MS = 2000;

struct TelemetryState {
  bool fastLedState = false;
  bool slowLedState = false;
  uint32_t fastToggles = 0;
  uint32_t slowToggles = 0;
};

TelemetryState gState;
SemaphoreHandle_t gStateMutex = nullptr;
SemaphoreHandle_t gSerialMutex = nullptr;

void vFastLedTask(void *pvParameters) {
  (void)pvParameters;
  TickType_t lastWakeTime = xTaskGetTickCount();
  bool state = false;

  for (;;) {
    state = !state;
    digitalWrite(LED_FAST_PIN, state ? HIGH : LOW);

    if (xSemaphoreTake(gStateMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
      gState.fastLedState = state;
      gState.fastToggles++;
      xSemaphoreGive(gStateMutex);
    }

    vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(FAST_PERIOD_MS));
  }
}

void vSlowLedTask(void *pvParameters) {
  (void)pvParameters;
  TickType_t lastWakeTime = xTaskGetTickCount();
  bool state = false;

  for (;;) {
    state = !state;
    digitalWrite(LED_SLOW_PIN, state ? HIGH : LOW);

    if (xSemaphoreTake(gStateMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
      gState.slowLedState = state;
      gState.slowToggles++;
      xSemaphoreGive(gStateMutex);
    }

    vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(SLOW_PERIOD_MS));
  }
}

void vSerialLoggerTask(void *pvParameters) {
  (void)pvParameters;
  TickType_t lastWakeTime = xTaskGetTickCount();

  for (;;) {
    TelemetryState snapshot;
    if (xSemaphoreTake(gStateMutex, pdMS_TO_TICKS(20)) == pdTRUE) {
      snapshot = gState;
      xSemaphoreGive(gStateMutex);
    }

    if (xSemaphoreTake(gSerialMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      Serial.printf(
        "[%7lu ms | ticks=%7lu] FAST=%d (%lu) | SLOW=%d (%lu) | FreeHeap=%u\n",
        millis(),
        (unsigned long)xTaskGetTickCount(),
        snapshot.fastLedState ? 1 : 0,
        (unsigned long)snapshot.fastToggles,
        snapshot.slowLedState ? 1 : 0,
        (unsigned long)snapshot.slowToggles,
        (unsigned int)ESP.getFreeHeap()
      );
      xSemaphoreGive(gSerialMutex);
    }

    vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(LOGGER_PERIOD_MS));
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(LED_FAST_PIN, OUTPUT);
  pinMode(LED_SLOW_PIN, OUTPUT);
  digitalWrite(LED_FAST_PIN, LOW);
  digitalWrite(LED_SLOW_PIN, LOW);

  gStateMutex  = xSemaphoreCreateMutex();
  gSerialMutex = xSemaphoreCreateMutex();

  configASSERT(gStateMutex != nullptr);
  configASSERT(gSerialMutex != nullptr);

  xTaskCreate(vFastLedTask,      "FastLED",  2048, nullptr, 3, nullptr);
  xTaskCreate(vSlowLedTask,      "SlowLED",  2048, nullptr, 2, nullptr);
  xTaskCreate(vSerialLoggerTask, "Logger",   4096, nullptr, 1, nullptr);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
