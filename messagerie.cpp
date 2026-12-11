// messagerie.cpp – BACKEND : format des messages échangés
#include "messagerie.h"
#include "reglages.h"
#include "reseau.h"

bool messagerieEnvoyer(const IPAddress& destination, bool versTous, const String& texte, bool aTraduire) {
  JsonDocument doc;
  doc["t"] = "msg";
  doc["nom"] = reglages.nom;
  doc["mode"] = aTraduire ? "trad" : "transcr";
  doc["texte"] = texte;
  String json;
  serializeJson(doc, json);
  return versTous ? reseauDiffuser(json) : reseauEnvoyer(destination, json);
}

bool messagerieDecoder(const IPAddress& ip, JsonDocument& doc, Message& message) {
  String texte = doc["texte"] | "";
  if (texte.length() == 0) return false;
  message.de = doc["nom"] | "?";
  message.numero = ip[3];
  message.texte = texte;
  message.aTraduire = String(doc["mode"] | "trad") == "trad";
  return true;
}
