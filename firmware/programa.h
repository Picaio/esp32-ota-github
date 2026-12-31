#pragma once
// Parpadeo lento: un segundo encendido, un segundo apagado
#define PIN_LED 2

void programaSetup() {
  pinMode(PIN_LED, OUTPUT);
}

void programaLoop() {
  digitalWrite(PIN_LED, HIGH);
  delay(2000);
  digitalWrite(PIN_LED, LOW);
  delay(2000);
}
