// ia.cpp – BACKEND : appels à l'API OpenAI (HTTPS via Wi-Fi)
#include "ia.h"
#include "config.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "secrets.h"       // OPENAI_API_KEY

static String messageErreur(int code, const String& corps) {
  if (code < 0) return "Pas de réponse du service (internet ?)";
  JsonDocument doc;
  if (!deserializeJson(doc, corps) && doc["error"]["message"].is<const char*>()) {
    if (code == 401) return "Clé API refusée (vérifiez secrets.h)";
    if (code == 429) return "Crédit API épuisé ou trop de demandes";
    return "Erreur " + String(code) + " : " + String((const char*)doc["error"]["message"]);
  }
  return "Erreur du service (code " + String(code) + ")";
}

static void ecrireEnteteWav(uint8_t* p, uint32_t nbOctetsAudio) {
  auto u32 = [&](uint32_t v) { memcpy(p, &v, 4); p += 4; };
  auto u16 = [&](uint16_t v) { memcpy(p, &v, 2); p += 2; };
  memcpy(p, "RIFF", 4); p += 4; u32(36 + nbOctetsAudio);
  memcpy(p, "WAVE", 4); p += 4;
  memcpy(p, "fmt ", 4); p += 4; u32(16); u16(1); u16(1);
  u32(FREQ_ECH); u32(FREQ_ECH * 2); u16(2); u16(16);
  memcpy(p, "data", 4); p += 4; u32(nbOctetsAudio);
}

bool iaTranscrire(const int16_t* audio, size_t nbEchantillons, String& sortie) {
  const String limite = "----TalkyBuddyLimite7MA4YWxk";
  const String debut =
      "--" + limite + "\r\nContent-Disposition: form-data; name=\"model\"\r\n\r\n" MODELE_TRANSCRIPTION "\r\n"
      "--" + limite + "\r\nContent-Disposition: form-data; name=\"file\"; filename=\"audio.wav\"\r\n"
      "Content-Type: audio/wav\r\n\r\n";
  const String fin = "\r\n--" + limite + "--\r\n";
  const uint32_t nbOctetsAudio = nbEchantillons * 2;
  const size_t taille = debut.length() + 44 + nbOctetsAudio + fin.length();

  uint8_t* corps = (uint8_t*)heap_caps_malloc(taille, MALLOC_CAP_SPIRAM);
  if (!corps) { sortie = "Mémoire insuffisante"; return false; }
  uint8_t* p = corps;
  memcpy(p, debut.c_str(), debut.length()); p += debut.length();
  ecrireEnteteWav(p, nbOctetsAudio);         p += 44;
  memcpy(p, audio, nbOctetsAudio);            p += nbOctetsAudio;
  memcpy(p, fin.c_str(), fin.length());

  WiFiClientSecure client;
  client.setInsecure();                       // prototype : certificat non vérifié
  HTTPClient http;
  http.setTimeout(TIMEOUT_HTTP_MS);
  http.begin(client, "https://api.openai.com/v1/audio/transcriptions");
  http.addHeader("Authorization", String("Bearer ") + OPENAI_API_KEY);
  http.addHeader("Content-Type", "multipart/form-data; boundary=" + limite);
  int code = http.POST(corps, taille);
  String reponse = http.getString();
  http.end();
  heap_caps_free(corps);

  if (code != 200) { sortie = messageErreur(code, reponse); return false; }
  JsonDocument doc;
  if (deserializeJson(doc, reponse)) { sortie = "Réponse illisible"; return false; }
  sortie = String((const char*)(doc["text"] | ""));
  sortie.trim();
  return true;
}

bool iaTraduire(const String& texte, const char* langueCible, String& sortie) {
  JsonDocument req;
  req["model"] = MODELE_TRADUCTION;
  req["reasoning_effort"] = "none";
  JsonArray msgs = req["messages"].to<JsonArray>();
  JsonObject sys = msgs.add<JsonObject>();
  sys["role"] = "system";
  sys["content"] = String("Tu es un interprète. Traduis le message de l'utilisateur en ") + langueCible +
                   ". Réponds uniquement par la traduction, sans guillemets ni commentaire. "
                   "Si le message est déjà en " + langueCible + ", recopie-le tel quel.";
  JsonObject usr = msgs.add<JsonObject>();
  usr["role"] = "user";
  usr["content"] = texte;
  String corps;
  serializeJson(req, corps);

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(TIMEOUT_HTTP_MS);
  http.begin(client, "https://api.openai.com/v1/chat/completions");
  http.addHeader("Authorization", String("Bearer ") + OPENAI_API_KEY);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(corps);
  String reponse = http.getString();
  http.end();

  if (code != 200) { sortie = messageErreur(code, reponse); return false; }
  JsonDocument doc;
  if (deserializeJson(doc, reponse)) { sortie = "Réponse illisible"; return false; }
  sortie = String((const char*)(doc["choices"][0]["message"]["content"] | ""));
  sortie.trim();
  return true;
}
