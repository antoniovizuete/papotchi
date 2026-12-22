#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "ajustes.h"
#include "arte.h"
#include "duo.h"
#include "pet.h"
#include "version.h"

const int BTN_A = 0, BTN_B = 14;  // A: mover. B: click = confirmar, mantener = volver. A+B 10 s: reiniciar
const int PIN_LCD_POWER = 15;     // debe estar en HIGH para que la pantalla funcione con batería
const int PIN_ZUMBADOR = 13;      // la placa no trae altavoz: zumbador pasivo entre este pin y GND
const int CANAL_LUZ = 7;          // canal PWM del brillo, lejos del que usa tone()
const uint32_t LARGO_MS = 600;     // cuánto hay que mantener B para volver
const uint32_t INACTIVO_MS = 10000; // sin tocar nada, vuelve sola a la pantalla principal
const uint32_t REINICIO_MS = 10000; // cuánto hay que mantener A y B a la vez para empezar de cero
const int RONDAS = 5;

// 4 iconos arriba y 4 abajo. El aviso va aparte, en la esquina de la pantalla principal.
enum Icono { I_COMER, I_LUZ, I_JUGAR, I_CURAR, I_LIMPIAR, I_ESTADO, I_EDUCAR, I_AJUSTES, N_ICONOS };
enum Modo { PRINCIPAL, COMIDA, JUEGO, ESTADO, AJUSTES, MENU_JUEGO, DUO, ACTUALIZAR };

TFT_eSPI tft;
TFT_eSprite spr(&tft); // se dibuja aquí y se vuelca de golpe: sin parpadeos
Preferences prefs;
WebServer web(80);
Pet pet;

// Ajustes que se cambian desde la web; se guardan aparte de la partida.
char nombre[MAX_NOMBRE + 1] = "";
uint32_t tickMs = 60000; // lo que dura un minuto de vida de la mascota
int brillo = 255;
int familia = 0; // qué dibujos usa la mascota
String redNombre, redClave;

Modo modo = PRINCIPAL;
int cursor = -1;                   // icono marcado; -1 = ninguno
bool snack = false;                // opción marcada en COMIDA
int opcionJuego = 0;               // MENU_JUEGO: 0 solo, 1 juntos, 2 contra
int pagina = 0;                    // vista de ESTADO
int ronda = 0, aciertos = 0;       // minijuego
uint32_t rondaInicio = 0;
const char *mensaje = "";
uint32_t mensajeHasta = 0;
int versionNueva = 0;              // ACTUALIZAR: la que se puede instalar; 0 = ninguna
const char *avisoVersion = "";     // ACTUALIZAR: resultado de la búsqueda
uint32_t juntosMs = 0;             // cuánto llevan A y B pulsados a la vez

void guardar() { prefs.putBytes("pet2", &pet, sizeof pet); }

void decir(const char *texto) {
  mensaje = texto;
  mensajeHasta = millis() + 1500;
}

// ---------- minijuego: pulsar A o B cuando la pelota pasa sobre la mascota ----------

int pelotaX() {
  uint32_t medio = 1000 - ronda * 100; // cada ronda va más rápida
  uint32_t t = (millis() - rondaInicio) % (2 * medio);
  return 20 + 280 * (t < medio ? t : 2 * medio - t) / medio;
}

void atrapar() {
  if (abs(pelotaX() - 160) <= 40) aciertos++;
  rondaInicio = millis();
  if (++ronda == RONDAS) {
    decir(petJuego(pet, aciertos >= 3));
    modo = PRINCIPAL;
    guardar();
  }
}

// ---------- juegos entre dos placas (las reglas están en duo.h) por ESP-NOW ----------

const int CANAL_DUO = 1; // las dos placas deben usar el mismo
const uint8_t A_TODAS[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
Duo duo;
QueueHandle_t buzon; // los paquetes llegan en la tarea del WiFi y se leen en loop()

void alRecibir(const esp_now_recv_info_t *, const uint8_t *datos, int largo) {
  if (largo == sizeof(PaqueteDuo)) xQueueSend(buzon, datos, 0);
}

void apagarDuo() {
  esp_now_deinit();
  WiFi.mode(WIFI_OFF);
}

bool encenderDuo() {
  if (!buzon) buzon = xQueueCreate(8, sizeof(PaqueteDuo));
  if (!buzon) return false;
  xQueueReset(buzon);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false); // con ahorro de energía se perderían paquetes
  esp_now_peer_info_t todas = {};
  memcpy(todas.peer_addr, A_TODAS, 6);
  todas.ifidx = WIFI_IF_STA;
  if (esp_wifi_set_channel(CANAL_DUO, WIFI_SECOND_CHAN_NONE) == ESP_OK && esp_now_init() == ESP_OK &&
      esp_now_register_recv_cb(alRecibir) == ESP_OK && esp_now_add_peer(&todas) == ESP_OK) return true;
  apagarDuo();
  return false;
}

void atenderDuo() { // la radio solo está encendida mientras se juega
  static bool encendida = false, premiado = false;
  if (modo == DUO && !encendida) {
    encendida = encenderDuo();
    if (!encendida) { modo = PRINCIPAL; decir("Fallo del WiFi"); return; }
    duo.abrir(opcionJuego == 1 ? JUNTOS : CONTRA, esp_random() | 1, pet, familia, nombre, millis());
    premiado = false;
  } else if (modo != DUO && encendida) {
    apagarDuo();
    encendida = false;
  }
  if (!encendida) return;

  PaqueteDuo p;
  while (xQueueReceive(buzon, &p, 0)) duo.recibir(p, millis());
  duo.tick(millis());
  if (duo.fase == FINAL && !premiado) {
    petJuego(pet, duo.resultado != PIERDE);
    guardar();
    premiado = true;
  }
  if (duo.fase == CERRADO) {
    modo = PRINCIPAL;
    if (*duo.motivo) decir(duo.motivo);
  } else {
    esp_now_send(A_TODAS, (const uint8_t *)&duo.yo, sizeof duo.yo);
  }
}

// ---------- botones ----------

void reiniciar() {
  pet = Pet();
  modo = PRINCIPAL;
  cursor = -1;
  guardar();
  decir("Nuevo huevo");
}

void elegir() {
  if (pet.etapa == MUERTO) { reiniciar(); return; } // cualquier confirmación empieza una vida nueva
  switch (cursor) {
    case I_COMER: snack = false; modo = COMIDA; break;
    case I_LUZ: petLuz(pet); break;
    case I_JUGAR:
      if (petOcupado(pet)) decir(petOcupado(pet));
      else if (pet.enfermo) decir("Primero la medicina");
      else { modo = MENU_JUEGO; opcionJuego = 0; }
      break;
    case I_CURAR: decir(petCurar(pet)); break;
    case I_LIMPIAR: decir(petLimpiar(pet)); break;
    case I_ESTADO: pagina = 0; modo = ESTADO; break;
    case I_EDUCAR: decir(petEducar(pet)); break;
    case I_AJUSTES: modo = AJUSTES; break;
  }
  guardar();
}

void mover() { // A
  switch (modo) {
    case PRINCIPAL: cursor = (cursor + 1) % N_ICONOS; break;
    case COMIDA: snack = !snack; break;
    case ESTADO: pagina = !pagina; break;
    case JUEGO: atrapar(); break;
    case AJUSTES: modo = ACTUALIZAR; break;
    case ACTUALIZAR: break;
    case MENU_JUEGO: opcionJuego = (opcionJuego + 1) % 3; break;
    case DUO: duo.pulsar(0, millis()); break;
  }
}

void instalarVersion();

void confirmar() { // B, click corto
  switch (modo) {
    case PRINCIPAL: elegir(); break;
    case COMIDA: decir(petComer(pet, snack)); modo = PRINCIPAL; guardar(); break;
    case ESTADO:
    case AJUSTES: modo = PRINCIPAL; break; // aquí no hay nada que confirmar: B sale
    case ACTUALIZAR:
      if (versionNueva) instalarVersion();
      else modo = PRINCIPAL;
      break;
    case MENU_JUEGO:
      if (opcionJuego > 0) { modo = DUO; break; }
      modo = JUEGO;
      ronda = aciertos = 0;
      rondaInicio = millis();
      break;
    case JUEGO:
    case DUO: break; // en los juegos B actúa al pulsar, no al soltar
  }
}

void volver() { // B mantenido, o un rato sin tocar nada
  if (modo == PRINCIPAL) cursor = -1;
  else modo = PRINCIPAL;
}

// ---------- ajustes por web: la placa crea su propia red WiFi mientras se ve esa pantalla ----------

struct Ritmo { uint32_t ms; const char *texto; };
const Ritmo RITMOS[] = {{120000, "Tranquilo (la mitad de rápido)"}, {60000, "Normal"},
                        {30000, "Rápido (el doble)"}, {1000, "De prueba (1 minuto por segundo)"}};

String escaparHtml(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace("'", "&#39;");
  s.replace("\"", "&quot;");
  return s;
}

const char *NOMBRES_FAMILIA[N_FAMILIAS] = {"De gato a unicornio", "De perro a dinosaurio", "De gotita a monstruo"};

void paginaAjustes() {
  String h = F("<!doctype html><html lang=es><meta charset=utf-8>"
               "<meta name=viewport content='width=device-width,initial-scale=1'><title>Papotchi</title>"
               "<style>body{font:18px sans-serif;max-width:24em;margin:auto;padding:1em}"
               "input,select,button{font:inherit;width:100%;box-sizing:border-box;padding:.5em;margin:.3em 0 1.2em}"
               "</style><h1>Papotchi</h1>");
  if (web.hasArg("ok")) h += F("<p role=status><b>Guardado</b></p>");
  h += F("<form method=post action=/guardar><label for=n>Nombre (hasta 12 letras)</label>"
         "<input id=n name=nombre maxlength=12 value='");
  h += nombre; // limpiarNombre ya garantiza que no lleva HTML
  h += F("'><label for=f>Familia</label><select id=f name=familia>");
  for (int i = 0; i < N_FAMILIAS; i++)
    h += "<option value=" + String(i) + (i == familia ? " selected>" : ">") + NOMBRES_FAMILIA[i] + "</option>";
  h += F("</select><label for=r>Ritmo de vida</label><select id=r name=ritmo>");
  for (const Ritmo &r : RITMOS)
    h += "<option value=" + String(r.ms) + (r.ms == tickMs ? " selected>" : ">") + r.texto + "</option>";
  h += "</select><label for=b>Brillo de la pantalla</label>"
       "<input id=b name=brillo type=range min=20 max=255 value=" + String(brillo) + ">"
       "<h2>WiFi de casa</h2><p>Solo se usa para buscar actualizaciones.</p>"
       "<label for=s>Nombre de la red (2,4 GHz)</label><input id=s name=casa maxlength=32 value='" +
       escaparHtml(prefs.getString("casaRed", "")) + "'>"
       "<label for=c>Clave (en blanco: no cambiarla)</label>"
       "<input id=c name=casaclave type=password maxlength=63 autocomplete=off>"
       "<button>Guardar</button></form><h2>Actualizar</h2><p>Versión instalada: " + String(VERSION) + " (" __DATE__ " " __TIME__ ")</p>"
       "<form method=post action=/firmware enctype=multipart/form-data>"
       "<label for=u>Fichero firmware.bin</label><input id=u name=firmware type=file accept=.bin required>"
       "<button>Actualizar</button></form></html>";
  web.send(200, "text/html; charset=utf-8", h);
}

void guardarAjustes() {
  if (web.hasArg("nombre")) {
    limpiarNombre(web.arg("nombre").c_str(), nombre);
    prefs.putString("nombre", nombre);
  }
  for (const Ritmo &r : RITMOS) // solo se aceptan los de la lista
    if (web.arg("ritmo") == String(r.ms)) prefs.putUInt("ritmo", tickMs = r.ms);
  for (int i = 0; i < N_FAMILIAS; i++)
    if (web.arg("familia") == String(i)) prefs.putInt("familia", familia = i);
  if (web.hasArg("brillo")) {
    brillo = constrain(web.arg("brillo").toInt(), 20, 255); // nunca del todo a oscuras
    prefs.putInt("brillo", brillo);
    ledcWrite(TFT_BL, brillo);
  }
  String casa = web.arg("casa"), clave = web.arg("casaclave");
  if (web.hasArg("casa") && casa.length() <= 32 && clave.length() <= 63) {
    // con la misma red, la clave en blanco significa dejar la que había
    if (clave.length() || casa != prefs.getString("casaRed", "")) prefs.putString("casaClave", clave);
    prefs.putString("casaRed", casa);
  }
  web.sendHeader("Location", "/?ok=1");
  web.send(303);
}

// Actualización por WiFi. Se escribe en la mitad libre de la flash y solo se cambia a ella si llega
// entera y es válida: un corte a medias deja la versión actual intacta.
bool firmwareListo = false;

void pantallaEspera(const char *titulo, const char *detalle) { // para tareas que paran loop()
  spr.fillSprite(TFT_BLACK);
  spr.setTextColor(TFT_WHITE);
  spr.drawCentreString(titulo, 160, 55, 4);
  spr.drawCentreString(detalle, 160, 95, 2);
  spr.pushSprite(0, 0);
}

void recibirFirmware() {
  HTTPUpload &f = web.upload();
  if (f.status == UPLOAD_FILE_START) {
    firmwareListo = false;
    guardar();
    pantallaEspera("Actualizando...", "No la apagues");
    Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (f.status == UPLOAD_FILE_WRITE) {
    if (!Update.hasError()) Update.write(f.buf, f.currentSize);
  } else if (f.status == UPLOAD_FILE_END) {
    firmwareListo = Update.end(true);
  } else if (f.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
  }
}

void terminarFirmware() {
  if (!firmwareListo) {
    web.send(400, "text/plain; charset=utf-8", String("No se ha actualizado: ") + Update.errorString());
    return;
  }
  web.send(200, "text/plain; charset=utf-8", "Actualizado. Papotchi se está reiniciando.");
  delay(1000); // que dé tiempo a que llegue la respuesta
  ESP.restart();
}

void cargarAjustes() {
  limpiarNombre(prefs.getString("nombre", "").c_str(), nombre);
  tickMs = prefs.getUInt("ritmo", tickMs);
  brillo = prefs.getInt("brillo", brillo);
  familia = constrain(prefs.getInt("familia", 0), 0, N_FAMILIAS - 1);
  redNombre = "Papotchi-" + String((uint16_t)(ESP.getEfuseMac() >> 32), HEX); // distinta en cada placa
  web.on("/", HTTP_GET, paginaAjustes);
  web.on("/guardar", HTTP_POST, guardarAjustes);
  web.on("/firmware", HTTP_POST, terminarFirmware, recibirFirmware);
}

bool encenderWifi() {
  WiFi.mode(WIFI_AP);
  redClave = prefs.getString("clave", "");
  if (redClave.length() < 8) { // se inventa la primera vez y ya no cambia
    redClave = String(10000000 + esp_random() % 90000000);
    prefs.putString("clave", redClave);
  }
  if (!WiFi.softAP(redNombre.c_str(), redClave.c_str())) {
    WiFi.mode(WIFI_OFF);
    return false;
  }
  web.begin();
  return true;
}

void apagarWifi() {
  web.stop();
  WiFi.mode(WIFI_OFF);
}

void atenderWeb() { // la red solo existe con la pantalla de ajustes abierta
  static bool encendida = false;
  if (modo == AJUSTES && !encendida) {
    encendida = encenderWifi();
    if (!encendida) { modo = PRINCIPAL; decir("Fallo del WiFi"); }
  } else if (modo != AJUSTES && encendida) {
    apagarWifi();
    encendida = false;
  }
  if (encendida) web.handleClient();
}

// ---------- actualización desde GitHub por el WiFi de casa ----------

const char *buscarVersion() { // deja versionNueva y devuelve el texto a mostrar
  versionNueva = 0;
  String red = prefs.getString("casaRed", "");
  if (!REPO[0]) return "Falta el repositorio de GitHub";
  if (!red.length()) return "Pon antes el WiFi de casa en la web";
  pantallaEspera("Buscando...", "Conectando al WiFi de casa");
  WiFi.persistent(false); // la clave ya está en prefs
  WiFi.mode(WIFI_STA);
  WiFi.begin(red.c_str(), prefs.getString("casaClave", "").c_str());
  if (WiFi.waitForConnectResult(15000) != WL_CONNECTED) return "No conecta: revisa red y clave";

  NetworkClientSecure tls;
  tls.useBuiltinCACertBundle(); // comprueba que es GitHub de verdad
  HTTPClient http;
  http.setConnectTimeout(10000);
  if (!http.begin(tls, String("https://github.com/") + REPO + "/releases/latest")) return "No se pudo consultar GitHub";
  int codigo = http.GET(); // no se sigue la redirección: solo interesa a dónde apunta
  int ultima = versionDeUrl(http.getLocation().c_str());
  http.end();
  if (codigo == 404) return "No existe el repositorio";
  if (codigo != 301 && codigo != 302) return "No se pudo consultar GitHub";
  if (!ultima) return "No hay versiones publicadas";
  if (ultima <= VERSION) return "Ya tienes la ultima version";
  versionNueva = ultima;
  return "Hay una version nueva";
}

void instalarVersion() {
  guardar();
  pantallaEspera("Actualizando...", "No la apagues");
  NetworkClientSecure tls;
  tls.useBuiltinCACertBundle();
  HTTPClient http;
  http.setConnectTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); // la descarga está en otro servidor
  bool bien = http.begin(tls, String("https://github.com/") + REPO + "/releases/download/v" + versionNueva + "/firmware.bin")
              && http.GET() == HTTP_CODE_OK && http.getSize() > 0 && Update.begin(http.getSize());
  if (bien) {
    Update.writeStream(http.getStream());
    bien = Update.end(); // falla si no llegó entera o no es válida
  }
  http.end();
  if (bien) {
    pantallaEspera("Actualizado", "Reiniciando");
    delay(1000);
    ESP.restart();
  }
  versionNueva = 0;
  avisoVersion = "No se pudo: sigue la version anterior";
}

void atenderActualizar() {
  static bool abierta = false;
  if (modo == ACTUALIZAR && !abierta) {
    abierta = true;
    avisoVersion = buscarVersion();
  } else if (modo != ACTUALIZAR && abierta) {
    WiFi.mode(WIFI_OFF);
    abierta = false;
  }
}

// ---------- dibujo (los sprites están en arte.h) ----------

const uint16_t C_BARRA = rgb(40, 44, 80), C_ELEGIDO = rgb(90, 100, 170), C_APAGADO = rgb(80, 85, 120);
const uint16_t C_CIELO = rgb(200, 230, 255), C_SUELO = rgb(150, 215, 140);
const uint16_t C_NOCHE = rgb(15, 18, 40), C_SOMBRA = rgb(45, 50, 90);
const int SUELO_Y = 140; // donde pisa la mascota

void dibujarIconos() {
  static const char *const *const ARTE[N_ICONOS] = {S_MANZANA, S_BOMBILLA, S_PELOTA,    S_BOTIQUIN,
                                                    S_GOTA,    S_CORAZON,  S_BOCADILLO, S_WIFI};
  for (int i = 0; i < N_ICONOS; i++) {
    int x = i % 4 * 80, y = i < 4 ? 0 : 145;
    if (i == cursor) {
      spr.fillRoundRect(x + 2, y, 76, 25, 5, C_ELEGIDO);
      spr.drawRoundRect(x + 2, y, 76, 25, 5, TFT_WHITE);
    }
    pintar(spr, ARTE[i], 12, x + 28, y + 1, 2);
  }
}

void dibujarAviso() { // apagada en gris; cuando avisa, a color sobre un fondo rojo que parpadea
  bool aviso = petAtencion(pet);
  if (aviso && millis() / 400 % 2) spr.fillRoundRect(288, 27, 30, 28, 5, rgb(200, 40, 40));
  pintar(spr, S_CAMPANA, 12, 291, 29, 2, 0, 0, aviso ? SIN_SILUETA : pet.luz ? rgb(150, 160, 185) : C_APAGADO);
}

void dibujarPrincipal() {
  int silueta = pet.luz ? SIN_SILUETA : C_SOMBRA; // a oscuras solo se ven las sombras
  if (pet.etapa == MUERTO) {
    spr.drawCentreString("Hasta siempre", 160, 60, 4);
    spr.drawCentreString("B: nuevo huevo", 160, 104, 2);
    return;
  }
  if (pet.etapa == HUEVO) { // se balancea hasta que nace
    pintar(spr, S_CASCARON, 16, 128 + millis() / 250 % 2 * 3, SUELO_Y - 64, 4, 0, 0, silueta);
    return;
  }
  int cx = 160, pie = SUELO_Y;
  if (!pet.dormido && !pet.enfermo) { // camina de lado a lado, a saltitos
    uint32_t t = millis() / 40 % 320;
    cx = 80 + (t < 160 ? t : 320 - t);
    pie -= millis() / 300 % 2 * 3;
  }
  pintarMascota(spr, pet, familia, cx, pie, millis() % 3000 < 150, silueta);

  int k = ESCALA[pet.etapa], arriba = pie - 16 * k;
  if (pet.enfermo && pet.luz) { // cruz roja
    spr.fillRect(cx + 8 * k, arriba, 4, 14, TFT_RED);
    spr.fillRect(cx + 8 * k - 5, arriba + 5, 14, 4, TFT_RED);
  }
  if (pet.dormido) spr.drawString("Zzz", cx + 8 * k, arriba, 4);
  for (int i = 0; i < pet.cacas; i++) pintar(spr, S_CACA, 8, 8 + i * 28, 118, 3, 0, 0, silueta);
}

void dibujarComida() {
  static const char *const *const ARTE[] = {S_MANZANA, S_PIRULETA};
  const char *opciones[] = {"Comida", "Snack"};
  for (int i = 0; i < 2; i++) {
    int x = 30 + i * 140;
    spr.fillRoundRect(x, 38, 120, 56, 8, i == snack ? TFT_WHITE : C_CIELO);
    spr.drawRoundRect(x, 38, 120, 56, 8, TFT_BLACK);
    pintar(spr, ARTE[i], 12, x + 10, 48, 3);
    spr.drawString(opciones[i], x + 56, 58, 2);
  }
  spr.drawCentreString("A: cambiar   B: dar   mantener B: volver", 160, 120, 2);
}

void dibujarJuego() {
  spr.drawRect(120, 28, 80, 28, TFT_DARKGREY); // zona de acierto
  pintarMascota(spr, pet, familia, 160, SUELO_Y, false);
  pintar(spr, S_PELOTA, 12, pelotaX() - 12, 30, 2);
  spr.drawString("Ronda " + String(ronda + 1) + " de " + String(RONDAS), 6, 96, 2);
  spr.drawString("Aciertos " + String(aciertos), 6, 112, 2);
  spr.drawRightString("A o B: atrapar", 314, 112, 2);
}

void dibujarMenuJuego() {
  static const char *const *const ARTE[] = {S_PELOTA, S_CORAZON, S_COPA};
  const char *opciones[] = {"Solo", "Juntos", "Carrera"};
  for (int i = 0; i < 3; i++) {
    int x = 8 + i * 104;
    spr.fillRoundRect(x, 34, 96, 72, 8, i == opcionJuego ? TFT_WHITE : C_CIELO);
    spr.drawRoundRect(x, 34, 96, 72, 8, TFT_BLACK);
    pintar(spr, ARTE[i], 12, x + 30, 42, 3);
    spr.drawCentreString(opciones[i], x + 48, 84, 2);
  }
  spr.drawCentreString("A: cambiar   B: jugar   mantener B: volver", 160, 120, 2);
}

void dibujarDuo() {
  uint32_t ahora = millis();
  String otra = duo.amigo.nombre[0] ? duo.amigo.nombre : "Amigo";
  bool juntos = duo.yo.juego == JUNTOS;
  if (duo.fase == BUSCANDO) {
    spr.drawCentreString("Buscando...", 160, 40, 4);
    spr.drawCentreString(juntos ? "Elige Juntos en el otro Papotchi" : "Elige Carrera en el otro Papotchi", 160, 76, 2);
    spr.drawCentreString("mantener B: volver", 160, 112, 2);
    return;
  }
  if (duo.fase == CUENTA) {
    int32_t faltan = duo.desde - ahora;
    spr.drawCentreString("Con " + otra, 160, 32, 4);
    spr.drawCentreString(String(faltan > 0 ? faltan / 1000 + 1 : 1), 160, 66, 4);
    spr.drawCentreString(juntos ? "Pulsa cuando la pelota pase por el centro" : "Corre: pulsa A y B por turnos", 160, 108, 2);
    return;
  }
  if (duo.fase == FINAL) {
    const char *texto = juntos ? (duo.resultado == GANA ? "Gran equipo" : "Casi, otra vez")
                      : duo.resultado == GANA ? "Has ganado" : duo.resultado == EMPATE ? "Empate" : "Gana la otra";
    spr.drawCentreString(texto, 160, 50, 4);
    if (juntos) spr.drawCentreString(String(duo.yo.aciertos) + " pases de " + String(TURNOS), 160, 86, 2);
    return;
  }
  if (duo.fase != JUGANDO) return;

  Pet amiga;
  amiga.etapa = duo.amigo.etapa;
  amiga.forma = duo.amigo.forma;
  amiga.hambre = amiga.felicidad = MAX_CORAZONES; // de la otra solo se conoce el aspecto
  if (juntos) {
    pintarMascota(spr, pet, familia, 90, SUELO_Y, false, SIN_SILUETA, 3);
    pintarMascota(spr, amiga, duo.amigo.familia, 230, SUELO_Y, false, SIN_SILUETA, 3);
    if (duo.miTurno()) {
      spr.drawRect(120, 28, 80, 28, TFT_DARKGREY); // zona de acierto
      pintar(spr, S_PELOTA, 12, min(duo.pelotaX(ahora), 320) - 12, 30, 2);
    } else {
      spr.drawCentreString("La tiene " + otra, 160, 34, 2);
    }
    spr.drawCentreString("Pase " + String(min(duo.yo.turno + 1, TURNOS)) + " de " + String(TURNOS) +
                         "   Bien: " + String(duo.yo.aciertos), 160, 62, 2);
  } else {
    spr.fillRect(292, 25, 4, 120, TFT_RED); // meta
    spr.drawCentreString("Tu", 160, 27, 2);
    spr.drawCentreString(otra, 160, 86, 2);
    pintarMascota(spr, pet, familia, 28 + 240 * duo.yo.pasos / META_PASOS, 82, false, SIN_SILUETA, 3);
    pintarMascota(spr, amiga, duo.amigo.familia, 28 + 240 * duo.amigo.pasos / META_PASOS, 142, false, SIN_SILUETA, 3);
  }
}

void corazones(int y, int llenos) {
  for (int i = 0; i < MAX_CORAZONES; i++)
    pintar(spr, S_CORAZON, 12, 176 + i * 32, y, 2, 0, 0, i < llenos ? SIN_SILUETA : rgb(150, 160, 185));
}

void dibujarEstado() {
  if (pagina == 0) {
    spr.drawString("Hambre", 16, 38, 4);
    corazones(38, pet.hambre);
    spr.drawString("Felicidad", 16, 82, 4);
    corazones(82, pet.felicidad);
  } else {
    spr.drawString("Edad", 16, 30, 4);
    spr.drawString(String(pet.minutos / MIN_POR_ANIO), 180, 30, 4);
    spr.drawString("Peso", 16, 62, 4);
    spr.drawString(String(pet.peso), 180, 62, 4);
    spr.drawString("Disciplina", 16, 94, 4);
    spr.drawRect(180, 98, 124, 16, TFT_BLACK);
    spr.fillRect(182, 100, pet.disciplina * 120 / 100, 12, TFT_BLACK);
  }
  spr.drawCentreString("A: siguiente    B: volver", 160, 124, 2);
}

void dibujarAjustes() {
  spr.drawCentreString("Conecta el movil a esta red WiFi:", 160, 28, 2);
  spr.drawCentreString(redNombre, 160, 45, 4);
  spr.drawCentreString("Clave: " + redClave, 160, 70, 4);
  spr.drawCentreString("http://" + WiFi.softAPIP().toString(), 160, 98, 4);
  spr.drawCentreString("A: buscar actualizacion   B: volver", 160, 127, 2);
}

void dibujarActualizar() {
  spr.drawCentreString("Version " + String(VERSION), 160, 34, 4);
  spr.drawCentreString(avisoVersion, 160, 74, 2);
  if (versionNueva) spr.drawCentreString("B: instalar la " + String(versionNueva) + "   mantener B: volver", 160, 116, 2);
  else spr.drawCentreString("B: volver", 160, 116, 2);
}

void dibujar() {
  bool escena = modo == PRINCIPAL || modo == JUEGO || modo == DUO; // con suelo; el resto son pantallas de texto
  bool oscuro = !pet.luz && modo == PRINCIPAL;
  spr.fillSprite(C_BARRA);
  spr.fillRect(0, 25, 320, 120, oscuro ? C_NOCHE : C_CIELO);
  if (escena && !oscuro) spr.fillRect(0, 130, 320, 15, C_SUELO);
  dibujarIconos();
  spr.setTextColor(oscuro ? TFT_WHITE : TFT_BLACK);
  switch (modo) {
    case PRINCIPAL:
      dibujarPrincipal();
      dibujarAviso();
      if (millis() < mensajeHasta) spr.drawCentreString(mensaje, 160, 30, 4);
      else spr.drawCentreString(nombre, 160, 26, 2);
      break;
    case COMIDA: dibujarComida(); break;
    case JUEGO: dibujarJuego(); break;
    case ESTADO: dibujarEstado(); break;
    case AJUSTES: dibujarAjustes(); break;
    case MENU_JUEGO: dibujarMenuJuego(); break;
    case DUO: dibujarDuo(); break;
    case ACTUALIZAR: dibujarActualizar(); break;
  }
  if (juntosMs >= 2000) { // cuenta atrás visible: da tiempo a soltar si fue sin querer
    spr.fillRoundRect(40, 55, 240, 60, 8, rgb(200, 40, 40));
    spr.setTextColor(TFT_WHITE);
    spr.drawCentreString("Reiniciar en " + String((REINICIO_MS - juntosMs + 999) / 1000), 160, 62, 4);
    spr.drawCentreString("Suelta para cancelar", 160, 92, 2);
  }
  spr.pushSprite(0, 0);
}

// ---------- arranque y bucle ----------

void setup() {
  pinMode(PIN_LCD_POWER, OUTPUT);
  digitalWrite(PIN_LCD_POWER, HIGH);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  tft.init();
  tft.setRotation(1); // apaisado, 320x170
  spr.createSprite(320, 170);
  prefs.begin("potchi"); // nombre antiguo a propósito: cambiarlo perdería la partida guardada
  cargarAjustes();
  ledcAttachChannel(TFT_BL, 5000, 8, CANAL_LUZ);
  ledcWrite(TFT_BL, brillo);
  // solo se carga si coincide el tamaño: una partida de otra versión se descarta
  if (prefs.getBytesLength("pet2") == sizeof pet) prefs.getBytes("pet2", &pet, sizeof pet);
}

void loop() {
  static bool aAntes = HIGH, bAntes = HIGH; // HIGH = sin pulsar
  static bool avisoAntes = false;
  static uint32_t ultimoTick = millis();

  static uint32_t bDesde = 0, ultimaActividad = millis();
  static bool bUsado = false, bLargo = false;
  static uint32_t juntosDesde = 0;
  uint32_t ahora = millis();

  bool a = digitalRead(BTN_A), b = digitalRead(BTN_B);
  if (aAntes && !a) mover();
  if (bAntes && !b) { // B recién pulsado
    bDesde = ahora;
    bLargo = false;
    bUsado = modo == JUEGO || modo == DUO; // los juegos necesitan respuesta inmediata, no al soltar
    if (modo == JUEGO) atrapar();
    if (modo == DUO) duo.pulsar(1, ahora);
  }
  if (!b && !bLargo && ahora - bDesde >= LARGO_MS) {
    bLargo = true;
    volver();
  }
  if (!bAntes && b && !bUsado && !bLargo) confirmar(); // click corto: actúa al soltar
  aAntes = a;
  bAntes = b;

  if (a || b) juntosDesde = ahora; // la cuenta solo avanza con los dos pulsados
  juntosMs = ahora - juntosDesde;
  if (juntosMs >= REINICIO_MS) {
    reiniciar();
    ultimoTick = juntosDesde = ahora;
    juntosMs = 0;
  }

  if (!a || !b) ultimaActividad = ahora;
  else if (modo != AJUSTES && modo != DUO && modo != ACTUALIZAR && ahora - ultimaActividad >= INACTIVO_MS) { modo = PRINCIPAL; cursor = -1; }

  atenderWeb();
  atenderDuo();
  atenderActualizar(); // después de atenderWeb: al venir de AJUSTES la red propia ya está apagada

  if (millis() - ultimoTick >= tickMs) {
    ultimoTick = millis(); // sin acumular: al acelerar el ritmo no debe vivir varios minutos de golpe
    int etapaAntes = pet.etapa;
    petTick(pet, random(100));
    if (pet.etapa != etapaAntes) {
      if (pet.etapa != MUERTO) decir(pet.etapa == BEBE ? "Ha nacido" : "Ha crecido");
      tone(PIN_ZUMBADOR, 1500, 400);
    }
    guardar();
  }

  bool aviso = petAtencion(pet);
  if (aviso && !avisoAntes) tone(PIN_ZUMBADOR, 2000, 200); // pitido al empezar a pedir atención
  avisoAntes = aviso;

  dibujar();
  delay(30); // también hace de antirrebote
}
