#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const int PWMA = 5;
const int AIN1 = 6;
const int AIN2 = 7;

const int PWMB = 9;
const int BIN1 = 8;
const int BIN2 = 10;

uint8_t bhAddr = 0;
int rollerSpeed = 160;
int rollerDir = 1;
unsigned long lastStepTime = 0;
unsigned long lastUiTime = 0;
int phase = 0;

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

void setRoller(int spd, int dir) {
  spd = constrain(spd, 0, 255);
  if (spd == 0 || dir == 0) {
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, LOW);
    analogWrite(PWMB, 0);
  } else if (dir > 0) {
    digitalWrite(BIN1, HIGH);
    digitalWrite(BIN2, LOW);
    analogWrite(PWMB, spd);
  } else {
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, HIGH);
    analogWrite(PWMB, spd);
  }
}

void setup() {
  Serial.begin(9600);
  Wire.begin();

  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, 0);

  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  setRoller(0, 0);

  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Starting...");
  display.display();

  initBH1750();
  setRoller(rollerSpeed, rollerDir);
}

void loop() {
  unsigned long now = millis();

  if (now - lastStepTime >= 4000) {
    lastStepTime = now;
    phase = (phase + 1) % 3;
    if (phase == 0) {
      rollerDir = 1;
      setRoller(rollerSpeed, rollerDir);
    } else if (phase == 1) {
      rollerDir = -1;
      setRoller(rollerSpeed, rollerDir);
    } else {
      rollerDir = 0;
      setRoller(0, 0);
    }
  }

  if (now - lastUiTime >= 500) {
    lastUiTime = now;
    float lux = readLux();

    Serial.print("Dir: ");
    Serial.print(rollerDir);
    Serial.print(" | Lux: ");
    Serial.println(lux, 1);

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("ROLLER + BH1750");

    display.setCursor(0, 18);
    display.print("Roller: ");
    if (rollerDir > 0) display.println("FWD");
    else if (rollerDir < 0) display.println("REV");
    else display.println("STOP");

    display.setCursor(0, 32);
    display.print("PWM: ");
    display.println(rollerDir == 0 ? 0 : rollerSpeed);

    display.setCursor(0, 48);
    display.print("Light: ");
    if (lux >= 0) {
      display.print(lux, 1);
      display.println(" lx");
    } else {
      display.println("No sensor");
    }

    display.display();
  }
}
