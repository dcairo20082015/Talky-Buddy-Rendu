// reseau.cpp – BACKEND : Wi-Fi (via l'ESP32-C6 de la Tab5) et UDP
#include "reseau.h"
#include "config.h"
#include <WiFiUdp.h>

static WiFiUDP udp;
static bool udpOuvert = false;

void reseauDemarrer() {
  WiFi.setPins(SDIO_CLK, SDIO_CMD, SDIO_D0, SDIO_D1, SDIO_D2, SDIO_D3, SDIO_RST);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
}

bool reseauConnecter(const String& ssid, const String& motDePasse) {
  if (ssid.length() == 0) return false;
  WiFi.disconnect();
  delay(100);
  if (motDePasse.length()) WiFi.begin(ssid.c_str(), motDePasse.c_str());
  else                     WiFi.begin(ssid.c_str());

  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_TIMEOUT_MS) delay(200);
  if (WiFi.status() != WL_CONNECTED) return false;

  if (!udpOuvert) udpOuvert = udp.begin(PORT_UDP);
  return true;
}

bool reseauConnecte() {
  return WiFi.status() == WL_CONNECTED;
}

String reseauNomWifi() {
  return reseauConnecte() ? WiFi.SSID() : String("");
}

int reseauMonNumero() {
  return reseauConnecte() ? WiFi.localIP()[3] : 0;
}

static int barresDepuisRssi(int rssi) {
  if (rssi >= -55) return 4;
  if (rssi >= -65) return 3;
  if (rssi >= -75) return 2;
  if (rssi >= -85) return 1;
  return 0;
}

int reseauNiveauSignal() {
  return reseauConnecte() ? barresDepuisRssi(WiFi.RSSI()) : 0;
}

int reseauScanner(std::vector<ReseauWifi>& resultats) {
  resultats.clear();
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++) {
    String nom = WiFi.SSID(i);
    if (nom.length() == 0) continue;                      // réseaux masqués : ignorés
    bool doublon = false;
    for (auto& r : resultats) {
      if (r.ssid == nom) {                                // même réseau vu par plusieurs bornes
        if (WiFi.RSSI(i) > r.rssi) r.rssi = WiFi.RSSI(i);
        doublon = true;
        break;
      }
    }
    if (!doublon) resultats.push_back({nom, WiFi.RSSI(i), WiFi.encryptionType(i) != WIFI_AUTH_OPEN});
  }
  WiFi.scanDelete();
  // tri du plus fort au plus faible
  for (size_t i = 0; i < resultats.size(); i++)
    for (size_t j = i + 1; j < resultats.size(); j++)
      if (resultats[j].rssi > resultats[i].rssi) std::swap(resultats[i], resultats[j]);
  return (int)resultats.size();
}

bool reseauEnvoyer(const IPAddress& destination, const String& donnees) {
  if (!reseauConnecte() || !udpOuvert) return false;
  udp.beginPacket(destination, PORT_UDP);
  udp.write((const uint8_t*)donnees.c_str(), donnees.length());
  return udp.endPacket() == 1;
}

bool reseauDiffuser(const String& donnees) {
  return reseauEnvoyer(WiFi.broadcastIP(), donnees);
}

bool reseauLire(Paquet& paquet) {
  if (!reseauConnecte() || !udpOuvert) return false;
  int taille = udp.parsePacket();
  if (taille <= 0) return false;
  static char tampon[2048];
  int n = udp.read(tampon, sizeof(tampon) - 1);
  if (n <= 0) return false;
  tampon[n] = '\0';
  paquet.ip = udp.remoteIP();
  paquet.donnees = String(tampon);
  if (paquet.ip == WiFi.localIP()) return false;          // notre propre diffusion revient : on l'ignore
  return true;
}
