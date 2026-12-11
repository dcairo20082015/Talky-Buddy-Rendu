// audio.cpp – BACKEND : micro de la Tab5 via M5Unified
#include "audio.h"
#include "config.h"
#include <M5Unified.h>

static const size_t NB_ECH_MAX = (size_t)FREQ_ECH * DUREE_MAX_S;
static const size_t BLOC = 1600;              // 100 ms par appel à M5.Mic.record
static int16_t* tampon = nullptr;

bool audioDemarrer() {
  tampon = (int16_t*)heap_caps_malloc(NB_ECH_MAX * sizeof(int16_t), MALLOC_CAP_SPIRAM);
  M5.Speaker.end();                           // micro et haut-parleur ne fonctionnent pas en même temps
  M5.Mic.begin();
  return tampon != nullptr;
}

size_t audioEnregistrer(std::function<bool()> continuer, std::function<void(float)> progression) {
  if (!tampon) return 0;
  size_t n = 0;
  uint32_t t0 = millis(), dernier = 0;
  while (n + BLOC <= NB_ECH_MAX && continuer()) {
    if (M5.Mic.record(tampon + n, BLOC, FREQ_ECH)) n += BLOC;
    if (progression && millis() - dernier > 250) {
      dernier = millis();
      progression((millis() - t0) / 1000.0f);
    }
  }
  while (M5.Mic.isRecording()) delay(1);      // attendre la fin du dernier bloc
  return n;
}

const int16_t* audioDonnees() {
  return tampon;
}
