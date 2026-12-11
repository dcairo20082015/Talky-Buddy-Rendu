// reglages.cpp – BACKEND : sauvegarde des réglages en mémoire flash (NVS)
#include "reglages.h"
#include "config.h"
#include <Preferences.h>

#if __has_include("secrets.h")
#include "secrets.h"          // valeurs Wi-Fi par défaut, facultatives
#endif
#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD ""
#endif

Reglages reglages;

static const char* ESPACE = "talkybuddy";   // nom de l'espace de stockage dans la flash

// Nom par défaut unique : « Tab5- » suivi des 4 derniers chiffres hexadécimaux de l'identifiant de la puce.
static String nomParDefaut() {
  uint64_t id = ESP.getEfuseMac();
  char buf[16];
  snprintf(buf, sizeof(buf), "Tab5-%04X", (unsigned)(id & 0xFFFF));
  return String(buf);
}

void reglagesCharger() {
  Preferences p;
  p.begin(ESPACE, true);                     // true = lecture seule
  reglages.ssid       = p.getString("ssid", WIFI_SSID);
  reglages.motDePasse = p.getString("mdp",  WIFI_PASSWORD);
  reglages.nom        = p.getString("nom",  nomParDefaut());
  reglages.maLangue   = p.getString("lang", "fr");
  p.end();
}

void reglagesSauver() {
  Preferences p;
  p.begin(ESPACE, false);                    // false = lecture/écriture
  p.putString("ssid", reglages.ssid);
  p.putString("mdp",  reglages.motDePasse);
  p.putString("nom",  reglages.nom);
  p.putString("lang", reglages.maLangue);
  p.end();
}

void reglagesEffacer() {
  Preferences p;
  p.begin(ESPACE, false);
  p.clear();
  p.end();
  reglagesCharger();                         // recharge les valeurs par défaut
}

void reglagesAfficherSerie() {
  Serial.println("---- Réglages ----");
  Serial.printf("Nom         : %s\n", reglages.nom.c_str());
  Serial.printf("Ma langue   : %s (%s)\n", reglages.maLangue.c_str(), langueParCode(reglages.maLangue).nomAffiche);
  Serial.printf("Wi-Fi       : %s\n", reglages.ssid.length() ? reglages.ssid.c_str() : "(aucun)");
  Serial.printf("Mot de passe: %s\n", reglages.motDePasse.length() ? "********" : "(aucun)");
  Serial.println("------------------");
}
