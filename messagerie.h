// messagerie.h – BACKEND : envoi et réception des messages texte entre Tab5
// Le message part dans la langue d'origine ; c'est la Tab5 qui le reçoit qui le traduit
// dans la langue de son propriétaire (si le mode « Traduction » est choisi).
#pragma once
#include <Arduino.h>
#include <IPAddress.h>
#include <ArduinoJson.h>

struct Message {
  String    de;          // nom de l'expéditeur
  int       numero;      // dernier nombre de son adresse IP
  String    texte;       // texte transcrit (langue d'origine)
  bool      aTraduire;   // true = mode Traduction, false = mode Transcription
};

// Envoie un texte à une Tab5 précise (versTous = false) ou à toutes (versTous = true).
bool messagerieEnvoyer(const IPAddress& destination, bool versTous, const String& texte, bool aTraduire);

// Décode un paquet de type « msg ». Renvoie true si c'est un message valide.
bool messagerieDecoder(const IPAddress& ip, JsonDocument& doc, Message& message);
