#include <SoftwareSerial.h>
#include "VoiceRecognitionV3.h"
#include <Servo.h>

// VoiceRecognition Module on pins 2(RX), 3(TX)
VR myVR(3, 2);

uint8_t buf[64];

// Одна команда — её номер в модуле (например, 0)
#define CMD_VSTAVAI  (0)

Servo servo1;

void setup() {
  Serial.begin(115200);
  myVR.begin(9600);

  // Подключаем сервопривод
  servo1.attach(5);

  // Очищаем модуль
  if (myVR.clear() == 0) {
    Serial.println("VR module cleared");
  } else {
    Serial.println("VR module not found!");
    while (1);
  }

  // Загружаем одну голосовую команду
  if (myVR.load((uint8_t)CMD_VSTAVAI) >= 0) {
    Serial.println("Command loaded");
  }
}

void loop() {
  int ret = myVR.recognize(buf, 50);

  if (ret > 0) {
    if (buf[1] == CMD_VSTAVAI) {
      // Действие при команде "вставай"
      servo1.write(0);
      delay(500);
      servo1.write(180);
      delay(500);
    }
  }
}
