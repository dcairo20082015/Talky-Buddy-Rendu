// annuaire.h – BACKEND : découverte automatique des autres Tab5 du même réseau Wi-Fi
// Chaque Tab5 annonce régulièrement « je suis là, je m'appelle X, je parle Y ».
// L'utilisateur ne voit jamais d'adresse IP complète : seulement le nom et le dernier nombre (n°).
#pragma once
#include <Arduino.h>
#include <IPAddress.h>
#include <ArduinoJson.h>
#include <vector>

struct Pair {
  IPAddress ip;
  String    nom;       // nom choisi dans les réglages de cette Tab5
  String    langue;    // code de la langue de son propriétaire ("fr", "en"…)
  uint32_t  vuA;       // dernier signe de vie (millis)
};

// À appeler souvent dans loop() : envoie notre annonce et retire les Tab5 disparues.
// Renvoie true si la liste a changé (pour redessiner l'écran).
bool annuaireTick();

// Traite une annonce reçue. Renvoie true si la liste a changé.
bool annuaireTraiter(const IPAddress& ip, JsonDocument& doc);

// Retire une Tab5 de la liste (ex. bannie par l'administrateur). Renvoie true si elle y était.
bool annuaireRetirer(const IPAddress& ip);

// Retire toutes les Tab5 bannies par l'administrateur. Renvoie true si la liste a changé.
bool annuaireRetirerBannis();

const std::vector<Pair>& annuaireListe();
const Pair* annuaireTrouver(const IPAddress& ip);

// Libellé lisible pour l'utilisateur, ex. « Accueil · n°14 · EN »
String annuaireLibelle(const Pair& p);
