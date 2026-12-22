// Dos placas simuladas con un enlace que pierde paquetes:
//   c++ -std=c++11 -Isrc test/test_duo.cpp -o /tmp/d && /tmp/d
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "duo.h"

static Pet gata() { Pet p; p.etapa = ADULTO; p.forma = 1; return p; }

struct Mesa {
  Duo a, b;
  uint32_t t;
  int perdida; // % de paquetes que se pierden
  Mesa(JuegoDuo ja, JuegoDuo jb, int perdida, uint32_t t0 = 5000) : t(t0), perdida(perdida) {
    a.abrir(ja, 100 + rand() % 1000, gata(), 0, "Luna", t);
    b.abrir(jb, 2000 + rand() % 1000, gata(), 1, "Copo", t);
    if (rand() % 2) { uint32_t s = a.yo.sesion; a.yo.sesion = b.yo.sesion; b.yo.sesion = s; }
  }
  void paso() {
    t += 45;
    PaqueteDuo pa = a.yo, pb = b.yo;
    if (a.fase != CERRADO && rand() % 100 >= perdida) b.recibir(pa, t);
    if (b.fase != CERRADO && rand() % 100 >= perdida) a.recibir(pb, t);
    a.tick(t);
    b.tick(t);
  }
  void hasta(FaseDuo f) { for (int i = 0; i < 3000 && (a.fase < f || b.fase < f); i++) paso(); }
};

int main() {
  srand(1);
  for (int perdida : {0, 30, 60}) for (int n = 0; n < 200; n++) {
    { // contra: las dos llegan siempre a un resultado coherente
      Mesa m(CONTRA, CONTRA, perdida, n % 2 ? 5000 : 0xFFFFF000u); // también cuando millis() da la vuelta
      m.hasta(JUGANDO);
      assert(m.a.fase == JUGANDO && m.b.fase == JUGANDO && !strcmp(m.a.amigo.nombre, "Copo") && m.a.amigo.familia == 1);
      for (int i = 0; i < 400 && (m.a.fase == JUGANDO || m.b.fase == JUGANDO); i++) {
        if (rand() % 3) m.a.pulsar(m.a.yo.pasos % 2, m.t);
        if (rand() % 3) m.b.pulsar(m.b.yo.pasos % 2, m.t);
        m.paso();
      }
      assert(m.a.fase == FINAL && m.b.fase == FINAL && m.a.resultado + m.b.resultado == 2);
      m.hasta(CERRADO);
      assert(m.a.fase == CERRADO && !*m.a.motivo && !*m.b.motivo);
    }
    { // juntas: mismo marcador en las dos; ganan si aciertan y pierden si no pulsan
      bool aciertan = n % 2;
      Mesa m(JUNTOS, JUNTOS, perdida);
      m.hasta(JUGANDO);
      while (m.a.fase == JUGANDO || m.b.fase == JUGANDO) {
        for (Duo *d : {&m.a, &m.b})
          if (aciertan && d->fase == JUGANDO && d->miTurno() && abs(d->pelotaX(m.t) - 160) <= 30) d->pulsar(0, m.t);
        m.paso();
      }
      assert(m.a.fase == FINAL && m.b.fase == FINAL);
      assert(m.a.yo.aciertos == m.b.yo.aciertos && m.a.yo.aciertos == (aciertan ? TURNOS : 0));
      assert(m.a.resultado == (aciertan ? GANA : PIERDE) && m.b.resultado == m.a.resultado);
    }
  }
  { // repetir el mismo botón no hace correr
    Mesa m(CONTRA, CONTRA, 0);
    m.hasta(JUGANDO);
    m.a.pulsar(0, m.t); m.a.pulsar(0, m.t);
    assert(m.a.yo.pasos == 1);
    m.b.cerrar(""); // la otra se va a media partida
    m.hasta(CERRADO);
    assert(!strcmp(m.a.motivo, "Se ha ido"));
  }
  { // juegos distintos no se emparejan y la búsqueda acaba sola
    Mesa m(JUNTOS, CONTRA, 0);
    m.hasta(CUENTA);
    assert(m.a.fase == CERRADO && !strcmp(m.a.motivo, "No hay nadie"));
  }
  { // paquetes ajenos, corruptos o de una partida anterior
    Duo d;
    d.abrir(JUNTOS, 7, gata(), 0, "", 0);
    PaqueteDuo p;
    p.juego = JUNTOS; p.sesion = 9; p.etapa = ADULTO;
    PaqueteDuo q = p; q.magia = 1; d.recibir(q, 1); assert(!d.yo.pareja);
    q = p; q.etapa = 200; d.recibir(q, 1); assert(!d.yo.pareja);
    q = p; q.familia = N_FAMILIAS; d.recibir(q, 1); assert(!d.yo.pareja);
    q = p; q.forma = 9; d.recibir(q, 1); assert(!d.yo.pareja);
    q = p; q.pareja = 55; d.recibir(q, 1); assert(!d.yo.pareja && d.fase == BUSCANDO);
    q = p; memset(q.nombre, 'x', sizeof q.nombre); d.recibir(q, 1);
    assert(d.yo.pareja == 9 && strlen(d.amigo.nombre) == MAX_NOMBRE);
  }
  puts("ok");
}
