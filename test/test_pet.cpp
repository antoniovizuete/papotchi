// Prueba en el ordenador: c++ -std=c++11 -Isrc test/test_pet.cpp -o /tmp/t && /tmp/t
#include <cassert>
#include <cstdio>
#include <cstring>
#include "ajustes.h"
#include "pet.h"
#include "version.h"

static void ticks(Pet &p, int n, int azar = 99) { // azar 99 = sin rabietas
  for (int i = 0; i < n; i++) petTick(p, azar);
}

static bool nombre(const char *entrada, const char *esperado) {
  char s[MAX_NOMBRE + 1];
  limpiarNombre(entrada, s);
  return !strcmp(s, esperado);
}

static Pet nacida() { // ya fuera del huevo, con los ritmos normales
  Pet p;
  p.etapa = NINO;
  return p;
}

// Una cuidadora perfecta: atiende todo en cuanto aparece.
static void cuidar(Pet &p, bool educa) {
  while (!petOcupado(p) && p.hambre < MAX_CORAZONES) petComer(p, false);
  while (!petOcupado(p) && p.felicidad < MAX_CORAZONES) petComer(p, true);
  petLimpiar(p);
  petCurar(p);
  if (educa && p.capricho > 0) petEducar(p);
  if (p.dormido && p.luz) petLuz(p);
}

static void criar(Pet &p, uint32_t hasta, bool educa) {
  while (p.minutos < hasta) {
    petTick(p, 0); // azar 0 = rabieta siempre que pueda
    cuidar(p, educa);
  }
}

static Pet adulta(int forma, uint32_t minutos, int errores) {
  Pet p;
  p.etapa = ADULTO;
  p.forma = forma;
  p.minutos = minutos;
  p.errores = errores;
  p.hambre = p.felicidad = 4;
  petTick(p, 99);
  return p;
}

int main() {
  { // huevo: no pide nada ni se puede cuidar, y nace solo
    Pet p;
    assert(p.etapa == HUEVO && !petAtencion(p));
    assert(!strcmp(petComer(p, false), "Es un huevo") && p.hambre == 2);
    ticks(p, FIN_ETAPA[HUEVO]);
    assert(p.etapa == BEBE);
  }
  { // bien cuidada y educada: crece con la mejor forma en cada etapa
    Pet p;
    criar(p, FIN_ETAPA[BEBE], true);
    assert(p.etapa == NINO);
    criar(p, FIN_ETAPA[NINO], true);
    assert(p.etapa == ADOLESCENTE && p.forma == 0);
    criar(p, FIN_ETAPA[ADOLESCENTE], true);
    assert(p.etapa == ADULTO && p.forma == 0 && p.disciplina >= 50);
    uint32_t vejez = VIDA_ANIOS[0] * MIN_POR_ANIO;
    criar(p, vejez - 1, true);
    assert(p.etapa == ADULTO && p.forma == 0 && p.errores == 0); // el adulto ya no cambia
    petTick(p, 0);
    assert(p.etapa == MUERTO && !p.enfermo); // bien cuidada, muere de vieja
  }
  { // bien cuidada pero consentida: otra forma de adulto
    Pet p;
    criar(p, FIN_ETAPA[ADOLESCENTE], false);
    assert(p.etapa == ADULTO && p.forma == 1 && p.disciplina < 50);
  }
  { // la longevidad depende de la forma adulta y de los errores de cuidado
    uint32_t t = VIDA_ANIOS[3] * MIN_POR_ANIO - 1;
    assert(adulta(3, t, 0).etapa == MUERTO);      // la forma peor cuidada vive menos
    assert(adulta(0, t, 0).etapa == ADULTO);
    t = VIDA_ANIOS[0] * MIN_POR_ANIO - 2 * MIN_POR_ANIO;
    assert(adulta(0, t, 0).etapa == ADULTO);
    assert(adulta(0, t, 8).etapa == MUERTO);      // 8 errores = 2 años menos
  }
  { // mal cuidada (solo medicina): acumula errores y crece con las formas descuidadas
    Pet p;
    while (p.minutos < FIN_ETAPA[ADOLESCENTE]) { petTick(p, 99); petCurar(p); }
    assert(p.etapa == ADULTO && p.forma == 3);
  }
  { // abandonada del todo: enferma y muere mucho antes de hacerse adulta
    Pet p;
    ticks(p, 200);
    assert(p.etapa == MUERTO && p.minutos < FIN_ETAPA[ADOLESCENTE] && !petAtencion(p));
    uint32_t edad = p.minutos;
    ticks(p, 10);
    assert(p.minutos == edad && !strcmp(petComer(p, false), "")); // muerta, el tiempo se para
  }
  { // el descuido la deja hambrienta, triste, sucia y enferma
    Pet p = nacida();
    ticks(p, 28);
    assert(p.hambre == 0 && p.felicidad == 0 && p.cacas == 1 && !p.enfermo);
    ticks(p, 1);
    assert(p.enfermo && petNecesita(p) && petAnimo(p) == TRISTE);

    assert(!strcmp(petCurar(p), "Sano otra vez") && !p.enfermo);
    assert(!strcmp(petCurar(p), "No hace falta"));
    for (int i = 0; i < 4; i++) petComer(p, false);
    assert(p.hambre == 4 && p.peso == 9);
    assert(!strcmp(petComer(p, false), "No tiene hambre") && p.peso == 9); // llena, no come
    petComer(p, true);
    assert(p.felicidad == 1 && p.peso == 11); // el snack alegra y engorda más
    petJuego(p, true);
    assert(p.felicidad == 2 && p.peso == 10);
    petJuego(p, false);
    assert(p.felicidad == 2 && p.peso == 9);
  }
  { // sueño: se duerme sola, pide que apaguen la luz y despierta con la luz encendida
    Pet p = nacida();
    p.hambre = p.felicidad = 4;
    ticks(p, MIN_DESPIERTO);
    assert(p.dormido && p.luz && petAtencion(p));
    Pet antes = p;
    assert(petComer(p, false) == DUERME && petEducar(p) == DUERME && petCurar(p) == DUERME);
    assert(p.hambre == antes.hambre && p.felicidad == antes.felicidad);
    petLuz(p);
    assert(!p.luz && !petAtencion(p));
    assert(!strcmp(petLimpiar(p), "Todo limpio") && p.cacas == 0); // limpiar no la despierta
    ticks(p, MIN_DORMIDO);
    assert(!p.dormido && p.luz);
  }
  { // rabieta: avisa sin necesitar nada; educar sube la disciplina
    Pet p = nacida();
    p.hambre = p.felicidad = 4;
    petTick(p, 0);
    assert(p.capricho > 0 && petAtencion(p) && !petNecesita(p) && petAnimo(p) == ENFADADO);
    assert(!strcmp(petEducar(p), "Bien hecho") && p.disciplina == 25 && !petAtencion(p));
    assert(!strcmp(petEducar(p), "No era justo") && p.felicidad == 3); // regañar sin motivo
    petTick(p, 0);
    assert(p.capricho > 0);
    ticks(p, MIN_CAPRICHO);
    assert(p.capricho == 0 && p.disciplina == 15); // consentirla baja la disciplina
    p.disciplina = 100;
    ticks(p, 5, 0);
    assert(p.capricho == 0); // bien educada no tiene rabietas
  }
  { // nada se sale de rango por mucho tiempo que pase
    Pet p;
    for (int i = 0; i < 5000; i++) {
      petTick(p, i % 100);
      if (i % 7 == 0) petComer(p, true);
      assert(p.hambre >= 0 && p.hambre <= 4 && p.felicidad >= 0 && p.felicidad <= 4);
      assert(p.disciplina >= 0 && p.disciplina <= 100 && p.cacas <= 3 && p.peso >= 1 && p.peso <= 99 && p.errores >= 0);
    }
  }
  { // nombre que llega de la web
    assert(nombre("Luna", "Luna") && nombre("", ""));
    assert(nombre("Ñoña Lucía Ü", "Nona Lucia U"));
    assert(nombre("  Copo de nieve gigante", "Copo de niev")); // recorta a 12
    assert(nombre("<b>\"Lu\"&</b>", "bLub"));                  // nada de HTML
    assert(nombre("Mia \xF0\x9F\xA6\x84", "Mia") && nombre("a\xC3", "a")); // emoji y UTF-8 cortado
  }
  { // versión publicada en GitHub
    assert(versionDeUrl("https://github.com/u/r/releases/tag/v12") == 12);
    assert(versionDeUrl("https://github.com/u/r/releases") == 0); // aún sin publicar nada
    assert(versionDeUrl("") == 0 && versionDeUrl("https://github.com/u/r/releases/tag/v") == 0);
    assert(versionDeUrl("https://github.com/u/r/releases/tag/v2-beta") == 0);
    assert(versionDeUrl("https://github.com/u/r/releases/tag/v99999999999") == 0);
  }
  puts("ok");
}
