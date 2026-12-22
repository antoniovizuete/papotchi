// Vista previa del pixel art en el ordenador, sin placa. Comprueba el tamaño de cada sprite
// y escribe una lámina BMP con todas las formas, ánimos e iconos:
//   c++ -std=c++11 -Isrc tools/vista.cpp -o /tmp/vista && /tmp/vista /tmp/potchi.bmp
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include "arte.h"

struct Lienzo {
  int w, h;
  std::vector<uint16_t> px;
  Lienzo(int w, int h, uint16_t fondo) : w(w), h(h), px(w * h, fondo) {}
  void fillRect(int x, int y, int rw, int rh, uint16_t c) {
    for (int j = y; j < y + rh; j++)
      for (int i = x; i < x + rw; i++)
        if (i >= 0 && i < w && j >= 0 && j < h) px[j * w + i] = c;
  }
  void guardar(const char *ruta) const { // BMP de 24 bits
    int fila = (w * 3 + 3) & ~3, total = 54 + fila * h;
    unsigned char cab[54] = {'B', 'M'};
    auto u32 = [&](int pos, int v) { memcpy(cab + pos, &v, 4); };
    u32(2, total); u32(10, 54); u32(14, 40); u32(18, w); u32(22, h);
    cab[26] = 1; cab[28] = 24;
    FILE *f = fopen(ruta, "wb");
    assert(f);
    fwrite(cab, 1, 54, f);
    std::vector<unsigned char> linea(fila);
    for (int j = h - 1; j >= 0; j--) {
      for (int i = 0; i < w; i++) {
        uint16_t c = px[j * w + i];
        linea[i * 3] = (c & 0x1F) << 3;
        linea[i * 3 + 1] = ((c >> 5) & 0x3F) << 2;
        linea[i * 3 + 2] = (c >> 11) << 3;
      }
      fwrite(linea.data(), 1, fila, f);
    }
    fclose(f);
  }
};

static void medir(const char *nombre, const char *const *filas, int alto, int ancho) {
  for (int j = 0; j < alto; j++)
    if ((int)strlen(filas[j]) != ancho) {
      fprintf(stderr, "%s: la fila %d mide %d y debe medir %d\n", nombre, j, (int)strlen(filas[j]), ancho);
      assert(false);
    }
}
#define MEDIR(s, alto, ancho) medir(#s, s, alto, ancho)

int main(int argc, char **argv) {
  for (const auto &familia : FAMILIAS)
    for (const Forma &f : familia) medir("mascota", f.cuerpo, 16, 16);
  MEDIR(S_CASCARON, 16, 16); MEDIR(S_CACA, 8, 8);
  MEDIR(OJOS_ABIERTOS, 3, 8); MEDIR(OJOS_CERRADOS, 3, 8); MEDIR(OJOS_ENFADADOS, 3, 8); MEDIR(OJOS_TRISTES, 3, 8);
  MEDIR(BOCA_SONRISA, 3, 8); MEDIR(BOCA_PENA, 3, 8); MEDIR(BOCA_RECTA, 3, 8); MEDIR(BOCA_DORMIDA, 3, 8);
  const char *const *const iconos[] = {S_MANZANA, S_BOMBILLA, S_PELOTA,    S_BOTIQUIN, S_GOTA,
                                       S_CORAZON, S_BOCADILLO, S_CAMPANA, S_PIRULETA, S_WIFI, S_COPA};
  for (auto icono : iconos) medir("icono", icono, 12, 12);

  const uint16_t cielo = rgb(200, 230, 255), barra = rgb(40, 44, 80);
  Lienzo l(840, 550, cielo);

  // Filas 1, 4 y 5: las ocho formas de cada familia, contentas. Fila 2: ánimos de una adolescente.
  for (int i = 0; i < 8; i++) {
    Pet p;
    p.hambre = p.felicidad = 4;
    p.etapa = i == 0 ? BEBE : i == 1 ? NINO : i < 4 ? ADOLESCENTE : ADULTO;
    p.forma = i < 2 ? 0 : i < 4 ? i - 2 : i - 4;
    pintarMascota(l, p, 0, 52 + i * 104, 104, false);
    pintarMascota(l, p, 1, 52 + i * 104, 434, false);
    pintarMascota(l, p, 2, 52 + i * 104, 544, false);
  }
  for (int i = 0; i < 7; i++) {
    Pet p;
    p.etapa = ADOLESCENTE;
    p.hambre = p.felicidad = 4;
    if (i == 1) p.hambre = 0;      // triste
    if (i == 2) p.capricho = 1;    // enfadada
    if (i == 3) p.dormido = true;
    if (i == 4) p.enfermo = true;
    pintarMascota(l, p, 0, 52 + i * 104, 204, i == 5, i == 6 ? rgb(45, 50, 90) : SIN_SILUETA);
  }
  pintar(l, S_CASCARON, 16, 750, 130, 4);

  // Fila 3: iconos sobre la barra, caca y corazón vacío.
  l.fillRect(0, 220, 840, 110, barra);
  for (int i = 0; i < 11; i++) pintar(l, iconos[i], 12, 20 + i * 58, 240, 4);
  pintar(l, S_CORAZON, 12, 660, 240, 4, 0, 0, rgb(150, 160, 185));
  l.fillRect(730, 236, 60, 60, cielo);
  pintar(l, S_CACA, 8, 742, 248, 4);

  l.guardar(argc > 1 ? argv[1] : "potchi.bmp");
  puts("ok");
}
