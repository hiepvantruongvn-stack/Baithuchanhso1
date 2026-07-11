
#include <Wire.h>

#define SDA_PIN 1
#define SCL_PIN 3

#define BH1750_ADDR 0x23

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  // Khởi động BH1750 ở chế độ đo liên tục, độ phân giải cao
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x10);      // Continuous H-Resolution Mode
  Wire.endTransmission();

  delay(200);
}

void loop() {
  uint16_t raw = 0;

  Wire.requestFrom(BH1750_ADDR, 2);

  if (Wire.available() == 2) {
    raw = Wire.read();
    raw <<= 8;
    raw |= Wire.read();

    // Chuyển đổi sang lux theo datasheet
    float lux = raw / 1.2;

    Serial.print("Raw = ");
    Serial.print(raw);

    Serial.print("   Lux = ");
    Serial.print(lux);
    Serial.println(" lx");
  }
  else {
    Serial.println("Khong doc duoc BH1750");
  }

  delay(1000);
=======
#include <Wire.h>

#define SDA_PIN 1
#define SCL_PIN 3

#define BH1750_ADDR 0x23

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  // Khởi động BH1750 ở chế độ đo liên tục, độ phân giải cao
  Wire.beginTransmission(BH1750_ADDR);
  Wire.write(0x10);      // Continuous H-Resolution Mode
  Wire.endTransmission();

  delay(200);
}

void loop() {
  uint16_t raw = 0;

  Wire.requestFrom(BH1750_ADDR, 2);

  if (Wire.available() == 2) {
    raw = Wire.read();
    raw <<= 8;
    raw |= Wire.read();

    // Chuyển đổi sang lux theo datasheet
    float lux = raw / 1.2;

    Serial.print("Raw = ");
    Serial.print(raw);

    Serial.print("   Lux = ");
    Serial.print(lux);
    Serial.println(" lx");
  }
  else {
    Serial.println("Khong doc duoc BH1750");
  }

  delay(1000);
}