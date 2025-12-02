#include <SoftwareSerial.h>
#include "VoiceRecognitionV3.h"
#include <Adafruit_NeoPixel.h>
#include <Servo.h>

/**
  ПОДКЛЮЧЕНИЕ:
  Arduino    VR Module
   2   ------->  TX
   3   ------->  RX
   
  Arduino    WS2812B (Лента)
   5   ------->  DIN
   
  Arduino    Servos
   10  ------->  Servo 1 (Поворот головы/корпуса?)
   9   ------->  Servo 2 (Ось движения)
   8   ------->  Servo 3 (Ось движения, копия Servo 2)
   7   ------->  Servo 4 (Ось движения)
   6   ------->  Servo 5 (Манипулятор/голова?)
*/

// --- VR МОДУЛЬ ---
VR myVR(2, 3);
uint8_t records[7];
uint8_t buf[64];

#define CMD_START    (0)
#define CMD_FINISH   (1)
#define CMD_LIGHT    (2)
#define CMD_EFFECT   (3)
#define CMD_DANCE    (4)
#define CMD_FORWARD  (5) // Бывшая команда "Ближе"
#define CMD_BACKWARD (6) // Бывшая команда "Дальше"

// --- СВЕТОДИОДНАЯ ЛЕНТА ---
#define LED_PIN    5
#define LED_COUNT  22
#define BRIGHTNESS 50
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// --- СЕРВОПРИВОДЫ ---
Servo servo1;
Servo servo2;
Servo servo3;
Servo servo4;
Servo servo5;

// Позиции сервоприводов
int posS1 = 90;
int posS234 = 30; // Общий угол для 2, 3 и 4 в начальном положении
int posS5 = 90;

// Ограничения для движения вперед/назад
#define MIN_ANGLE_MOVE 40
#define MAX_ANGLE_MOVE 140

// --- ПЕРЕМЕННЫЕ СОСТОЯНИЯ ---
// 0=Выкл, 1=Обычный, 2=Теплый, 3=Холодный
int lightState = 0; 

// 0=Радуга, 1=Огонь, 2=Снег, 3=Сияние
int effectState = 0; 

// Режим работы ленты: 0=Статика (Свет/Выкл), 1=Динамика (Эффекты)
int stripMode = 0; 

unsigned long lastEffectUpdate = 0; // Таймер для эффектов

void setup() {
  myVR.begin(9600);
  Serial.begin(115200);
  
  // Инициализация ленты
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.show();

  // Инициализация сервоприводов
  servo1.attach(10);
  servo2.attach(9);
  servo3.attach(8);
  servo4.attach(7);
  servo5.attach(6);

  // Установка начальных позиций (как в описании "До старта")
  // При подаче питания встаем в начальные позы: S1=90, S2,3,4=30, S5=90
  resetServosToInitial();

  if (myVR.clear() == 0) {
    Serial.println("VR Cleared");
  } else {
    Serial.println("VR Module not found");
  }

  // Загрузка команд
  for (int i = 0; i < 7; i++) {
    myVR.load((uint8_t)i);
  }
}

void loop() {
  // 1. Проверка голоса
  int ret = myVR.recognize(buf, 50);
  
  if (ret > 0) {
    switch (buf[1]) {
      case CMD_START:    actionStart();    break;
      case CMD_FINISH:   actionFinish();   break;
      case CMD_LIGHT:    actionLight();    break;
      case CMD_EFFECT:   actionEffect();   break;
      case CMD_DANCE:    actionDance();    break;
      case CMD_FORWARD:  actionForward();  break;
      case CMD_BACKWARD: actionBackward(); break;
    }
  }

  // 2. Обновление эффектов (если включен режим эффектов)
  if (stripMode == 1) {
    runCurrentEffect();
  }
}

// ==========================================
//           ЛОГИКА КОМАНД (ACTIONS)
// ==========================================

void actionStart() {
  Serial.println("CMD: START");
  
  // Сервы 2,3,4 переходят в 90
  moveServos234(90);
  delay(1000);
  
  // Серва 5: +60, -80, +20 относительно своего положения (90)
  // 90 + 60 = 150
  servo5.write(30); delay(300);
  // 150 - 80 = 70
  servo5.write(110);  delay(300);
  // 70 + 20 = 90 (вернулась)
  servo5.write(90);  delay(300);
  
  // Светодиоды: Обычный режим (СВЕТ)
  lightState = 1; // Сброс на первый режим света
  stripMode = 0;  // Статический режим
  setSolidColor(255, 255, 255); // Белый
}

void actionFinish() {
  Serial.println("CMD: FINISH");
  
  // Лента гаснет
  stripMode = 0;
  strip.clear();
  strip.show();
  
  // Серва 5: +30, -50, +20
  int currentS5 = servo5.read();
  servo5.write(currentS5 + 30); delay(300);
  servo5.write(currentS5 + 30 - 50); delay(300);
  servo5.write(currentS5 + 30 - 50 + 20); delay(300); // Должна вернуться почти в исходную
  
  // Возврат всех в начальное положение
  resetServosToInitial();
}

void actionLight() {
  Serial.println("CMD: LIGHT (Switch Mode)");
  stripMode = 0; // Отключаем динамические эффекты
  
  // Циклическое переключение
  if (lightState == 0) lightState = 1; // Если было выкл, то обычный
  else if (lightState == 1) lightState = 2; // Обычный -> Теплый
  else if (lightState == 2) lightState = 3; // Теплый -> Холодный
  else lightState = 1; // Холодный -> Обычный
  
  applyLightState();
}

void actionEffect() {
  Serial.println("CMD: EFFECT (Switch Mode)");
  stripMode = 1; // Включаем анимацию
  
  // Переключение эффекта
  effectState++;
  if (effectState > 3) effectState = 0; // 0, 1, 2, 3 -> 0
  
  // Сразу очистим ленту для чистого старта эффекта
  strip.clear();
  strip.show();
}

void actionForward() {
  Serial.println("CMD: FORWARD");
  // +10 к углу, но не более 140
  int newPos = posS234 + 10;
  if (newPos > MAX_ANGLE_MOVE) newPos = MAX_ANGLE_MOVE;
  moveServos234(newPos);
}

void actionBackward() {
  Serial.println("CMD: BACKWARD");
  // -10 к углу, но не менее 40
  int newPos = posS234 - 10;
  if (newPos < MIN_ANGLE_MOVE) newPos = MIN_ANGLE_MOVE;
  moveServos234(newPos);
}

void actionDance() {
  Serial.println("CMD: DANCE");
  // Сохраняем текущие позиции, чтобы вернуться (опционально, или использовать логику танца)
  int startS234 = posS234;
  int startS5 = 90;
  int startS1 = 90;

  // Повторяем движения 2 раза (влево и вправо по описанию)
  // Часть 1: Относительно +60 для S1
  performDanceMove(60); 
  
  delay(200);
  
  // Часть 2: Относительно -60 для S1
  performDanceMove(-60);
  
  // Возврат в исходное до танца
  moveServos234(startS234);
  servo5.write(startS5);
  servo1.write(startS1);
}

// ==========================================
//          ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ==========================================

// Функция "Танцевальное па"
void performDanceMove(int s1_offset) {
  // 1. Сервы 2,3,4 в позицию 40, затем сразу обратно
  int oldPos = posS234;
  moveServos234(40);
  delay(300);
  moveServos234(oldPos);
  delay(300);
  
  // 2. Серва 5 поворачивается на 60 (90+60=150)
  servo5.write(30); 
  delay(300);
  
  // 3. Серва 1 поворачивается на 60 (или -60 во втором проходе)
  servo1.write(90 + s1_offset);
  delay(300);
  
  // 4. Серва 5 возвращается (90)
  servo5.write(90);
  delay(300);

  moveServos234(40);
  delay(300);
  moveServos234(oldPos);
  delay(300);
  
  // 2. Серва 5 поворачивается на 60 (90+60=150)
  servo5.write(30); 
  delay(300);
  
  // 3. Серва 1 поворачивается на 60 (или -60 во втором проходе)
  servo1.write(-90 + s1_offset);
  delay(300);
  
  // 4. Серва 5 возвращается (90)
  servo5.write(90);
  delay(300);
moveServos234(40);
  delay(300);
  moveServos234(oldPos);
  delay(300);

}

void resetServosToInitial() {
  posS1 = 90;
  posS5 = 90;
  posS234 = 30;
  
  servo1.write(posS1);
  servo5.write(posS5);
  moveServos234(posS234);
}

// Синхронное управление осями движения
void moveServos234(int angle) {
  posS234 = angle;
  servo2.write(angle);
  servo3.write(angle);
  servo4.write(angle);
}

void setSolidColor(uint8_t r, uint8_t g, uint8_t b) {
  for(int i=0; i<strip.numPixels(); i++) {
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  strip.show();
}

void applyLightState() {
  switch (lightState) {
    case 1: setSolidColor(255, 255, 255); break; // Обычный
    case 2: setSolidColor(255, 147, 41);  break; // Теплый
    case 3: setSolidColor(200, 200, 255); break; // Холодный
  }
}

// ==========================================
//            ЭФФЕКТЫ ЛЕНТЫ
// ==========================================

void runCurrentEffect() {
  // Обновляем эффект каждые XX миллисекунд (скорость анимации)
  if (millis() - lastEffectUpdate < 50) return;
  lastEffectUpdate = millis();
  
  static uint16_t j = 0; // Счетчик шагов анимации

  switch (effectState) {
    case 0: // Радуга
      effectRainbow(j++);
      break;
      
    case 1: // Дыхание огня
      effectFire();
      break;
      
    case 2: // Снегопад
      effectSnow();
      break;
      
    case 3: // Северное сияние
      effectAurora(j++);
      break;
  }
}

// 1. Радуга
void effectRainbow(uint16_t j) {
  for(int i=0; i<strip.numPixels(); i++) {
    strip.setPixelColor(i, Wheel(((i * 256 / strip.numPixels()) + j) & 255));
  }
  strip.show();
}

// 2. Огонь (Красно-оранжевое мерцание)
void effectFire() {
  for(int i=0; i<strip.numPixels(); i++) {
    int flicker = random(0, 55);
    int r = 255 - flicker;
    int g = 90 - flicker; 
    if(g<0) g=0;
    strip.setPixelColor(i, strip.Color(r, g, 0));
  }
  strip.show();
}

// 3. Снегопад (Синий фон, случайные белые вспышки)
void effectSnow() {
  // Затухание
  for(int i=0; i<strip.numPixels(); i++) {
     uint32_t color = strip.getPixelColor(i);
     // Разбираем цвет, уменьшаем яркость (fade)
     uint8_t r = (uint8_t)(color >> 16); 
     uint8_t g = (uint8_t)(color >> 8);
     uint8_t b = (uint8_t)color;
     
     if (r > 0) r--; 
     if (g > 0) g--;
     if (b > 10) b-=2; // Синий фон оставляем чуть ярче
     
     strip.setPixelColor(i, strip.Color(r,g,b));
  }
  
  // Добавляем снежинку
  if (random(10) > 7) {
     int pixel = random(strip.numPixels());
     strip.setPixelColor(pixel, strip.Color(200, 200, 255)); // Белый
  }
  strip.show();
}

// 4. Северное сияние (Зелено-Фиолетовые волны)
void effectAurora(uint16_t j) {
  for(int i=0; i<strip.numPixels(); i++) {
    // Синусоида для плавности
    int val = sin(radians(i * 20 + j * 5)) * 127 + 128;
    // Смешиваем зеленый (Green) и Пурпурный (Red+Blue)
    strip.setPixelColor(i, strip.Color(val/4, 255 - val/2, val)); 
  }
  strip.show();
}

// Помощник для радуги (из примеров Adafruit)
uint32_t Wheel(byte WheelPos) {
  WheelPos = 255 - WheelPos;
  if(WheelPos < 85) {
    return strip.Color(255 - WheelPos * 3, 0, WheelPos * 3);
  }
  if(WheelPos < 170) {
    WheelPos -= 85;
    return strip.Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
  WheelPos -= 170;
  return strip.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}