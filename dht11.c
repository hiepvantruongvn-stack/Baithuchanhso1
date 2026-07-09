#define DHT_PIN 3

bool readDHT11(float &temperature, float &humidity) {
  uint8_t data[5] = {0, 0, 0, 0, 0};

  // Tín hiệu Start
  pinMode(DHT_PIN, OUTPUT);
  digitalWrite(DHT_PIN, LOW);
  delay(20);
  digitalWrite(DHT_PIN, HIGH);
  delayMicroseconds(30);
  pinMode(DHT_PIN, INPUT_PULLUP);

  unsigned long t;

  // Chờ phản hồi của DHT11
  t = micros();
  while (digitalRead(DHT_PIN) == HIGH) {
    if (micros() - t > 100) return false;
  }

  t = micros();
  while (digitalRead(DHT_PIN) == LOW) {
    if (micros() - t > 100) return false;
  }

  t = micros();
  while (digitalRead(DHT_PIN) == HIGH) {
    if (micros() - t > 100) return false;
  }

  // Đọc 40 bit
  for (int i = 0; i < 40; i++) {

    while (digitalRead(DHT_PIN) == LOW);

    unsigned long start = micros();

    while (digitalRead(DHT_PIN) == HIGH);

    if ((micros() - start) > 40)
      data[i / 8] |= (1 << (7 - (i % 8)));
  }

  // Kiểm tra checksum
  if (((data[0] + data[1] + data[2] + data[3]) & 0xFF) != data[4])
    return false;

  humidity = data[0];
  temperature = data[2];

  return true;
}

void setup() {
  Serial.begin(115200);
}

void loop() {
  float temp, hum;

  if (readDHT11(temp, hum)) {
    Serial.print("Nhiet do: ");
    Serial.print(temp);
    Serial.print(" C   ");

    Serial.print("Do am: ");
    Serial.print(hum);
    Serial.println(" %");
  } else {
    Serial.println("Loi doc DHT11");
  }

  delay(2000);
}