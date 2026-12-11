// reglages.h – BACKEND : réglages de l'utilisateur, conservés après extinction
// Les réglages sont stockés dans la mémoire flash de la Tab5 (NVS) via la bibliothèque Preferences.
#pragma once
#include <Arduino.h>

struct Reglages {
  String ssid;          // nom du réseau Wi-Fi choisi par l'utilisateur
  String motDePasse;    // mot de passe du Wi-Fi
  String nom;           // nom affiché aux autres Tab5 (ex. « Accueil », « Victorina »)
  String maLangue;      // code de la langue du propriétaire de la Tab5 (ex. "fr")
};

extern Reglages reglages;   // réglages en cours, accessibles partout

// Lit les réglages en mémoire flash. Au tout premier démarrage, met des valeurs par défaut.
void reglagesCharger();

// Écrit les réglages actuels en mémoire flash.
void reglagesSauver();

// Efface tous les réglages (retour « sortie d'usine »).
void reglagesEffacer();

// Affiche les réglages dans le moniteur série (mot de passe masqué), pour les tests.
void reglagesAfficherSerie();
