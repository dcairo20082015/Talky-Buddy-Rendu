// admin.cpp – BACKEND : listes bannis / sourdine reçues du PC administrateur
#include "admin.h"
#include <WiFi.h>
#include <vector>

static std::vector<IPAddress> bannis;
static std::vector<IPAddress> muets;
static bool moiBanni = false;
static bool moiMuet  = false;

static void lireListe(JsonArrayConst tableau, std::vector<IPAddress>& liste) {
  liste.clear();
  for (JsonVariantConst v : tableau) {
    const char* texte = v.as<const char*>();
    IPAddress ip;
    if (texte && ip.fromString(texte)) liste.push_back(ip);
  }
}

static bool contient(const std::vector<IPAddress>& liste, const IPAddress& ip) {
  for (auto& x : liste)
    if (x == ip) return true;
  return false;
}

bool adminTraiter(const IPAddress& ip, JsonDocument& doc) {
  lireListe(doc["ban"].as<JsonArrayConst>(), bannis);
  lireListe(doc["mute"].as<JsonArrayConst>(), muets);
  bool avantBanni = moiBanni, avantMuet = moiMuet;
  IPAddress moi = WiFi.localIP();
  moiBanni = contient(bannis, moi);
  moiMuet  = contient(muets, moi);
  if (moiBanni != avantBanni || moiMuet != avantMuet)
    Serial.printf("[admin] consigne de %s : banni=%d muet=%d\n", ip.toString().c_str(), moiBanni, moiMuet);
  return moiBanni != avantBanni || moiMuet != avantMuet;
}

bool adminEstBanni(const IPAddress& ip) { return contient(bannis, ip); }
bool adminEstMuet(const IPAddress& ip)  { return contient(muets, ip); }
bool adminMoiBanni()                    { return moiBanni; }
bool adminMoiMuet()                     { return moiMuet; }

const char* adminEtatCourt() {
  if (moiBanni) return "ban";
  if (moiMuet)  return "mute";
  return "ok";
}
