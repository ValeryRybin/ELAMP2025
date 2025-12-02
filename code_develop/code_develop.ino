#include <SoftwareSerial.h>
#include "VoiceRecognitionV3.h"
#include <Adafruit_NeoPixel.h>

/**
  Connection
  Arduino    VoiceRecognitionModule
   2   ------->     TX
   3   ------->     RX
   
  Arduino    WS2812B Strip
   5   ------->     DIN (Data In)
*/

// --- Настройки VR модуля ---
VR myVR(2, 3);    // 2:RX 3:TX
uint8_t records[7]; // массив для записи статуса загрузки
uint8_t buf[64];    // буфер для ответов модуля

// --- Определение команд (Имена для удобства) ---
// Важно: Эти номера должны совпадать с тем, что записано в модуле
#define CMD_START    (0)  // Команда "Старт"
#define CMD_FINISH   (1)  // Команда "Финиш"
#define CMD_LIGHT    (2)  // Команда "Свет"
#define CMD_EFFECT   (3)  // Команда "Эффект"
#define CMD_DANCE    (4)  // Команда "Танцуй"
#define CMD_CLOSER   (5)  // Команда "Ближе"
#define CMD_FURTHER  (6)  // Команда "Дальше"

// --- Настройки светодиодной ленты ---
#define LED_PIN    5      // Пин подключения ленты
#define LED_COUNT  22     // Количество светодиодов
#define BRIGHTNESS 50     // Яркость (0-255). Не ставь 255, если питание только от USB!

// Создаем объект ленты
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

void printSignature(uint8_t *buf, int len) {
  int i;
  for (i = 0; i < len; i++) {
    if (buf[i] > 0x19 && buf[i] < 0x7F) {
      Serial.write(buf[i]);
    } else {
      Serial.print("[");
      Serial.print(buf[i], HEX);
      Serial.print("]");
    }
  }
}

void printVR(uint8_t *buf) {
  Serial.println("VR Index\tGroup\tRecordNum\tSignature");
  Serial.print(buf[2], DEC);
  Serial.print("\t\t");
  if (buf[0] == 0xFF) {
    Serial.print("NONE");
  } else if (buf[0] & 0x80) {
    Serial.print("UG ");
    Serial.print(buf[0] & (~0x80), DEC);
  } else {
    Serial.print("SG ");
    Serial.print(buf[0], DEC);
  }
  Serial.print("\t");
  Serial.print(buf[1], DEC);
  Serial.print("\t\t");
  if (buf[3] > 0) {
    printSignature(buf + 4, buf[3]);
  } else {
    Serial.print("NONE");
  }
  Serial.println("\r\n");
}

void setup() {
  /** Инициализация */
  myVR.begin(9600);
  Serial.begin(115200);
  Serial.println("Voice Control LED Strip System");

  // Инициализация ленты
  strip.begin();           
  strip.show();            // Выключить все светодиоды при старте
  strip.setBrightness(BRIGHTNESS);

  if (myVR.clear() == 0) {
    Serial.println("Recognizer cleared.");
  } else {
    Serial.println("Not find VoiceRecognitionModule.");
    Serial.println("Please check connection and restart Arduino.");
    while (1);
  }

  // Загружаем все 7 команд (от 0 до 6)
  // Мы используем цикл, чтобы код был чище
  for (int i = 0; i < 7; i++) {
    if (myVR.load((uint8_t)i) >= 0) {
      Serial.print("Command "); 
      Serial.print(i); 
      Serial.println(" loaded");
    } else {
      Serial.print("Command "); 
      Serial.print(i); 
      Serial.println(" NOT loaded (Check training)");
    }
  }
}

void loop() {
  int ret;
  ret = myVR.recognize(buf, 50);
  
  if (ret > 0) {
    // Если команда распознана, buf[1] хранит индекс команды (0-6)
    switch (buf[1]) {
      
      case CMD_START: // (0) Старт
        actionStart();
        break;
        
      case CMD_FINISH: // (1) Финиш
        actionFinish();
        break;

      case CMD_LIGHT: // (2) Свет
        actionLight();
        break;
        
      case CMD_EFFECT: // (3) Эффект
        actionEffect();
        break;

      case CMD_DANCE: // (4) Танцуй
        actionDance();
        break;

      case CMD_CLOSER: // (5) Ближе
        actionCloser();
        break;

      case CMD_FURTHER: // (6) Дальше
        actionFurther();
        break;

      default:
        Serial.println("Unknown command");
        break;
    }
    
    /** Вывод информации в консоль */
    printVR(buf);
  }
}

// --- ФУНКЦИИ ДЕЙСТВИЙ (Сценарии освещения) ---

// 0. СТАРТ: Включить все зеленым
void actionStart() {
  for(int i=0; i<strip.numPixels(); i++) {
    strip.setPixelColor(i, strip.Color(0, 255, 0)); // Green
  }
  strip.show();
  Serial.println("Action: ALL GREEN");
}

// 1. ФИНИШ: Выключить всё
void actionFinish() {
  strip.clear(); // Очищает буфер (ставит 0,0,0)
  strip.show();
  Serial.println("Action: OFF");
}

// 2. СВЕТ: Включить все белым (как лампа)
void actionLight() {
  for(int i=0; i<strip.numPixels(); i++) {
    strip.setPixelColor(i, strip.Color(255, 255, 255)); // White
  }
  strip.show();
  Serial.println("Action: ALL WHITE");
}

// 3. ЭФФЕКТ: Первые 11 Красные, остальные Синие
void actionEffect() {
  for(int i=0; i<strip.numPixels(); i++) {
    if (i < 11) {
      strip.setPixelColor(i, strip.Color(255, 0, 0)); // Red
    } else {
      strip.setPixelColor(i, strip.Color(0, 0, 255)); // Blue
    }
  }
  strip.show();
  Serial.println("Action: RED / BLUE SPLIT");
}

// 4. ТАНЦУЙ: Четные - Фиолетовые, Нечетные - Выкл
void actionDance() {
  for(int i=0; i<strip.numPixels(); i++) {
    if (i % 2 == 0) { // Если номер четный (0, 2, 4...)
      strip.setPixelColor(i, strip.Color(128, 0, 128)); // Purple
    } else {
      strip.setPixelColor(i, strip.Color(0, 0, 0)); // Off
    }
  }
  strip.show();
  Serial.println("Action: EVEN PIXELS PURPLE");
}

// 5. БЛИЖЕ: Включить только первые 11 (Желтый)
void actionCloser() {
  for(int i=0; i<strip.numPixels(); i++) {
    if (i < 11) {
      strip.setPixelColor(i, strip.Color(255, 200, 0)); // Yellow
    } else {
      strip.setPixelColor(i, strip.Color(0, 0, 0)); // Остальные гасим
    }
  }
  strip.show();
  Serial.println("Action: FIRST HALF YELLOW");
}

// 6. ДАЛЬШЕ: Включить только последние 11 (Голубой/Cyan)
void actionFurther() {
  for(int i=0; i<strip.numPixels(); i++) {
    if (i >= 11) {
      strip.setPixelColor(i, strip.Color(0, 255, 255)); // Cyan
    } else {
      strip.setPixelColor(i, strip.Color(0, 0, 0)); // Начало гасим
    }
  }
  strip.show();
  Serial.println("Action: SECOND HALF CYAN");
}