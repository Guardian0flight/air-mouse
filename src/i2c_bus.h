// One lock for the shared I2C bus (touch + motion sensor run on different tasks).
#pragma once
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

inline SemaphoreHandle_t i2c_mutex() {
  static SemaphoreHandle_t m = xSemaphoreCreateMutex();
  return m;
}

struct I2CLock {
  I2CLock() { xSemaphoreTake(i2c_mutex(), portMAX_DELAY); }
  ~I2CLock() { xSemaphoreGive(i2c_mutex()); }
};
