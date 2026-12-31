#pragma once
// Falla a proposito: compila bien, pero se cae al arrancar.
// Sirve para mostrar que el ESP32 vuelve solo a la version anterior.
#define PIN_LED 2

void programaSetup() {
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);
  delay(3000);
  abort();
}

void programaLoop() {
}
