#pragma once
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <Preferences.h>
#include <esp_ota_ops.h>
#include "config.h"
#include "manifiesto.h"

#if ESP_ARDUINO_VERSION < ESP_ARDUINO_VERSION_VAL(3, 3, 13)
#error "Actualiza la placa 'esp32 by Espressif' a la version 3.3.13 o superior"
#endif

// GitHub Actions pone aquí el número de versión al compilar.
// La carga por USB es la v0, así que siempre se actualiza a la publicada.
#ifndef FW_VERSION
#define FW_VERSION 0
#endif

#define URL_BASE "https://" GITHUB_USUARIO ".github.io/" GITHUB_REPO "/"
#define PIN_BOOT 0
#define MS_ESTABLE 15000UL        // tiempo sin reiniciarse para aprobar
#define MS_LIMITE_PRUEBA 120000UL // si no aprueba en este tiempo, se devuelve

volatile bool programaListo = false;
static Preferences memoria;

// ---------- WiFi: se pide una vez por USB y queda en el ESP32, NO en GitHub ----------
static String pedirPorSerial(const char *mensaje) {
  Serial.println(mensaje);
  while (true) {
    if (Serial.available()) {
      String s = Serial.readStringUntil('\n');
      s.trim();
      if (s.length()) return s;
    }
    delay(20);
  }
}

static void conectarWiFi() {
  String red = memoria.getString("red", "");
  String clave = memoria.getString("clave", "");
  if (red == "") {
    red = pedirPorSerial("Escribe el nombre de tu red WiFi (2.4 GHz) y pulsa Enter:");
    clave = pedirPorSerial("Escribe la clave y pulsa Enter:");
    memoria.putString("red", red);
    memoria.putString("clave", clave);
  }
  Serial.printf("[OTA] Conectando a %s (manten BOOT 5 s para cambiar de red)\n", red.c_str());
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(red.c_str(), clave.c_str());
}

static void revisarBotonBoot() {
  static uint32_t desde = 0;
  if (digitalRead(PIN_BOOT) == HIGH) { desde = 0; return; }
  if (desde == 0) desde = millis();
  if (millis() - desde > 5000) {
    Serial.println("[OTA] Borrando la red guardada y reiniciando");
    memoria.remove("red");
    memoria.remove("clave");
    delay(200);
    ESP.restart();
  }
}

// ---------- Consulta y descarga ----------
static bool consultarManifiesto(Manifiesto &m) {
  NetworkClientSecure cliente;
  cliente.useBuiltinCACertBundle();   // valida el certificado HTTPS del servidor
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(10000);
  if (!http.begin(cliente, String(URL_BASE "version.json?t=") + String(esp_random()))) return false;
  int codigo = http.GET();
  bool ok = false;
  if (codigo == HTTP_CODE_OK) {
    String json = http.getString();
    ok = leerManifiesto(json.c_str(), m);
    if (!ok) Serial.println("[OTA] version.json no es valido");
  } else {
    Serial.printf("[OTA] No pude leer version.json (codigo %d)\n", codigo);
  }
  http.end();
  return ok;
}

static bool instalar(const Manifiesto &m) {
  NetworkClientSecure cliente;
  cliente.useBuiltinCACertBundle();
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(10000);
  if (!http.begin(cliente, String(URL_BASE) + m.archivo)) return false;
  int codigo = http.GET();
  if (codigo != HTTP_CODE_OK || http.getSize() != (int)m.tamano) {
    Serial.printf("[OTA] Descarga rechazada (codigo %d, %d bytes)\n", codigo, http.getSize());
    http.end();
    return false;
  }
  // Escribe en la partición inactiva: el programa actual sigue corriendo.
  if (!Update.begin(m.tamano) || !Update.setSHA256(m.sha256)) {
    Serial.printf("[OTA] No pude iniciar: %s\n", Update.errorString());
    Update.abort();
    http.end();
    return false;
  }
  NetworkClient *flujo = http.getStreamPtr();
  static uint8_t bufer[2048];
  size_t total = 0;
  int ultimo = -10;
  uint32_t ultimoDato = millis();
  while (total < m.tamano && millis() - ultimoDato < 15000) {
    int hay = flujo->available();
    if (hay <= 0) { delay(5); continue; }
    size_t pedir = min(min((size_t)hay, sizeof(bufer)), m.tamano - total);
    int n = flujo->read(bufer, pedir);
    if (n <= 0) { delay(5); continue; }
    if (Update.write(bufer, n) != (size_t)n) break;
    total += n;
    ultimoDato = millis();
    int pct = (uint64_t)total * 100 / m.tamano;
    if (pct >= ultimo + 10) { ultimo = pct; Serial.printf("[OTA] %d%%\n", pct); }
    delay(1);
  }
  http.end();
  // end() comprueba el SHA-256 y solo entonces cambia la partición de arranque.
  if (total != m.tamano || !Update.end()) {
    Serial.printf("[OTA] Descarga fallida: %s\n", Update.errorString());
    Update.abort();
    return false;
  }
  return true;
}

// ---------- Tarea independiente: funciona aunque tu programa use delay() ----------
static void tareaOTA(void *) {
  esp_ota_img_states_t estado = ESP_OTA_IMG_UNDEFINED;
  esp_ota_get_state_partition(esp_ota_get_running_partition(), &estado);
  bool enPrueba = (estado == ESP_OTA_IMG_PENDING_VERIFY);

  // Si instalamos una versión y no es la que arrancó, es que falló y nos devolvimos.
  int pendiente = memoria.getInt("pendiente", 0);
  if (pendiente != 0 && pendiente != FW_VERSION) {
    memoria.putInt("bloqueada", pendiente);
    Serial.printf("[OTA] La v%d fallo. Regresamos a la v%d\n", pendiente, FW_VERSION);
  }
  // Durante la prueba la nota se conserva: si el programa se cae, así lo sabremos.
  if (pendiente != 0 && !enPrueba) memoria.putInt("pendiente", 0);
  int bloqueada = memoria.getInt("bloqueada", 0);
  if (enPrueba) Serial.printf("[OTA] v%d en periodo de prueba\n", FW_VERSION);

  uint32_t ultimaConsulta = 0;
  bool primera = true, avisoIP = false;
  while (true) {
    delay(100);
    revisarBotonBoot();

    if (enPrueba && millis() > MS_LIMITE_PRUEBA) {
      Serial.println("[OTA] No paso la autoprueba: vuelvo a la version anterior");
      delay(200);
      esp_ota_mark_app_invalid_rollback_and_reboot();
    }
    if (WiFi.status() != WL_CONNECTED) continue;
    if (!avisoIP) {
      avisoIP = true;
      Serial.printf("[OTA] WiFi listo, IP %s\n", WiFi.localIP().toString().c_str());
    }
    if (!primera && millis() - ultimaConsulta < SEGUNDOS_ENTRE_CONSULTAS * 1000UL) continue;

    Manifiesto m;
    bool servidorOk = consultarManifiesto(m);
    ultimaConsulta = millis();
    primera = false;
    if (!servidorOk) continue;

    // Autoprueba: arrancó, lleva un rato estable y puede volver a actualizarse.
    if (enPrueba) {
      if (!programaListo || millis() < MS_ESTABLE) continue;
      esp_ota_mark_app_valid_cancel_rollback();
      enPrueba = false;
      memoria.putInt("pendiente", 0);
      Serial.printf("[OTA] v%d aprobada\n", FW_VERSION);
    }

    if (m.version <= FW_VERSION || m.version == bloqueada) continue;

    Serial.printf("[OTA] Nueva version: v%d -> v%d\n", FW_VERSION, m.version);
    if (instalar(m)) {
      memoria.putInt("pendiente", m.version);
      Serial.println("[OTA] Listo. Reiniciando con el programa nuevo");
      delay(300);
      ESP.restart();
    }
  }
}

void actualizadorIniciar() {
  pinMode(PIN_BOOT, INPUT_PULLUP);
  memoria.begin("ota", false);
  conectarWiFi();
  xTaskCreatePinnedToCore(tareaOTA, "ota", 12288, nullptr, 1, nullptr, 0);
}
