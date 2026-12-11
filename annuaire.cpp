// annuaire.cpp – BACKEND : annonces de présence et liste des Tab5 voisines
#include "annuaire.h"
#include "config.h"
#include "reglages.h"
#include "reseau.h"
#include "admin.h"

static std::vector<Pair> pairs;
static uint32_t derniereAnnonce = 0;

static void envoyerAnnonce() {
  JsonDocument doc;
  doc["t"] = "hi";
  doc["nom"] = reglages.nom;
  doc["lang"] = reglages.maLangue;
  doc["etat"] = adminEtatCourt();     // lu par le PC administrateur (ok / mute / ban)
  String json;
  serializeJson(doc, json);
  reseauDiffuser(json);
}

bool annuaireTick() {
  if (!reseauConnecte()) {
    bool changement = !pairs.empty();
    pairs.clear();
    return changement;
  }
  if (millis() - derniereAnnonce >= ANNONCE_PERIODE_MS) {
    derniereAnnonce = millis();
    envoyerAnnonce();
  }
  bool changement = false;
  for (size_t i = 0; i < pairs.size();) {
    if (millis() - pairs[i].vuA > ANNONCE_EXPIRE_MS) {
      pairs.erase(pairs.begin() + i);
      changement = true;
    } else {
      i++;
    }
  }
  return changement;
}

bool annuaireTraiter(const IPAddress& ip, JsonDocument& doc) {
  if (adminEstBanni(ip)) return annuaireRetirer(ip);   // Tab5 bannie : jamais dans la liste
  String nom = doc["nom"] | "";
  String langue = doc["lang"] | "fr";
  for (auto& p : pairs) {
    if (p.ip == ip) {
      bool changement = (p.nom != nom) || (p.langue != langue);
      p.nom = nom;
      p.langue = langue;
      p.vuA = millis();
      return changement;
    }
  }
  if (pairs.size() >= NB_PAIRS_MAX) return false;
  pairs.push_back({ip, nom, langue, (uint32_t)millis()});
  envoyerAnnonce();          // le nouveau venu nous découvre tout de suite, sans attendre 3 s
  return true;
}

bool annuaireRetirer(const IPAddress& ip) {
  for (size_t i = 0; i < pairs.size(); i++) {
    if (pairs[i].ip == ip) {
      pairs.erase(pairs.begin() + i);
      return true;
    }
  }
  return false;
}

bool annuaireRetirerBannis() {
  bool changement = false;
  for (size_t i = 0; i < pairs.size();) {
    if (adminEstBanni(pairs[i].ip)) { pairs.erase(pairs.begin() + i); changement = true; }
    else i++;
  }
  return changement;
}

const std::vector<Pair>& annuaireListe() {
  return pairs;
}

const Pair* annuaireTrouver(const IPAddress& ip) {
  for (auto& p : pairs)
    if (p.ip == ip) return &p;
  return nullptr;
}

String annuaireLibelle(const Pair& p) {
  String code = p.langue;
  code.toUpperCase();
  return p.nom + " · n°" + String(p.ip[3]) + " · " + code;
}
