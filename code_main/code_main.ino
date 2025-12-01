#include <SoftwareSerial.h>
#include "VoiceRecognitionV3.h"
#include <Servo.h>
#include <Adafruit_NeoPixel.h>

// -------------------- Настройки пинов --------------------
#define VR_RX 2
#define VR_TX 3

#define LED_PIN 5
#define NUM_LEDS 22

#define SERVO1_PIN 10  // основание Z
#define SERVO2_PIN 9   // Y1
#define SERVO3_PIN 8   // Y2 (синхронно с Y1)
#define SERVO4_PIN 7   // локоть
#define SERVO5_PIN 6   // направление света

// -------------------- Настройка VR --------------------
VR myVR(VR_RX, VR_TX);
uint8_t buf[64];

// -------------------- Настройка серво --------------------
Servo s1, s2, s3, s4, s5;
int s2s3_angle = -40; // текущий угол для 2 и 3 серв
int s4_angle = 0;    // текущий угол для сервы 4

const int s2s3_min = -120, s2s3_max = 20;
const int s4_min = -100, s4_max = 100;

// -------------------- Настройка светодиодов --------------------
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
uint8_t activeLEDs[] = {0,1,4,5,8,9,12,13,16,17,20,21};

// -------------------- Команды --------------------
#define CMD_START  0
#define CMD_FINISH 1
#define CMD_LIGHT  2
#define CMD_EFFECT 3
#define CMD_DANCE  4
#define CMD_CLOSER 5
#define CMD_FAR    6

// -------------------- Таймер для комбинаций --------------------
unsigned long lastCommandTime = 0;
int lastCommand = -1;
const unsigned long comboWindow = 2000; // 2 сек

// -------------------- Вспомогательные функции --------------------
void moveServoSync23(int pos) {
  if(pos < s2s3_min) pos = s2s3_min;
  if(pos > s2s3_max) pos = s2s3_max;
  s2.write(pos);
  s3.write(pos);
  s2s3_angle = pos;
}

void moveServo4(int pos) {
  if(pos < s4_min) pos = s4_min;
  if(pos > s4_max) pos = s4_max;
  s4.write(pos);
  s4_angle = pos;
}

void setLEDColor(uint32_t color) {
  for (int i = 0; i < sizeof(activeLEDs)/sizeof(activeLEDs[0]); i++) {
    strip.setPixelColor(activeLEDs[i], color);
  }
  strip.show();
}

void breathingEffect(uint32_t color, int cycles=1) {
  uint8_t rOrig = (color >> 16) & 0xFF;
  uint8_t gOrig = (color >> 8) & 0xFF;
  uint8_t bOrig = color & 0xFF;

  for (int c = 0; c < cycles; c++) {
    for (int b = 0; b <= 255; b += 5) {
      setLEDColor(strip.Color(rOrig*b/255, gOrig*b/255, bOrig*b/255));
      delay(20);
    }
    for (int b = 255; b >= 0; b -= 5) {
      setLEDColor(strip.Color(rOrig*b/255, gOrig*b/255, bOrig*b/255));
      delay(20);
    }
  }
}

void fireEffect(int wait) {
  int numLEDs = sizeof(activeLEDs)/sizeof(activeLEDs[0]);
  for (int i = 0; i < numLEDs; i++) {
    uint8_t r = random(150, 255);
    uint8_t g = random(0, 100);
    uint8_t b = 0;
    strip.setPixelColor(activeLEDs[i], strip.Color(r, g, b));
  }
  strip.show();
  delay(wait);
}

void rainbowEffect(int wait) {
  int numLEDs = sizeof(activeLEDs)/sizeof(activeLEDs[0]);
  for (int j = 0; j < 256; j++) {
    for (int i = 0; i < numLEDs; i++) {
      uint8_t r = (sin(i + j/10.0) * 127 + 128);
      uint8_t g = (sin(i + j/10.0 + 2) * 127 + 128);
      uint8_t b = (sin(i + j/10.0 + 4) * 127 + 128);
      strip.setPixelColor(activeLEDs[i], strip.Color(r, g, b));
    }
    strip.show();
    delay(wait);
  }
}

// -------------------- Действия команд --------------------
void actionStart() {
  moveServoSync23(-90);
  moveServo4(90);
  breathingEffect(strip.Color(255,255,255), 2);
}

void actionFinish() {
  moveServoSync23(0);
  moveServo4(0);
  breathingEffect(strip.Color(100,0,0), 1);
}

void actionLight() {
  setLEDColor(strip.Color(255,255,255));
}

void actionEffect() {
  fireEffect(50);
}

void actionDance() {
  for(int i = 0; i < 3; i++) {
    moveServoSync23(60);
    moveServoSync23(-60);
  }
}

void actionCloser() {
  moveServo4(120);
}

void actionFar() {
  moveServo4(60);
}

// -------------------- Обработка команд --------------------
void handleCommand(int cmd) {
  unsigned long now = millis();

  if (lastCommand != -1 && now - lastCommandTime <= comboWindow) {
    int combo = (lastCommand << 4) | cmd;
    switch (combo) {
      case (CMD_START<<4)|CMD_DANCE: actionDance(); breathingEffect(strip.Color(0,255,0),1); break;
      case (CMD_START<<4)|CMD_EFFECT: actionEffect(); break;
      case (CMD_START<<4)|CMD_LIGHT: actionLight(); break;
      case (CMD_FINISH<<4)|CMD_EFFECT: breathingEffect(strip.Color(255,100,0),1); break;
      case (CMD_FINISH<<4)|CMD_LIGHT: actionLight(); break;
      case (CMD_FINISH<<4)|CMD_DANCE: actionDance(); break;
      case (CMD_LIGHT<<4)|CMD_EFFECT: breathingEffect(strip.Color(255,255,255),1); break;
      case (CMD_LIGHT<<4)|CMD_DANCE: actionDance(); break;
      case (CMD_LIGHT<<4)|CMD_CLOSER: setLEDColor(strip.Color(255,150,0)); break;
      case (CMD_LIGHT<<4)|CMD_FAR: setLEDColor(strip.Color(150,200,255)); break;
      case (CMD_LIGHT<<4)|CMD_START: actionStart(); break;
      case (CMD_EFFECT<<4)|CMD_LIGHT: breathingEffect(strip.Color(255,255,255),1); break;
      case (CMD_EFFECT<<4)|CMD_DANCE: actionDance(); rainbowEffect(20); break;
      case (CMD_EFFECT<<4)|CMD_CLOSER: fireEffect(30); break;
      case (CMD_EFFECT<<4)|CMD_FAR: rainbowEffect(20); break;
      case (CMD_EFFECT<<4)|CMD_FINISH: actionFinish(); break;
      case (CMD_DANCE<<4)|CMD_LIGHT: actionLight(); break;
      case (CMD_DANCE<<4)|CMD_EFFECT: fireEffect(50); break;
      case (CMD_DANCE<<4)|CMD_START: actionStart(); break;
      case (CMD_DANCE<<4)|CMD_FINISH: actionFinish(); break;
      case (CMD_DANCE<<4)|CMD_FAR: actionDance(); break;
      case (CMD_DANCE<<4)|CMD_CLOSER: actionDance(); break;
      case (CMD_CLOSER<<4)|CMD_LIGHT: setLEDColor(strip.Color(255,150,0)); break;
      case (CMD_CLOSER<<4)|CMD_EFFECT: fireEffect(50); break;
      case (CMD_CLOSER<<4)|CMD_DANCE: actionDance(); break;
      case (CMD_CLOSER<<4)|CMD_FAR: moveServo4(90); break;
      case (CMD_CLOSER<<4)|CMD_START: actionStart(); break;
      case (CMD_FAR<<4)|CMD_LIGHT: setLEDColor(strip.Color(150,200,255)); break;
      case (CMD_FAR<<4)|CMD_EFFECT: rainbowEffect(20); break;
      case (CMD_FAR<<4)|CMD_DANCE: actionDance(); break;
      case (CMD_FAR<<4)|CMD_FINISH: actionFinish(); break;
      case (CMD_FAR<<4)|CMD_START: actionStart(); break;
      default: break;
    }
    lastCommand = -1;
    return;
  }

  // одиночные действия
  switch(cmd) {
    case CMD_START: actionStart(); break;
    case CMD_FINISH: actionFinish(); break;
    case CMD_LIGHT: actionLight(); break;
    case CMD_EFFECT: actionEffect(); break;
    case CMD_DANCE: actionDance(); break;
    case CMD_CLOSER: actionCloser(); break;
    case CMD_FAR: actionFar(); break;
  }

  lastCommand = cmd;
  lastCommandTime = now;
}

// -------------------- Setup --------------------
void setup() {
  Serial.begin(115200);
  myVR.begin(9600);

  s1.attach(SERVO1_PIN);
  s2.attach(SERVO2_PIN);
  s3.attach(SERVO3_PIN);
  s4.attach(SERVO4_PIN);
  s5.attach(SERVO5_PIN);

  // начальные позиции
  moveServoSync23(s2s3_angle);
  moveServo4(s4_angle);

  strip.begin();
  strip.show(); // очистка

  if(myVR.clear() == 0) Serial.println("VR module cleared");
  else { Serial.println("VR module not found!"); while(1); }

  for(uint8_t i = 0; i < 7; i++) {
    if(myVR.load(i) >= 0) Serial.print("Command "); Serial.println(i);
  }
}

// -------------------- Loop --------------------
void loop() {
  int ret = myVR.recognize(buf,50);
  if(ret > 0) {
    int cmdNum = buf[1];
    handleCommand(cmdNum);
  }
}
