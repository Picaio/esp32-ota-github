#pragma once
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Lee version.json, que siempre genera nuestro workflow con este formato:
// {"version":12,"archivo":"firmware-12.bin","tamano":1048576,"sha256":"..."}
struct Manifiesto {
  int version;
  size_t tamano;
  char archivo[48];
  char sha256[65];
};

static const char *buscarValor(const char *json, const char *clave) {
  char patron[32];
  snprintf(patron, sizeof(patron), "\"%s\"", clave);
  const char *p = strstr(json, patron);
  if (!p) return nullptr;
  p += strlen(patron);
  while (*p == ' ' || *p == ':' || *p == '\n') p++;
  return p;
}

static bool leerTexto(const char *json, const char *clave, char *destino, size_t max) {
  const char *p = buscarValor(json, clave);
  if (!p || *p != '"') return false;
  const char *fin = strchr(++p, '"');
  if (!fin || (size_t)(fin - p) >= max) return false;
  memcpy(destino, p, fin - p);
  destino[fin - p] = 0;
  return true;
}

static bool leerManifiesto(const char *json, Manifiesto &m) {
  const char *v = buscarValor(json, "version");
  const char *t = buscarValor(json, "tamano");
  if (!v || !t) return false;
  m.version = atoi(v);
  m.tamano = strtoul(t, nullptr, 10);
  return m.version > 0 && m.tamano > 0
         && leerTexto(json, "archivo", m.archivo, sizeof(m.archivo))
         && leerTexto(json, "sha256", m.sha256, sizeof(m.sha256))
         && strlen(m.sha256) == 64;
}
