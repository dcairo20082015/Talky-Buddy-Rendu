// ia.h – BACKEND : transcription (voix → texte) et traduction (texte → texte)
// Implémentation actuelle : API OpenAI. Pour passer à un autre service (PC local, Google…),
// seul ia.cpp est à réécrire : le reste du programme ne change pas.
#pragma once
#include <Arduino.h>

// Transcrit nbEchantillons d'audio 16 kHz mono. En cas d'échec, « sortie » contient le message d'erreur.
bool iaTranscrire(const int16_t* audio, size_t nbEchantillons, String& sortie);

// Traduit « texte » vers la langue nommée (ex. "anglais"). Si le texte y est déjà, il est recopié.
bool iaTraduire(const String& texte, const char* langueCible, String& sortie);
