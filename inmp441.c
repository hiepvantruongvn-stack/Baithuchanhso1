#include <driver/i2s.h>

#define I2S_WS      2
#define I2S_SD      4
#define I2S_SCK     3

#define I2S_PORT    I2S_NUM_0
#define BUFFER_SIZE 1024

void setup_i2s() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK,
    .ws_io_num = I2S_WS,
    .data_out_num = I2S_TEXT_CH_NUM_UNKNOWN,
    .data_in_num = I2S_SD
  };

  i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_PORT, &pin_config);
  
  i2s_zero_dma_buffer(I2S_PORT);
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }
  
  setup_i2s();
}

void loop() {
  int16_t sBuffer[BUFFER_SIZE];
  size_t bytes_read;

  esp_err_t result = i2s_read(I2S_PORT, &sBuffer, sizeof(sBuffer), &bytes_read, portMAX_DELAY);

  if (result == ESP_OK) {
    int samples_read = bytes_read / sizeof(int16_t);
    
    if (samples_read > 0) {
      for (int i = 0; i < samples_read; i += 8) {
        Serial.println(sBuffer[i]); 
      }
    }
  }
}