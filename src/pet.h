// Reglas de la mascota, sin nada de hardware: se pueden probar en el ordenador.
#pragma once
#include <stdint.h>

const int MAX_CORAZONES = 4;
// Ritmos, en minutos de vida (un tick = un minuto). Tocar aquí para ajustar la dificultad.
const int MIN_HAMBRE = 10;    // cada cuánto pierde un corazón de hambre (el bebé, el doble de rápido)
const int MIN_FELICIDAD = 12; // cada cuánto pierde un corazón de felicidad
const int MIN_CACA = 20;      // cada cuánto ensucia
const int MIN_DESPIERTO = 45; // cuánto aguanta despierta
const int MIN_DORMIDO = 10;   // cuánto duerme
const int MIN_DESCUIDO = 10;  // minutos sucia o hambrienta hasta enfermar
const int MIN_CAPRICHO = 5;   // cuánto dura una rabieta si nadie la corrige
const int MIN_ERROR = 10;     // minutos sin atender una necesidad = un error de cuidado
const int MIN_MUERTE = 60;    // minutos enferma sin medicina hasta morir
const int MAX_ERRORES = 2;    // errores por etapa que aún cuentan como buen cuidado
// Escala del tiempo: un año de la mascota equivale a un día del diseño original.
// shortcut: sin reloj solo cuenta el tiempo encendida, así que un año = 1 hora de juego;
// con la placa siempre encendida y hora real, sería 1440 (y FIN_ETAPA en la misma proporción)
const int MIN_POR_ANIO = 60;
// Años que vive cada forma adulta si no comete errores; cada error de cuidado de adulta le quita 1/4 de año.
const int VIDA_ANIOS[] = {22, 17, 13, 10};

enum Etapa { HUEVO, BEBE, NINO, ADOLESCENTE, ADULTO, MUERTO };
// Minuto de vida en que termina cada etapa: huevo 1 min, bebé 5 min, niño 2 años, adolescente 2 años y medio.
const uint32_t FIN_ETAPA[] = {1, 6, 126, 276};

struct Pet {
  int etapa = HUEVO;
  int forma = 0;                 // aspecto dentro de la etapa, según cómo se la cuidó
  int hambre = 2, felicidad = 2; // corazones llenos, 0..MAX_CORAZONES
  int disciplina = 0;            // 0..100
  int peso = 5;                  // 1..99
  uint32_t minutos = 0;          // edad
  int cacas = 0;                 // 0..3 en pantalla
  int reloj = 0;                 // minutos que lleva despierta o dormida
  int descuido = 0;              // minutos seguidos sucia o hambrienta
  int capricho = 0;              // minutos de rabieta que le quedan; 0 = ninguna
  int sinAtender = 0;            // minutos seguidos con una necesidad sin atender
  int errores = 0;               // errores de cuidado en la etapa actual
  int malita = 0;                // minutos seguidos enferma
  bool enfermo = false, dormido = false, luz = true;
};

enum Animo { CONTENTO, TRISTE, ENFADADO };

static const char *const DUERME = "Shhh, duerme";

inline void baja(int &v) { if (v > 0) v--; }
inline void sube(int &v) { if (v < MAX_CORAZONES) v++; }

// Por qué no se la puede cuidar ahora mismo, o nullptr si sí se puede.
inline const char *petOcupado(const Pet &p) {
  if (p.etapa == HUEVO) return "Es un huevo";
  if (p.etapa == MUERTO) return "";
  return p.dormido ? DUERME : nullptr;
}

// Necesita un cuidado de verdad.
inline bool petNecesita(const Pet &p) {
  if (p.etapa == HUEVO || p.etapa == MUERTO) return false;
  if (p.dormido) return p.luz; // dormida solo pide que le apaguen la luz: lo demás no se puede atender
  return p.hambre == 0 || p.felicidad == 0 || p.enfermo || p.cacas >= 2;
}

// Enciende el icono de aviso: necesidad real o rabieta (que se corrige educando).
inline bool petAtencion(const Pet &p) { return petNecesita(p) || p.capricho > 0; }

inline Animo petAnimo(const Pet &p) {
  if (p.capricho > 0) return ENFADADO;
  return p.enfermo || p.hambre <= 1 || p.felicidad <= 1 ? TRISTE : CONTENTO;
}

// Cambio de etapa. El aspecto depende de cómo se la cuidó en la etapa que termina.
inline void petCrecer(Pet &p) {
  if (p.etapa >= ADULTO || p.minutos < FIN_ETAPA[p.etapa]) return;
  bool buenCuidado = p.errores <= MAX_ERRORES;
  p.etapa++;
  p.forma = 0;
  if (p.etapa == ADOLESCENTE) p.forma = buenCuidado ? 0 : 1;
  if (p.etapa == ADULTO) p.forma = (buenCuidado ? 0 : 2) + (p.disciplina >= 50 ? 0 : 1);
  p.errores = 0;
}

// Necesidades de un minuto despierta o dormida. azar: 0..99.
inline void petVivir(Pet &p, int azar) {
  p.reloj++;
  if (p.dormido) {
    if (p.luz && p.reloj % 5 == 0) baja(p.felicidad); // con la luz encendida descansa mal
    if (p.reloj >= MIN_DORMIDO) { p.dormido = false; p.luz = true; p.reloj = 0; }
    return;
  }
  if (p.reloj >= MIN_DESPIERTO) { p.dormido = true; p.reloj = 0; p.capricho = 0; return; }

  int prisa = p.etapa == BEBE ? 2 : 1; // el bebé necesita atención más a menudo
  if (p.minutos % (MIN_HAMBRE / prisa) == 0) baja(p.hambre);
  if (p.minutos % (MIN_FELICIDAD / prisa) == 0 || (p.enfermo && p.minutos % 5 == 0)) baja(p.felicidad);
  if (p.minutos % MIN_CACA == 0 && p.cacas < 3) p.cacas++;

  if (p.cacas >= 2 || p.hambre == 0) {
    if (++p.descuido >= MIN_DESCUIDO) p.enfermo = true;
  } else {
    p.descuido = 0;
  }

  if (p.capricho > 0) {
    if (--p.capricho == 0) p.disciplina = p.disciplina < 10 ? 0 : p.disciplina - 10; // rabieta consentida
  } else if (!petNecesita(p) && azar < (100 - p.disciplina) / 10) {
    p.capricho = MIN_CAPRICHO; // cuanto mejor educada, menos rabietas
  }
}

// Un minuto de vida. azar: número aleatorio 0..99.
inline void petTick(Pet &p, int azar) {
  if (p.etapa == MUERTO) return;
  p.minutos++;
  petCrecer(p);
  if (p.etapa == HUEVO) return;
  petVivir(p, azar);

  if (!petNecesita(p)) p.sinAtender = 0;
  else if (++p.sinAtender >= MIN_ERROR) { p.errores++; p.sinAtender = 0; }

  p.malita = p.enfermo ? p.malita + 1 : 0;
  // No hay edad máxima fija: depende de la forma adulta y de cómo se la cuide.
  bool vieja = p.etapa == ADULTO &&
               p.minutos + p.errores * (MIN_POR_ANIO / 4) >= (uint32_t)VIDA_ANIOS[p.forma] * MIN_POR_ANIO;
  if (p.malita >= MIN_MUERTE || vieja) p.etapa = MUERTO;
}

// Las acciones devuelven el mensaje a mostrar (sin tildes: la fuente no las tiene).
inline const char *petComer(Pet &p, bool snack) {
  if (petOcupado(p)) return petOcupado(p);
  if (snack) {
    sube(p.felicidad);
    p.peso = p.peso > 97 ? 99 : p.peso + 2;
    return "Rico rico";
  }
  if (p.hambre == MAX_CORAZONES) return "No tiene hambre";
  p.hambre++;
  if (p.peso < 99) p.peso++;
  return "Rico rico";
}

inline void petLuz(Pet &p) { p.luz = !p.luz; }

inline const char *petJuego(Pet &p, bool gana) {
  if (gana) sube(p.felicidad);
  if (p.peso > 1) p.peso--;
  return gana ? "Has ganado" : "Casi";
}

inline const char *petCurar(Pet &p) {
  if (petOcupado(p)) return petOcupado(p);
  if (!p.enfermo) return "No hace falta";
  p.enfermo = false;
  p.descuido = 0;
  return "Sano otra vez";
}

inline const char *petLimpiar(Pet &p) {
  if (p.cacas == 0) return "No hace falta";
  p.cacas = 0;
  return "Todo limpio";
}

inline const char *petEducar(Pet &p) {
  if (petOcupado(p)) return petOcupado(p);
  if (p.capricho > 0) {
    p.capricho = 0;
    p.disciplina = p.disciplina > 75 ? 100 : p.disciplina + 25;
    return "Bien hecho";
  }
  baja(p.felicidad); // una regañina sin motivo la entristece
  return "No era justo";
}
