// ESP32 que se programa solo desde GitHub Pages.
// Tu código va en programa.h. Este archivo no se toca.
#include "config.h"
#include "actualizador.h"
#include "programa.h"

// Le dice al core que NO apruebe el firmware nuevo al arrancar:
// lo aprobamos nosotros después de la autoprueba.
extern "C" bool verifyRollbackLater() { return true; }

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\n=== Firmware v%d ===\n", FW_VERSION);
  actualizadorIniciar();     // corre aparte, en el núcleo 0
  programaSetup();
  programaListo = true;      // la autoprueba exige llegar hasta aquí
}

void loop() {
  programaLoop();
}
