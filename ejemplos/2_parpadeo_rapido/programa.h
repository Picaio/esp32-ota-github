#pragma once
// Parpadeo rapido: diez cambios por segundo
#define PIN_LED 2

void programaSetup() {
  pinMode(PIN_LED, OUTPUT);
}

void programaLoop() {
  digitalWrite(PIN_LED, HIGH);
  delay(100);
  digitalWrite(PIN_LED, LOW);
  delay(100);
}
