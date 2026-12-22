// Ajustes comunes y limpieza del nombre que llega desde la web. Sin hardware: se prueba en el ordenador.
#pragma once
#include <stddef.h>

const size_t MAX_NOMBRE = 12;
const int N_FAMILIAS = 3; // familias de dibujos: ver FAMILIAS en arte.h

// Deja solo letras, números, espacios y guiones: es lo que sabe pintar la fuente y no puede
// colar HTML en la página. Las tildes y la ñ (UTF-8) pasan a su letra base. salida: MAX_NOMBRE + 1.
inline void limpiarNombre(const char *entrada, char *salida) {
  static const char BASE[] = "AAAAAA?CEEEEIIII?NOOOOO??UUUU???"; // À..ß; en minúsculas, à..ÿ
  size_t n = 0;
  for (const unsigned char *p = (const unsigned char *)entrada; *p && n < MAX_NOMBRE; p++) {
    char c = *p;
    if (*p == 0xC3 && p[1] >= 0x80 && p[1] <= 0xBF) {
      p++;
      c = BASE[*p & 0x1F];
      if (c != '?' && *p >= 0xA0) c += 'a' - 'A';
    }
    bool letra = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    if (letra || (n > 0 && (c == ' ' || c == '-'))) salida[n++] = c; // sin espacios al principio
  }
  while (n > 0 && salida[n - 1] == ' ') n--;
  salida[n] = 0;
}
