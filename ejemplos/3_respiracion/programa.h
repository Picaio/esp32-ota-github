#pragma once
// Respiracion: el LED sube y baja suavemente con PWM
#define PIN_LED 2

void programaSetup() {
  ledcAttach(PIN_LED, 5000, 8);
}

void programaLoop() {
  for (int b = 0; b <= 255; b++) { ledcWrite(PIN_LED, b); delay(4); }
  for (int b = 255; b >= 0; b--) { ledcWrite(PIN_LED, b); delay(4); }
}
