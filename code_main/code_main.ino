#include <Servo.h>

#define SERVO4_PIN 7
Servo s4;

int pos = 0;          // текущая позиция
int direction = 1;    // 1 — вправо, -1 — влево

void setup() {
  s4.attach(SERVO4_PIN);
  s4.write(0);        // старт в крайнем положении
  delay(500);
}

void loop() {
  s4.write(pos);
  delay(20);          // скорость (увеличь — будет медленнее)

  pos += direction;

  if (pos >= 180) direction = -1;   // достигли +90 (180)
  if (pos <= 0)   direction = 1;    // достигли -90 (0)
}
