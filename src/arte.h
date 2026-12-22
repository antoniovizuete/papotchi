// Pixel art. Cada sprite es una lista de filas de texto y cada letra un color (ver colorDe);
// '.' es transparente. Para retocar un dibujo basta con cambiar letras.
// Vista previa en el ordenador: tools/vista.cpp
#pragma once
#include <stdint.h>
#include "ajustes.h"
#include "pet.h"

constexpr uint16_t rgb(int r, int g, int b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }

inline uint16_t colorDe(char c, uint16_t pelo, uint16_t sombra) {
  switch (c) {
    case 'F': return pelo;   // pelaje: cambia según la forma y si está enferma
    case 'f': return sombra; // manchas del pelaje
    case 'k': return rgb(30, 25, 40);
    case 'w': return rgb(255, 255, 255);
    case 'p': return rgb(255, 140, 180);
    case 'r': return rgb(235, 60, 60);
    case 'o': return rgb(255, 150, 40);
    case 'y': return rgb(255, 215, 60);
    case 'g': return rgb(90, 200, 90);
    case 'c': return rgb(80, 200, 240);
    case 'b': return rgb(70, 110, 235);
    case 'v': return rgb(160, 90, 220);
    case 'n': return rgb(140, 90, 50);
    case 's': return rgb(190, 190, 200);
    case 'd': return rgb(110, 110, 125);
  }
  return 0;
}

const int SIN_SILUETA = -1;

// Pinta un sprite con píxeles de k x k. Con silueta, todo en ese único color.
template <class Lienzo>
void pintar(Lienzo &l, const char *const *filas, int alto, int x, int y, int k,
            uint16_t pelo = 0, uint16_t sombra = 0, int silueta = SIN_SILUETA) {
  for (int j = 0; j < alto; j++)
    for (int i = 0; filas[j][i]; i++)
      if (filas[j][i] != '.')
        l.fillRect(x + i * k, y + j * k, k, k, silueta >= 0 ? silueta : colorDe(filas[j][i], pelo, sombra));
}

// ---------- la mascota: 16x16, con la cara en blanco (se pinta encima según el ánimo) ----------

static const char *const S_BEBE[16] = {
  "................",
  "................",
  "...kk......kk...",
  "..kFFk....kFFk..",
  "..kFFFkkkkFFFk..",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFpFFFFFFFFFFpFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  "..kkFFFFFFFFkk..",
  "....kkkkkkkk....",
};

static const char *const S_GATO[16] = { // niño: gatito atigrado
  "................",
  "..kk........kk..",
  ".kFFk......kFFk.",
  ".kFpFkkkkkkFpFk.",
  ".kFFFFfFFfFFFFk.",
  "kFFFFFfFFfFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "..kkFFFFFFFFkk..",
  "...kFFFFFFFFk.kk",
  "...kFFkFFkFFkkFk",
  "...kkk.kk.kkkkk.",
};

static const char *const S_CUERNITO[16] = { // adolescente bien cuidada: le asoma un cuerno
  ".......yy.......",
  "..kk...yy...kk..",
  ".kFFk..oy..kFFk.",
  ".kFpFkkyykkFpFk.",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "..kkFFFFFFFFkk..",
  "...kFFFFFFFFk.kk",
  "...kFFkFFkFFkkFk",
  "...kkk.kk.kkkkk.",
};

static const char *const S_DESPEINADO[16] = { // adolescente descuidada: mechón y parche en el ojo
  "................",
  "..kk...kk...kk..",
  ".kFFk.kFFk.kFFk.",
  ".kFpFkkFFkkFpFk.",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "..kkFFFFFFFFkk..",
  "...kFFFFFFFFk.kk",
  "...kFFkFFkFFkkFk",
  "...kkk.kk.kkkkk.",
};

static const char *const S_UNICORNIO[16] = { // adulta bien cuidada y educada
  ".......yy.......",
  ".......oy.......",
  "..kk...yy...kk..",
  ".kFFk..oy..kFFk.",
  ".kFpFkkyykkFpFk.",
  "krrFFFFFFFFFFFFk",
  "kooFFFFFFFFFFFFk",
  "kyyFFFFFFFFFFFFk",
  "kggFFFFFFFFFFFFk",
  "kbbFFssssssFFFFk",
  "kvvFFssssssFFFFk",
  ".kFFFFssssFFFFk.",
  "..kkFFFFFFFFkk.r",
  "...kFFFFFFFFk.oy",
  "...kFFkFFkFFkgb.",
  "...yyy.yy.yyy.v.",
};

static const char *const S_GATICORNIO[16] = { // adulta bien cuidada y consentida: gata con cuerno y alas
  ".......yy.......",
  "..kk...oy...kk..",
  ".kFFk..yy..kFFk.",
  ".kFpFkkoykkFpFk.",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFyFFFFFFFFFFyFk",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "wwkkFFFFFFFFkkww",
  ".wwkFFFFFFFFkww.",
  "...kFFkFFkFFk...",
  "...kkk.kk.kkk...",
};

static const char *const S_ELEGANTE[16] = { // adulta descuidada pero educada: gata con pajarita
  "................",
  "..kk........kk..",
  ".kFFk......kFFk.",
  ".kFpFkkkkkkFpFk.",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFwwwwwwFFFFk",
  "kFFFFwwwwwwFFFFk",
  ".kFFFFwwwwFFFFk.",
  "..kkFrrkkrrFkk..",
  "...kFFwwwwFFk.kk",
  "...kFFkwwkFFkkFk",
  "...kkk.kk.kkkkk.",
};

static const char *const S_CALLEJERO[16] = { // adulta descuidada y consentida: oreja rota y parche
  "................",
  "..k.........kk..",
  ".kFk.k.....kFFk.",
  ".kFFkFkkkkkFpFk.",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "..kkFFFFFFFFkk..",
  "...kFfFFFFfFk.kk",
  "...kFFkFFkFFkkfk",
  "...kkk.kk.kkkkk.",
};

// Segunda familia: empieza siendo un perro y acaba siendo un dinosaurio.

static const char *const S_CACHORRO[16] = { // bebé
  "................",
  "................",
  "................",
  "....kkkkkkkk....",
  "..kkFFFFFFFFkk..",
  ".kffFFFFFFFFffk.",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kffFFFFFFFFFFffk",
  ".kkFFFFFFFFFFkk.",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  "..kkFFFFFFFFkk..",
  "....kkkkkkkk....",
};

static const char *const S_PERRO[16] = { // niño: perrito con collar
  "................",
  "....kkkkkkkk....",
  "..kkFFFFFFFFkk..",
  ".kffFFFFFFFFffk.",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kffkFFFFFFFFkffk",
  ".kkkFFFFFFFFkkk.",
  "...kFFFFFFFFk...",
  "...krrrrrrrrk.kk",
  "...kFFFyyFFFkkFk",
  "...kFFkFFkFFkFk.",
  "...kkk.kk.kkkk..",
};

static const char *const S_PERROSAURIO[16] = { // adolescente bien cuidada: le sale una cresta de dinosaurio
  ".....g.gg.g.....",
  "....gggggggg....",
  "..kkkkkkkkkkkk..",
  ".kffFFFFFFFFffk.",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kfffFFFFFFFFfffk",
  "kffkFFFFFFFFkffk",
  ".kkkFFFFFFFFkkk.",
  "...kFFFFFFFFk...",
  "...kFFFFFFFFk.gg",
  "...kFFggggFFkkgk",
  "...kFFkFFkFFkgk.",
  "...kkk.kk.kkkk..",
};

static const char *const S_GOLFO[16] = { // adolescente descuidada: una oreja de punta y parche
  "..kk............",
  ".kffkkkkkkkk....",
  ".kffFFFFFFFFkk..",
  ".kffFFFFFFFFffk.",
  "kFFFFFFFFFFFfffk",
  "kFFffffFFFFFfffk",
  "kFFffffFFFFFfffk",
  "kFFffffFFFFFfffk",
  "kFFffffFFFFFfffk",
  "kFFFFFFFFFFFkffk",
  ".kFFFFFFFFFFkkk.",
  "..kFFFFFFFFFk...",
  "...kFFFFFFFFk.kk",
  "...kFfFFFFfFkkFk",
  "...kFFkFFkFFkFk.",
  "...kkk.kk.kkkk..",
};

static const char *const S_TRICERATOPS[16] = { // adulta bien cuidada y educada
  "....w......w....",
  "...kwk.kk.kwk...",
  "..kfwwkffkwwfk..",
  ".kfyfwFFFFwfyfk.",
  "kfffFFFFFFFFfffk",
  "kfyfFFFFFFFFfyfk",
  "kfffFFFFFFFFfffk",
  "kfyfFFFFFFFFfyfk",
  "kfffFFFFFFFFfffk",
  "kfyfFFFFFFFFfyfk",
  "kfffFFFFFFFFfffk",
  ".kkkFFFFFFFFkkk.",
  "...kFFFFFFFFk.kk",
  "...kFFwwwwFFkkFk",
  "...kFFkFFkFFkFk.",
  "...kkk.kk.kkkk..",
};

static const char *const S_ESTEGOSAURIO[16] = { // adulta bien cuidada y consentida: placas de colores
  ".......oo.......",
  "...oo.oooo.oo...",
  "..oooooooooooo..",
  ".ookkkkkkkkkkoo.",
  "..kFFFFFFFFFFk..",
  "ookFFFFFFFFFFkoo",
  "okFFFFFFFFFFFFko",
  ".kFFFFFFFFFFFFk.",
  "okFFFFFFFFFFFFko",
  ".kFpFFFFFFFFpFk.",
  ".kFFFFFFFFFFFFk.",
  "..kFFFFFFFFFFk.o",
  "...kFFFFFFFFk.ok",
  "...kFFwwwwFFkkFk",
  "...kFFkFFkFFkFk.",
  "...kkk.kk.kkkk..",
};

static const char *const S_BOMBIN[16] = { // adulta descuidada pero educada: dinosaurio con bombín y pajarita
  "....dddddddd....",
  "....dddddddd....",
  "....rrrrrrrr....",
  "..dddddddddddd..",
  ".kkFFFFFFFFFFkk.",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "...kFrrkkrrFk.kk",
  "...kFFwwwwFFkkFk",
  "...kFFkFFkFFkFk.",
  "...kkk.kk.kkkk..",
};

static const char *const S_TREX[16] = { // adulta descuidada y consentida: tiranosaurio con colmillos y parche
  "................",
  "...kk.kkkk.kk...",
  "..kffkFFFFkffk..",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFffffFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  ".kwkwkFFFFkwkwk.",
  "..kkFFwwwwFFkkFk",
  "...kFFkFFkFFkFk.",
  "...kkk.kk.kkkk..",
};

// Tercera familia: monstruitos inventados, de aire retro.

static const char *const S_GOTITA[16] = { // bebé
  "................",
  "................",
  ".......kk.......",
  "......kFFk......",
  ".....kFFFFk.....",
  "....kFFFFFFk....",
  "..kkFFFFFFFFkk..",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  ".kFpFFFFFFFFpFk.",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  "..kkFFFFFFFFkk..",
  "....kkkkkkkk....",
};

static const char *const S_ANTENAS[16] = { // niño: bolita con dos antenas
  "...cc......cc...",
  "...cc......cc...",
  "....k......k....",
  "....kkkkkkkk....",
  "..kkFFFFFFFFkk..",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "..kkFFFFFFFFkk..",
  "...kFFkkkkFFk...",
  "...kkkk..kkkk...",
};

static const char *const S_LUCERO[16] = { // adolescente bien cuidada: antena con estrella
  ".......yy.......",
  ".....yyyyyy.....",
  "......yyyy......",
  "......ykky......",
  "...kkkkkkkkkk...",
  "..kFFFFFFFFFFk..",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  "kkFFFFFFFFFFFFkk",
  "kFFFFFFFFFFFFFFk",
  "kkFFFFFFFFFFFFkk",
  ".kFFFFFFFFFFFFk.",
  ".kFFFffffffFFFk.",
  "..kFFffffffFFk..",
  "...kFFkkkkFFk...",
  "...kkkk..kkkk...",
};

static const char *const S_PELUSA[16] = { // adolescente descuidada: despeluchada
  "..k...k..k...k..",
  ".kFk.kFkkFk.kFk.",
  ".kFFkFFFFFFkFFk.",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  ".kFfFFfFFfFFfFk.",
  "..kkFFkkkkFFkk..",
  "...kkkk..kkkk...",
};

static const char *const S_ASTRO[16] = { // adulta bien cuidada y educada: estrella
  ".......kk.......",
  "......kFFk......",
  ".....kFFFFk.....",
  "....kFFFFFFk....",
  "kkkkFFFFFFFFkkkk",
  "kFFFFFFFFFFFFFFk",
  ".kFFFFFFFFFFFFk.",
  "..kFFFFFFFFFFk..",
  "..kFFFFFFFFFFk..",
  ".kFpFFFFFFFFpFk.",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFkkkkFFFFFk",
  "kFFFkk....kkFFFk",
  "kkkk........kkkk",
};

static const char *const S_SETA[16] = { // adulta bien cuidada y consentida: seta de lunares
  "....kkkkkkkk....",
  "..kkvvyyvvvvkk..",
  ".kvvvvyyvvvyyvk.",
  "kvyyvvvvvvvyyvvk",
  "kvyyvvvyyvvvvvvk",
  "kkkkkkkkkkkkkkkk",
  "..kFFFFFFFFFFk..",
  "..kFFFFFFFFFFk..",
  "..kFFFFFFFFFFk..",
  "..kpFFFFFFFFpk..",
  "..kFFFFFFFFFFk..",
  "..kFFFFFFFFFFk..",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  "..kkFFkkkkFFkk..",
  "...kkkk..kkkk...",
};

static const char *const S_ROBOT[16] = { // adulta descuidada pero educada: robot
  ".......rr.......",
  ".......kk.......",
  ".kkkkkkkkkkkkkk.",
  ".kFFFFFFFFFFFFk.",
  ".kFffffffffffFk.",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  "skFFFFFFFFFFFFks",
  "skFFFFFFFFFFFFks",
  "skFFFFFFFFFFFFks",
  ".kFFFFFFFFFFFFk.",
  ".kFFFFFFFFFFFFk.",
  ".kkkkkkkkkkkkkk.",
  "...kFgFyFrFFk...",
  "...kFFkkkkFFk...",
  "...kkkk..kkkk...",
};

static const char *const S_OGRO[16] = { // adulta descuidada y consentida: monstruo con cuernos y colmillos
  "ww............ww",
  "kwwk........kwwk",
  ".kwwkkkkkkkkwwk.",
  "..kFFFFFFFFFFk..",
  ".kFFFFFFFFFFFFk.",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFFFFFFFFFFFFk",
  "kFFFwFFFFFFwFFFk",
  ".kffFffFFffFffk.",
  "..kkFFkkkkFFkk..",
  "...kkkk..kkkk...",
};

// Cara: 8 de ancho, se pinta en la columna 4 del cuerpo; ojos en la fila 6 y boca en la 9.
static const char *const OJOS_ABIERTOS[3] = {"........", "wk....wk", "kk....kk"};
static const char *const OJOS_CERRADOS[3] = {"........", "........", "kk....kk"};
static const char *const OJOS_ENFADADOS[3] = {"k......k", "kk....kk", "kk....kk"};
static const char *const OJOS_TRISTES[3] = {".k....k.", "wk....wk", "kk....kk"};
static const char *const BOCA_SONRISA[3] = {"...pp...", "..k..k..", "...kk..."};
static const char *const BOCA_PENA[3] = {"...pp..c", "...kk..c", "..k..k.."}; // con lágrima
static const char *const BOCA_RECTA[3] = {"...pp...", "..kkkk..", "........"};
static const char *const BOCA_DORMIDA[3] = {"...pp...", "...kk...", "........"};

struct Forma { const char *const *cuerpo; uint16_t pelo, sombra; }; // sombra: manchas del pelaje

// Por familia: bebé, niño, 2 adolescentes y 4 adultas. El orden es el de NOMBRES_FAMILIA (main.cpp).
static const Forma FAMILIAS[N_FAMILIAS][8] = {
  {{S_BEBE, rgb(255, 236, 170), 0},
   {S_GATO, rgb(255, 170, 70), rgb(220, 120, 30)},
   {S_CUERNITO, rgb(255, 245, 225), 0},
   {S_DESPEINADO, rgb(175, 175, 190), rgb(120, 120, 140)},
   {S_UNICORNIO, rgb(255, 255, 255), 0},
   {S_GATICORNIO, rgb(215, 170, 255), 0},
   {S_ELEGANTE, rgb(180, 200, 225), 0},
   {S_CALLEJERO, rgb(205, 150, 95), rgb(150, 100, 55)}},
  {{S_CACHORRO, rgb(255, 230, 190), rgb(190, 130, 80)},
   {S_PERRO, rgb(240, 190, 120), rgb(150, 95, 50)},
   {S_PERROSAURIO, rgb(255, 225, 170), rgb(200, 140, 80)},
   {S_GOLFO, rgb(190, 185, 190), rgb(115, 105, 120)},
   {S_TRICERATOPS, rgb(110, 205, 200), rgb(50, 135, 155)},
   {S_ESTEGOSAURIO, rgb(190, 155, 240), 0},
   {S_BOMBIN, rgb(130, 180, 240), 0},
   {S_TREX, rgb(230, 125, 95), rgb(160, 70, 65)}},
  {{S_GOTITA, rgb(120, 215, 245), 0},
   {S_ANTENAS, rgb(255, 170, 200), 0},
   {S_LUCERO, rgb(255, 185, 135), rgb(255, 230, 200)},
   {S_PELUSA, rgb(165, 155, 200), rgb(110, 100, 145)},
   {S_ASTRO, rgb(255, 220, 90), 0},
   {S_SETA, rgb(255, 235, 210), 0},
   {S_ROBOT, rgb(190, 200, 215), rgb(90, 110, 140)},
   {S_OGRO, rgb(215, 95, 150), rgb(150, 55, 110)}},
};

const int ESCALA[] = {0, 3, 4, 5, 6, 0}; // tamaño del píxel por etapa: crece al evolucionar

// Pinta la mascota centrada en cx y con los pies en pieY. Solo para etapas BEBE..ADULTO.
template <class Lienzo>
void pintarMascota(Lienzo &l, const Pet &p, int familia, int cx, int pieY, bool parpadeo, int silueta = SIN_SILUETA,
                   int k = 0) { // k: tamaño del píxel; 0 = el de su etapa
  int forma = p.etapa == BEBE ? 0 : p.etapa == NINO ? 1 : p.etapa == ADOLESCENTE ? 2 + p.forma : 4 + p.forma;
  const Forma &f = FAMILIAS[familia][forma];
  if (!k) k = ESCALA[p.etapa];
  int x = cx - 8 * k, y = pieY - 16 * k;
  uint16_t pelo = p.enfermo ? rgb(170, 215, 120) : f.pelo; // enferma se pone verdosa
  pintar(l, f.cuerpo, 16, x, y, k, pelo, f.sombra, silueta);
  if (silueta >= 0) return;

  Animo a = petAnimo(p);
  const char *const *ojos = p.dormido || parpadeo ? OJOS_CERRADOS
                          : a == ENFADADO ? OJOS_ENFADADOS : a == TRISTE ? OJOS_TRISTES : OJOS_ABIERTOS;
  const char *const *boca = p.dormido ? BOCA_DORMIDA
                          : a == ENFADADO ? BOCA_RECTA : a == TRISTE ? BOCA_PENA : BOCA_SONRISA;
  pintar(l, ojos, 3, x + 4 * k, y + 6 * k, k);
  pintar(l, boca, 3, x + 4 * k, y + 9 * k, k);
}

// ---------- huevo, caca e iconos ----------

static const char *const S_CASCARON[16] = {
  "................",
  "......kkkk......",
  ".....kwwwwk.....",
  "....kwwwwwwk....",
  "...kwwppwwwwk...",
  "...kwwppwwwwk...",
  "..kwwwwwwwccwk..",
  "..kwwwwwwwccwk..",
  "..kwwwwwwwwwwk..",
  "..kwyywwwwwwwk..",
  "..kwyywwwppwwk..",
  "..kwwwwwwppwwk..",
  "...kwwwwwwwwk...",
  "...kwwwwwwwwk...",
  "....kkwwwwkk....",
  "......kkkk......",
};

static const char *const S_CACA[8] = {
  "...nn...",
  "..nnn...",
  "..nnnn..",
  ".nnnnnn.",
  ".nnnnnn.",
  "nnknnknn",
  "nnnnnnnn",
  ".nnnnnn.",
};

// Iconos de 12x12, sin negro para que se vean sobre la barra oscura.
static const char *const S_MANZANA[12] = {
  "......gg....",
  ".....n......",
  "..rrr.rrr...",
  ".rrrrrrrrr..",
  "rrwrrrrrrrr.",
  "rrwrrrrrrrr.",
  "rrrrrrrrrrr.",
  "rrrrrrrrrrr.",
  ".rrrrrrrrr..",
  ".rrrrrrrrr..",
  "..rrr.rrr...",
  "............",
};

static const char *const S_BOMBILLA[12] = {
  "....yyyy....",
  "...yyyyyy...",
  "..yywyyyyy..",
  "..ywyyyyyy..",
  "..yyyyyyyy..",
  "..yyyyyyyy..",
  "...yyyyyy...",
  "....yyyy....",
  "....ssss....",
  "....dddd....",
  "....ssss....",
  ".....dd.....",
};

static const char *const S_PELOTA[12] = {
  "....rrrr....",
  "..rrrrwwbb..",
  ".rrrrwwbbbb.",
  ".rrrwwwbbbb.",
  "rrrwwwbbbbbb",
  "rrwwwwbbbbbb",
  "wwwwyyyybbbb",
  "wwyyyyyyyybb",
  ".yyyyyyyyyy.",
  ".yyyyyyyyyy.",
  "..yyyyyyyy..",
  "....yyyy....",
};

static const char *const S_BOTIQUIN[12] = {
  "............",
  ".wwwwwwwwww.",
  ".wwwwwwwwww.",
  ".wwwwrrwwww.",
  ".wwwwrrwwww.",
  ".wwrrrrrrww.",
  ".wwrrrrrrww.",
  ".wwwwrrwwww.",
  ".wwwwrrwwww.",
  ".wwwwwwwwww.",
  ".wwwwwwwwww.",
  "............",
};

static const char *const S_GOTA[12] = {
  ".....cc.....",
  ".....cc.....",
  "....cccc....",
  "....cccc....",
  "...cccccc...",
  "..cccccccc..",
  "..cwcccccc..",
  ".ccwccccccc.",
  ".cccccccccc.",
  ".cccccccccc.",
  "..cccccccc..",
  "....cccc....",
};

static const char *const S_CORAZON[12] = {
  "............",
  "..rrr..rrr..",
  ".rrrrrrrrrr.",
  "rrwrrrrrrrrr",
  "rrwrrrrrrrrr",
  "rrrrrrrrrrrr",
  ".rrrrrrrrrr.",
  "..rrrrrrrr..",
  "...rrrrrr...",
  "....rrrr....",
  ".....rr.....",
  "............",
};

static const char *const S_BOCADILLO[12] = { // educar: una regañina
  ".wwwwwwwwww.",
  "wwwwwrrwwwww",
  "wwwwwrrwwwww",
  "wwwwwrrwwwww",
  "wwwwwrrwwwww",
  "wwwwwwwwwwww",
  "wwwwwrrwwwww",
  "wwwwwwwwwwww",
  ".wwwwwwwwww.",
  "...www......",
  "..ww........",
  ".w..........",
};

static const char *const S_COPA[12] = { // carrera
  "............",
  "..yyyyyyyy..",
  "yyywyyyyyyyy",
  "y.ywyyyyyy.y",
  "y.ywyyyyyy.y",
  "yyyyyyyyyyyy",
  "...yyyyyy...",
  "....yyyy....",
  ".....yy.....",
  ".....yy.....",
  "...nnnnnn...",
  "...nnnnnn...",
};

static const char *const S_WIFI[12] = { // ajustes por web
  "............",
  "..cccccccc..",
  ".cccccccccc.",
  "ccc......ccc",
  "c..cccccc..c",
  "..cccccccc..",
  "..cc....cc..",
  "............",
  ".....cc.....",
  "....cccc....",
  ".....cc.....",
  "............",
};

static const char *const S_CAMPANA[12] = {
  ".....yy.....",
  "....yyyy....",
  "...yyyyyy...",
  "...ywyyyy...",
  "..yywyyyyy..",
  "..yyyyyyyy..",
  "..yyyyyyyy..",
  ".yyyyyyyyyy.",
  "yyyyyyyyyyyy",
  "............",
  ".....oo.....",
  ".....oo.....",
};

static const char *const S_PIRULETA[12] = { // snack
  "....pppp....",
  "..ppwwpppp..",
  ".ppwwppwwpp.",
  ".pwwppwwppp.",
  ".pppwwppwwp.",
  ".ppwwppwwpp.",
  "..ppppwwpp..",
  "....pppp....",
  ".....ww.....",
  ".....ww.....",
  ".....ww.....",
  ".....ww.....",
};
