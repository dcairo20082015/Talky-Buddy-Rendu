// admin.h – BACKEND : consignes de l'administrateur (bannissement et sourdine)
// Un PC administrateur (script admin/admin_talky.py) diffuse régulièrement sur le port UDP
// l'état du réseau : {"t":"adm","ban":["192.168.1.12",...],"mute":["192.168.1.14",...]}
//   - Tab5 bannie  : ne peut plus envoyer ni recevoir de messages ; les autres Tab5 la retirent
//                    de leur liste et ignorent ses paquets.
//   - Tab5 muette  : peut recevoir, mais ne peut plus envoyer ; les autres ignorent ses messages.
// L'état est renvoyé toutes les 2 s par le PC : une Tab5 qui redémarre le récupère tout de suite.
#pragma once
#include <Arduino.h>
#include <IPAddress.h>
#include <ArduinoJson.h>

// Traite un paquet « adm ». Renvoie true si l'état de CETTE Tab5 (banni / muet) a changé.
bool adminTraiter(const IPAddress& ip, JsonDocument& doc);

bool adminEstBanni(const IPAddress& ip);   // une autre Tab5 est-elle bannie ?
bool adminEstMuet(const IPAddress& ip);    // une autre Tab5 est-elle en sourdine ?
bool adminMoiBanni();                      // cette Tab5 est-elle bannie ?
bool adminMoiMuet();                       // cette Tab5 est-elle en sourdine ?

// Texte court envoyé dans l'annonce de présence pour que le PC voie l'état appliqué : "ok", "mute", "ban".
const char* adminEtatCourt();
