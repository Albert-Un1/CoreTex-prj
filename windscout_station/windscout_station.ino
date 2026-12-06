#include <OneWire.h>
#include <DallasTemperature.h>
#include <SoftwareSerial.h>
#include <Wire.h>

const uint8_t PIN_STATE = 5; //module stat
const uint8_t PIN_WIND = 2; //FC-03

const uint8_t SLOTS = 8;
const float CAL_A = 0.84;
const float CAL_B = 0.0;
const unsigned long MIN_PULSE_US = 500;

const uint8_t AS5600_ADDR = 0x36;
const uint8_t REG_STATUS = 0x0B;
const uint8_t REG_RAW_ANGLE = 0x0C;
const uint8_t MAGNET_DETECTED = 0x20;
const float NORTH_OFFSET = 0.0;

OneWire oneWire(3); //DS18B20
DallasTemperature sensor(&oneWire);
SoftwareSerial bt(10, 11); //A4, A5 - I2C

volatile unsigned long pulses = 0;
volatile unsigned long lastPulseUs = 0;
unsigned long lastReadMs = 0;

void countPulse() {
  unsigned long now = micros();
  if (now - lastPulseUs >= MIN_PULSE_US) {
    pulses++;
    lastPulseUs = now;
  }
}

float readWindSpeed() {
  noInterrupts();
  unsigned long count = pulses;
  pulses = 0;
  interrupts();

  unsigned long now = millis();
  float seconds = (now - lastReadMs) / 1000.0;
  lastReadMs = now;

  if (count == 0) {
    return 0.0;
  }
  float revPerSecond = count / (float)SLOTS / seconds;
  return CAL_A * revPerSecond + CAL_B;
}

//-1 if no sensor or magnet
float readWindDirection() {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(REG_STATUS);
  if (Wire.endTransmission() != 0) {
    return -1;
  }
  Wire.requestFrom(AS5600_ADDR, (uint8_t)1);
  if (!(Wire.read() & MAGNET_DETECTED)) {
    return -1;
  }

  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(REG_RAW_ANGLE);
  Wire.endTransmission();
  Wire.requestFrom(AS5600_ADDR, (uint8_t)2);
  uint8_t high = Wire.read();
  uint8_t low = Wire.read();
  int raw = ((high & 0x0F) << 8) | low;

  float degrees = raw * 360.0 / 4096.0 - NORTH_OFFSET;
  if (degrees < 0) {
    degrees += 360.0;
  }
  return degrees;
}

void setup() {
  pinMode(PIN_STATE, INPUT);
  pinMode(PIN_WIND, INPUT_PULLUP);
  Serial.begin(9600);
  bt.begin(9600);
  sensor.begin();
  Wire.begin();
  attachInterrupt(digitalPinToInterrupt(PIN_WIND), countPulse, FALLING);
  lastReadMs = millis();
}

void loop() {
  sensor.requestTemperatures();
  float celsius = sensor.getTempCByIndex(0);
  float speed = readWindSpeed();
  float direction = readWindDirection();

  if (digitalRead(PIN_STATE) == HIGH) {
    bt.print("T:");
    bt.print(celsius, 2);
    bt.print(";W:");
    bt.print(speed, 2);
    if (direction >= 0) {
      bt.print(";D:");
      bt.print(direction, 1);
    }
    bt.println();
  }

  Serial.print("T=");
  Serial.print(celsius, 2);
  Serial.print(" W=");
  Serial.print(speed, 2);
  Serial.print(" D=");
  Serial.print(direction, 1);
  Serial.print(" B=");
  Serial.print(digitalRead(PIN_STATE));
  Serial.print("\n");

  delay(2000);
}
