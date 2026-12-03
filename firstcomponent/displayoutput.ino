#include <Wire.h>

const char keys[] = " 0123456789.:/ACEILNOPRSTUVW";
const byte font[][5] = {
  {0,0,0,0,0}, {62,81,73,69,62}, {0,66,127,64,0}, {66,97,81,73,70},
  {33,65,69,75,49}, {24,20,18,127,16}, {39,69,69,69,57}, {60,74,73,73,48},
  {1,113,9,5,3}, {54,73,73,73,54}, {6,73,73,41,30}, {0,96,96,0,0},
  {0,54,54,0,0}, {96,24,6,1,0}, {126,17,17,17,126}, {62,65,65,65,34},
  {127,73,73,73,65}, {0,65,127,65,0}, {127,64,64,64,64}, {127,2,12,2,127},
  {62,65,65,65,62}, {127,9,9,9,6}, {127,9,25,41,70}, {70,73,73,73,49},
  {1,1,127,1,1}, {63,64,64,64,63}, {31,32,64,32,31}, {63,64,56,64,63}
};

void cmd(byte c) {
  Wire.beginTransmission(0x3C); Wire.write(0x00); Wire.write(c); Wire.endTransmission();
}

void printLine(byte page, const char* txt) {
  cmd(0xB0 + page); cmd(0x02); cmd(0x10);
  for (byte i = 0; txt[i]; i++) {
    byte idx = 0;
    for (byte k = 0; keys[k]; k++) if (keys[k] == txt[i]) idx = k;
    Wire.beginTransmission(0x3C); Wire.write(0x40);
    for (byte b = 0; b < 5; b++) Wire.write(font[idx][b]);
    Wire.write(0); Wire.endTransmission();
  }
}

void setup() {
  Wire.begin();
  byte init[] = {0xAE, 0xA1, 0xC8, 0x8D, 0x14, 0xAF};
  for (byte i = 0; i < 6; i++) cmd(init[i]);

  for (byte p = 0; p < 8; p++) {
    cmd(0xB0 + p); cmd(0x00); cmd(0x10);
    for (byte x = 0; x < 132; x++) {
      Wire.beginTransmission(0x3C); Wire.write(0x40); Wire.write(0x00); Wire.endTransmission();
    }
  }

  printLine(0, "SOLAR CLEANER V1.0");
  printLine(2, "L:  540 L");
  printLine(3, "T:  24.5 C");
  printLine(4, "U/I: 12.1V / 0.45A");
  printLine(6, "P:  5.45 W");
}

void loop() {}