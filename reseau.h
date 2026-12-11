// reseau.h – BACKEND : connexion Wi-Fi, recherche de réseaux, canal UDP entre Tab5
// Aucune fonction ici ne dessine à l'écran.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <vector>

// Un réseau trouvé lors d'une recherche
struct ReseauWifi {
  String ssid;
  int    rssi;        // puissance du signal en dBm (-30 = excellent, -90 = très faible)
  bool   protege;     // true si un mot de passe est demandé
};

// Un paquet reçu d'une autre Tab5
struct Paquet {
  IPAddress ip;       // adresse de l'expéditeur
  String    donnees;  // contenu JSON
};

// Prépare la puce Wi-Fi (à appeler une seule fois dans setup).
void reseauDemarrer();

// Se connecte au réseau indiqué. Bloquant, au plus WIFI_TIMEOUT_MS. Renvoie true si connecté.
bool reseauConnecter(const String& ssid, const String& motDePasse);

bool   reseauConnecte();
String reseauNomWifi();          // nom du réseau auquel on est connecté
int    reseauMonNumero();        // dernier nombre de l'adresse IP (ex. 12 pour 172.20.10.12), 0 si déconnecté
int    reseauNiveauSignal();     // 0 à 4 barres

// Recherche les réseaux à portée, sans doublons, du plus fort au plus faible.
int reseauScanner(std::vector<ReseauWifi>& resultats);

// Envoi d'un paquet JSON à une Tab5 précise, ou à toutes (diffusion sur le réseau local).
bool reseauEnvoyer(const IPAddress& destination, const String& donnees);
bool reseauDiffuser(const String& donnees);

// Lit le prochain paquet reçu, s'il y en a un. Ignore nos propres diffusions.
bool reseauLire(Paquet& paquet);
