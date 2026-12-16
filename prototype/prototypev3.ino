#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
#define ONE_WIRE_BUS 2
#define LIMIT_PIN 3

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

const int PWMA = 5;
const int AIN1 = 6;
const int AIN2 = 7;

const int PWMB = 9;
const int BIN1 = 8;
const int BIN2 = 10;

uint8_t bhAddr = 0;
int motorSpeed = 220;
unsigned long lastUiTime = 0;
unsigned long lastTempReqTime = 0;
float currentTempC = DEVICE_DISCONNECTED_C;

bool initBH1750() {
  uint8_t addrs[] = {0x23, 0x5C};
  for (int i = 0; i < 2; i++) {
    Wire.beginTransmission(addrs[i]);
    Wire.write(0x01);
    if (Wire.endTransmission() == 0) {
      Wire.beginTransmission(addrs[i]);
      Wire.write(0x10);
      if (Wire.endTransmission() == 0) {
        bhAddr = addrs[i];
        return true;
      }
    }
  }
  return false;
}

float readLux() {
  if (bhAddr == 0) return -1.0;
  Wire.requestFrom(bhAddr, (uint8_t)2);
  if (Wire.available() == 2) {
    uint16_t raw = ((uint16_t)Wire.read() << 8) | Wire.read();
    return raw / 1.2;
  }
  return -1.0;
}

void setMotors(int spd, int dir) {
  spd = constrain(spd, 0, 255);
  if (spd == 0 || dir == 0) {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, LOW);
    analogWrite(PWMA, 0);

    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, LOW);
    analogWrite(PWMB, 0);
  } else if (dir > 0) {
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
    analogWrite(PWMA, spd);

    digitalWrite(BIN1, HIGH);
    digitalWrite(BIN2, LOW);
    analogWrite(PWMB, spd);
  } else {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
    analogWrite(PWMA, spd);

    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, HIGH);
    analogWrite(PWMB, spd);
  }
}

void setup() {
  Serial.begin(9600);
  Wire.begin();

  pinMode(LIMIT_PIN, INPUT_PULLUP);

  sensors.begin();
  pinMode(ONE_WIRE_BUS, INPUT_PULLUP);
  sensors.setWaitForConversion(false);
  sensors.requestTemperatures();
  lastTempReqTime = millis();

  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);

  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  setMotors(0, 0);

  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Solar Cleaner V3");
  display.setCursor(0, 18);
  display.println("Starting...");
  display.display();

  initBH1750();
}

void loop() {
  unsigned long now = millis();
  bool isPressed = (digitalRead(LIMIT_PIN) == LOW);

  if (isPressed) {
    setMotors(motorSpeed, 1);
  } else {
    setMotors(0, 0);
  }

  if (now - lastTempReqTime >= 1000) {
    lastTempReqTime = now;
    currentTempC = sensors.getTempCByIndex(0);
    sensors.requestTemperatures();
  }

  if (now - lastUiTime >= 250) {
    lastUiTime = now;
    float lux = readLux();

    Serial.print("SW: ");
    Serial.print(isPressed ? "PRESSED" : "OPEN");
    Serial.print(" | Motor: ");
    Serial.print(isPressed ? "RUN" : "STOP");
    Serial.print(" | Lux: ");
    Serial.print(lux, 1);
    Serial.print(" | Temp: ");
    Serial.println(currentTempC, 1);

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("Solar Cleaner V3");

    display.setCursor(0, 16);
    display.print("SW: ");
    display.print(isPressed ? "PRESS " : "OPEN  ");
    display.print("M: ");
    display.println(isPressed ? "RUN" : "STOP");

    display.setCursor(0, 33);
    display.print("Light: ");
    if (lux >= 0) {
      display.print(lux, 1);
      display.println(" lx");
    } else {
      display.println("No sensor");
    }

    display.setCursor(0, 50);
    display.print("Temp: ");
    if (currentTempC != DEVICE_DISCONNECTED_C) {
      display.print(currentTempC, 1);
      display.println(" C");
    } else {
      display.println("No resistor");
    }

    display.display();
  }
}
