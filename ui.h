// ui.h – FRONT : dessin des écrans et détection des zones touchées
// Le front ne contient aucune logique métier : il affiche ce qu'on lui donne (structures « Vue… »)
// et signale quel bouton a été touché. Les décisions sont prises dans talky_buddy_v2.ino.
#pragma once
#include <Arduino.h>
#include <vector>
#include "reseau.h"

// ------------------------------------------------------------------ onglets et écrans
enum Onglet { ONGLET_COMM, ONGLET_DEAF, ONGLET_REGLAGES };
enum Ecran  { ECRAN_ONGLET, ECRAN_LISTE_WIFI, ECRAN_CLAVIER };

// ------------------------------------------------------------------ identifiants des boutons
enum IdBouton {
  BTN_AUCUN = 0,
  BTN_ONGLET,          // param = Onglet
  BTN_PARLER,
  BTN_MODE,            // param = 0 Traduction, 1 Transcription
  BTN_DEST,            // param = 0 « Toutes », sinon index du pair + 1
  BTN_EFFACER,
  BTN_NOM,
  BTN_LANGUE,          // param = index dans LANGUES
  BTN_WIFI_CHANGER,
  BTN_WIFI_RESEAU,     // param = index dans la liste des réseaux
  BTN_WIFI_ACTUALISER,
  BTN_RETOUR,
  BTN_TOUCHE,          // param = caractère, ou touche spéciale ci-dessous
  BTN_CLAVIER_OK,
  BTN_CLAVIER_ANNULER,
  BTN_CLAVIER_VOIR,
};
enum ToucheSpeciale { K_MAJ = 1, K_SUPPR = 2, K_ESPACE = 3, K_SYMBOLES = 4 };

// ------------------------------------------------------------------ données affichées
struct VueComm {
  bool   modeTraduction = true;
  String recuDe;                       // « Accueil (n°14) »
  String recuTexte = "Aucun message pour l'instant.";
  String monTexte;                     // ce que j'ai dit
  String envoyeA;                      // à qui je l'ai envoyé
  std::vector<String> destinations;    // [0] = « Toutes les Tab5 », puis les Tab5 trouvées
  int    destSelection = 0;
  String etat;
  uint16_t couleurEtat = 0;
};

struct VueDeaf {
  String texte;                        // texte affiché en grand pour la personne malentendante
  String nomLangue;                    // langue d'affichage
  String etat;
  uint16_t couleurEtat = 0;
};

struct VueReglages {
  String nom;
  String langueCode;
  String wifi;                         // « Connecté à X » ou « Non connecté »
  int    monNumero = 0;
  String etat;
  uint16_t couleurEtat = 0;
};

struct VueListeWifi {
  std::vector<ReseauWifi> reseaux;
  String etat;
};

struct VueClavier {
  String titre;
  String saisie;
  bool   motDePasse = false;           // masque la saisie par des points
  bool   voir = false;                 // affiche le mot de passe en clair
  bool   majuscules = false;
  bool   symboles = false;
};

// ------------------------------------------------------------------ fonctions
void uiDemarrer();
void uiDefinirStatut(const String& statut, int barresWifi);   // texte du bandeau, à droite

void uiDessinerComm(const VueComm& v, int nonLus);
void uiDessinerDeaf(const VueDeaf& v, int nonLus);
void uiDessinerReglages(const VueReglages& v, int nonLus);
void uiDessinerListeWifi(const VueListeWifi& v, int nonLus);
void uiDessinerClavier(const VueClavier& v);
void uiDessinerAttente(const String& message);                // écran plein « Connexion… »

// Redessine le bouton Parler pendant l'enregistrement.
void uiProgressionParler(float secondes);

// Renvoie l'identifiant du bouton situé sous le doigt (et son paramètre).
IdBouton uiBoutonTouche(int x, int y, int& param);
