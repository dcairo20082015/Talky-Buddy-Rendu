// audio.h – BACKEND : enregistrement de la voix avec le micro de la Tab5
#pragma once
#include <Arduino.h>
#include <functional>

// Réserve la mémoire (PSRAM) et démarre le micro. Renvoie false si la mémoire manque.
bool audioDemarrer();

// Enregistre tant que continuer() renvoie true (ex. : doigt posé sur le bouton),
// au plus DUREE_MAX_S secondes. progression(secondes) est appelée environ 4 fois par seconde.
// Renvoie le nombre d'échantillons enregistrés.
size_t audioEnregistrer(std::function<bool()> continuer, std::function<void(float)> progression);

// Accès au dernier enregistrement (16 kHz, 16 bits, mono).
const int16_t* audioDonnees();
