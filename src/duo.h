// Juegos entre dos placas, sin hardware: main.cpp solo lleva y trae los paquetes (ESP-NOW).
// Cada placa repite sin parar su estado completo, así que perder paquetes no importa.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include "ajustes.h"
#include "pet.h"

enum JuegoDuo { JUNTOS, CONTRA };
enum FaseDuo { BUSCANDO, CUENTA, JUGANDO, FINAL, CERRADO };
enum ResultadoDuo { PIERDE, EMPATE, GANA };

const uint32_t MAGIA_DUO = 0x50415032; // "PAP2": cambiar el número si cambia el paquete
const uint32_t CUENTA_MS = 3000, SILENCIO_MS = 3000, BUSCAR_MS = 60000, FINAL_MS = 4000;
const int TURNOS = 10, META_PASES = 7; // juntos: pases en total y los que hay que acertar
const int META_PASOS = 40;             // contra: largo de la carrera
const uint16_t NO_LLEGO = 65535;

struct PaqueteDuo {
  uint32_t magia = MAGIA_DUO;
  uint32_t sesion = 0; // número al azar de esta partida; también decide quién saca
  uint32_t pareja = 0; // sesión de la otra placa; 0 = aún busco
  uint8_t juego = 0, familia = 0, etapa = 0, forma = 0;
  uint8_t turno = 0, aciertos = 0; // juntos
  uint8_t pasos = 0;               // contra
  uint16_t fin = 0;                // contra: ms en llegar; 0 = corriendo
  char nombre[MAX_NOMBRE + 1] = "";
};

struct Duo {
  PaqueteDuo yo, amigo; // lo que envío y lo último que me llegó
  FaseDuo fase = CERRADO;
  ResultadoDuo resultado = PIERDE;
  const char *motivo = ""; // por qué se cerró sin terminar
  uint32_t desde = 0;      // inicio de la fase actual (en CUENTA, cuándo empieza el juego)
  uint32_t oido = 0, turnoDesde = 0;
  int ultimoBoton = -1;

  void abrir(JuegoDuo juego, uint32_t sesion, const Pet &p, int familia, const char *nombre, uint32_t ahora) {
    *this = Duo();
    yo.juego = juego;
    yo.sesion = sesion;
    yo.familia = familia;
    yo.etapa = p.etapa;
    yo.forma = p.forma;
    limpiarNombre(nombre, yo.nombre);
    fase = BUSCANDO;
    desde = ahora;
  }

  bool miTurno() const { return (yo.turno % 2 == 0) == (yo.sesion < amigo.sesion); }

  int pelotaX(uint32_t ahora) const { // cruza la pantalla de izquierda a derecha, cada vez más rápida
    return 20 + 280 * (ahora - turnoDesde) / (1400 - yo.turno * 50);
  }

  void recibir(PaqueteDuo p, uint32_t ahora) {
    // Llega por el aire de cualquiera: no se usa nada sin comprobar.
    if (p.magia != MAGIA_DUO || p.juego != yo.juego || p.sesion == 0 || p.sesion == yo.sesion) return;
    if (p.etapa < BEBE || p.etapa > ADULTO || p.forma > (p.etapa == ADULTO ? 3 : p.etapa == ADOLESCENTE ? 1 : 0)) return;
    if (p.familia >= N_FAMILIAS || p.turno > TURNOS || p.aciertos > p.turno || p.pasos > META_PASOS) return;
    p.nombre[MAX_NOMBRE] = 0;
    char limpio[MAX_NOMBRE + 1];
    limpiarNombre(p.nombre, limpio);
    for (size_t i = 0; i <= MAX_NOMBRE; i++) { p.nombre[i] = limpio[i]; if (!limpio[i]) break; }

    if (fase == CERRADO || (yo.pareja && p.sesion != yo.pareja)) return;
    if (fase == BUSCANDO) {
      if (p.pareja && p.pareja != yo.sesion) { yo.pareja = 0; return; } // ya juega con otra placa
      yo.pareja = p.sesion;
      if (p.pareja == yo.sesion) { fase = CUENTA; desde = ahora + CUENTA_MS; } // nos hemos elegido las dos
    }
    amigo = p;
    oido = ahora;
    if (fase != CUENTA && fase != JUGANDO) return;
    if (p.turno > yo.turno) { yo.turno = p.turno; yo.aciertos = p.aciertos; turnoDesde = ahora; }
    if (p.fin && !yo.fin) yo.fin = NO_LLEGO; // la otra ha llegado antes: me paro
  }

  void pulsar(int boton, uint32_t ahora) {
    if (fase != JUGANDO) return;
    if (yo.juego == JUNTOS) {
      if (miTurno() && yo.turno < TURNOS) pasar(abs(pelotaX(ahora) - 160) <= 40, ahora);
    } else if (!yo.fin && boton != ultimoBoton) { // para correr hay que alternar A y B
      ultimoBoton = boton;
      if (++yo.pasos >= META_PASOS) {
        uint32_t ms = ahora - desde;
        yo.fin = ms < 1 ? 1 : ms >= NO_LLEGO ? NO_LLEGO - 1 : ms;
      }
    }
  }

  void tick(uint32_t ahora) {
    bool callada = yo.pareja && ahora - oido > SILENCIO_MS;
    switch (fase) {
      case BUSCANDO:
        if (callada) yo.pareja = 0;
        if (ahora - desde > BUSCAR_MS) cerrar("No hay nadie");
        break;
      case CUENTA:
        if (callada) cerrar("Se ha ido");
        else if ((int32_t)(ahora - desde) >= 0) { fase = JUGANDO; desde = turnoDesde = ahora; }
        break;
      case JUGANDO:
        if (yo.juego == JUNTOS) {
          if (yo.turno < TURNOS && miTurno() && pelotaX(ahora) > 300) pasar(false, ahora); // se le escapó
          if (yo.turno >= TURNOS) terminar(yo.aciertos >= META_PASES ? GANA : PIERDE, ahora);
        } else if (yo.fin && amigo.fin) {
          terminar(yo.fin < amigo.fin ? GANA : yo.fin == amigo.fin ? EMPATE : PIERDE, ahora);
        }
        if (fase == JUGANDO && callada) cerrar("Se ha ido");
        break;
      case FINAL: // sigue emitiendo un rato para que la otra también se entere
        if (ahora - desde > FINAL_MS) cerrar("");
        break;
      case CERRADO: break;
    }
  }

  // Solo la dueña de la pelota avanza el turno; la otra lo copia.
  void pasar(bool acierto, uint32_t ahora) {
    yo.turno++;
    if (acierto) yo.aciertos++;
    turnoDesde = ahora;
  }
  void terminar(ResultadoDuo r, uint32_t ahora) { resultado = r; fase = FINAL; desde = ahora; }
  void cerrar(const char *por) { motivo = por; fase = CERRADO; }
};
