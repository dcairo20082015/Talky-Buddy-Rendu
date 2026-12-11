// config.h – constantes communes à tout le projet (aucune logique ici)
#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------- version
#define TB_VERSION        "2.0"

// ---------------------------------------------------------------- réseau
#define PORT_UDP            5005    // messages et annonces de présence entre Tab5
#define ANNONCE_PERIODE_MS  3000    // chaque Tab5 signale sa présence toutes les 3 s
#define ANNONCE_EXPIRE_MS   10000   // une Tab5 silencieuse depuis 10 s disparaît de la liste
#define NB_PAIRS_MAX        8       // nombre maximal de Tab5 mémorisées
#define WIFI_TIMEOUT_MS     15000   // durée maximale d'une tentative de connexion

// ---------------------------------------------------------------- IA (OpenAI)
#define MODELE_TRANSCRIPTION "gpt-transcribe"
#define MODELE_TRADUCTION    "gpt-6-luna"
#define TIMEOUT_HTTP_MS      20000

// ---------------------------------------------------------------- audio
#define FREQ_ECH          16000     // Hz
#define DUREE_MAX_S       15        // durée maximale d'un message vocal
#define DUREE_MIN_MS      500       // appui plus court : ignoré

// ---------------------------------------------------------------- broches SDIO (Wi-Fi ESP32-C6)
#define SDIO_CLK  GPIO_NUM_12
#define SDIO_CMD  GPIO_NUM_13
#define SDIO_D0   GPIO_NUM_11
#define SDIO_D1   GPIO_NUM_10
#define SDIO_D2   GPIO_NUM_9
#define SDIO_D3   GPIO_NUM_8
#define SDIO_RST  GPIO_NUM_15

// ---------------------------------------------------------------- couleurs (charte graphique, RGB565)
#define C_VERT    0x1D2B   // #18A558
#define C_NUIT    0x11CA   // #123952
#define C_GRIS    0x632C   // #666666
#define C_PERLE   0xEF7D   // #EAECEB
#define C_BLANC   0xFFFF
#define C_NOIR    0x0882   // #111111
#define C_ROUGE   0xD145   // erreurs

// ---------------------------------------------------------------- langues proposées à l'utilisateur
// code ISO (échangé entre Tab5) | nom affiché à l'écran | nom utilisé pour demander la traduction
struct Langue {
  const char* code;
  const char* nomAffiche;
  const char* nomPourIA;
};

static const Langue LANGUES[] = {
  {"fr", "Français",  "français"},
  {"en", "English",   "anglais"},
  {"es", "Español",   "espagnol"},
  {"de", "Deutsch",   "allemand"},
  {"it", "Italiano",  "italien"},
  {"pt", "Português", "portugais"},
  {"zh", "中文",       "chinois simplifié"},
};
static const int NB_LANGUES = sizeof(LANGUES) / sizeof(LANGUES[0]);

// Renvoie la langue correspondant à un code ("fr"...), ou le français par défaut.
inline const Langue& langueParCode(const String& code) {
  for (int i = 0; i < NB_LANGUES; i++)
    if (code == LANGUES[i].code) return LANGUES[i];
  return LANGUES[0];
}
