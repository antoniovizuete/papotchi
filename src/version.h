// Versión del firmware y de dónde se descargan las nuevas (GitHub Releases, repositorio público).
#pragma once
#include <stdlib.h>
#include <string.h>

const int VERSION = 1;    // subir en cada publicación; la etiqueta de la release es "v" + este número
const char REPO[] = "antoniovizuete/papotchi"; // "usuario/repositorio"

// github.com/…/releases/latest redirige a …/releases/tag/vN. Devuelve N, o 0 si no es una versión.
inline int versionDeUrl(const char *url) {
  static const char MARCA[] = "/releases/tag/v";
  const char *p = strstr(url, MARCA);
  if (!p) return 0;
  p += sizeof MARCA - 1;
  size_t cifras = strspn(p, "0123456789");
  return cifras >= 1 && cifras <= 6 && !p[cifras] ? atoi(p) : 0;
}
