/*
 * Talky-Buddy v2 – talkie-walkie traducteur sur M5Stack Tab5
 * ============================================================================
 * Onglets :
 *   - Trad / Transcription : on choisit à qui envoyer (une Tab5 précise ou toutes), on maintient
 *     « Parler », on parle, on relâche. Le texte part vers la ou les Tab5 choisies.
 *       · Traduction    : chaque Tab5 qui reçoit traduit dans la langue de son propriétaire ;
 *       · Transcription : le texte s'affiche tel quel, sans traduction.
 *   - Deaf : la personne malentendante tend SA Tab5 à son interlocuteur. Celui-ci parle ;
 *     le texte s'affiche en grand SUR LA MÊME Tab5, dans la langue de la personne malentendante.
 *   - Réglages : nom de la Tab5, langue, choix du Wi-Fi (liste + clavier tactile). Tout est
 *     mémorisé, même après extinction.
 *
 * Organisation du code :
 *   BACKEND (aucun affichage) : reglages, reseau, annuaire, messagerie, audio, ia
 *   FRONT   (affichage seul)  : ui
 *   Ce fichier relie les deux : il reçoit les touches de l'écran et décide quoi faire.
 *
 * Administration (page web sur PC, script admin/admin_talky.py) :
 *   le PC diffuse la liste des Tab5 bannies et en sourdine (paquet « adm », voir admin.h).
 *   Tab5 bannie : ne peut plus ni envoyer ni recevoir ; Tab5 en sourdine : ne peut plus envoyer.
 *
 * Matériel : M5Stack Tab5 · Carte Arduino : M5Tab5 (paquet M5Stack)
 * Bibliothèques : M5Unified, M5GFX, ArduinoJson (>= 7)
 * Fichier à fournir : secrets.h (OPENAI_API_KEY, et facultativement WIFI_SSID / WIFI_PASSWORD)
 */

#include <M5Unified.h>
#include "config.h"
#include "reglages.h"
#include "reseau.h"
#include "annuaire.h"
#include "messagerie.h"
#include "admin.h"
#include "audio.h"
#include "ia.h"
#include "ui.h"

// ============================================================================
//  État de l'application
// ============================================================================
static Onglet onglet = ONGLET_COMM;
static Ecran  ecran  = ECRAN_ONGLET;
static int    nonLus = 0;

static VueComm      vueComm;
static VueDeaf      vueDeaf;
static VueReglages  vueReglages;
static VueListeWifi vueWifi;
static VueClavier   vueClavier;

// Destinataire choisi : « toutes » ou l'adresse d'une Tab5 précise
static bool      destTous = true;
static IPAddress destIp;

// À quoi sert le clavier quand il est ouvert
enum ButClavier { CLAVIER_NOM, CLAVIER_MOT_DE_PASSE };
static ButClavier butClavier = CLAVIER_NOM;
static String     ssidChoisi;

// ============================================================================
//  Préparation des données à afficher (backend → front)
// ============================================================================
static void majStatut() {
  String s = reglages.nom;
  if (reseauConnecte()) s += "  ·  n°" + String(reseauMonNumero());
  else                  s += "  ·  hors ligne";
  if (adminMoiBanni())     s += "  ·  BANNIE";
  else if (adminMoiMuet()) s += "  ·  MUET";
  uiDefinirStatut(s, reseauNiveauSignal());
}

static void majDestinations() {
  vueComm.destinations.clear();
  vueComm.destinations.push_back("Toutes les Tab5");
  vueComm.destSelection = 0;
  const auto& liste = annuaireListe();
  for (size_t i = 0; i < liste.size(); i++) {
    vueComm.destinations.push_back(annuaireLibelle(liste[i]));
    if (!destTous && liste[i].ip == destIp) vueComm.destSelection = (int)i + 1;
  }
}

static void majReglages() {
  vueReglages.nom = reglages.nom;
  vueReglages.langueCode = reglages.maLangue;
  vueReglages.wifi = reseauConnecte() ? "Connecté à « " + reseauNomWifi() + " »" : String("Non connecté");
  vueReglages.monNumero = reseauMonNumero();
}

static void redessiner() {
  majStatut();
  if (ecran == ECRAN_CLAVIER)    { uiDessinerClavier(vueClavier); return; }
  if (ecran == ECRAN_LISTE_WIFI) { uiDessinerListeWifi(vueWifi, nonLus); return; }
  switch (onglet) {
    case ONGLET_COMM:     majDestinations(); uiDessinerComm(vueComm, nonLus); break;
    case ONGLET_DEAF:     vueDeaf.nomLangue = langueParCode(reglages.maLangue).nomAffiche;
                          uiDessinerDeaf(vueDeaf, nonLus); break;
    case ONGLET_REGLAGES: majReglages(); uiDessinerReglages(vueReglages, nonLus); break;
  }
}

static void etat(const String& texte, uint16_t couleur) {
  if (onglet == ONGLET_COMM)          { vueComm.etat = texte;     vueComm.couleurEtat = couleur; }
  else if (onglet == ONGLET_DEAF)     { vueDeaf.etat = texte;     vueDeaf.couleurEtat = couleur; }
  else                                { vueReglages.etat = texte; vueReglages.couleurEtat = couleur; }
  redessiner();
}

// ============================================================================
//  Enregistrer puis transcrire (commun aux onglets Trad et Deaf)
// ============================================================================
static bool ecouterEtTranscrire(String& texte) {
  size_t n = audioEnregistrer(
      []() { M5.update(); return M5.Touch.getDetail().isPressed(); },
      [](float s) { uiProgressionParler(s); });
  if (n * 1000 / FREQ_ECH < DUREE_MIN_MS) { etat("Trop court : maintenez le bouton pendant que vous parlez.", C_GRIS); return false; }
  if (!reseauConnecte()) { etat("Pas de Wi-Fi : choisissez un réseau dans Réglages.", C_ROUGE); return false; }

  etat("Transcription...", C_NUIT);
  if (!iaTranscrire(audioDonnees(), n, texte)) { etat(texte, C_ROUGE); return false; }
  if (texte.length() == 0) { etat("Rien entendu, réessayez.", C_GRIS); return false; }
  return true;
}

// ---------------------------------------------------------------- onglet Trad / Transcription
// Vérifie que l'administrateur autorise cette Tab5 à envoyer. Sinon, explique pourquoi.
static bool envoiAutorise() {
  if (adminMoiBanni()) { etat("Tab5 bannie par l'administrateur : envoi et réception bloqués.", C_ROUGE); return false; }
  if (adminMoiMuet())  { etat("Tab5 en sourdine (mute) par l'administrateur : envoi impossible.", C_ROUGE); return false; }
  return true;
}

static void parlerComm() {
  if (!envoiAutorise()) return;
  String texte;
  uint32_t t0 = millis();
  if (!ecouterEtTranscrire(texte)) return;
  vueComm.monTexte = texte;
  if (!envoiAutorise()) return;

  if (!destTous && !annuaireTrouver(destIp)) { etat("Cette Tab5 n'est plus connectée. Choisissez un autre destinataire.", C_ROUGE); return; }
  vueComm.envoyeA = destTous ? String("toutes les Tab5") : annuaireLibelle(*annuaireTrouver(destIp));

  if (!messagerieEnvoyer(destIp, destTous, texte, vueComm.modeTraduction)) { etat("Échec de l'envoi sur le Wi-Fi.", C_ROUGE); return; }
  char buf[48];
  snprintf(buf, sizeof(buf), "Envoyé (%.1f s)", (millis() - t0) / 1000.0f);
  Serial.printf("[latence envoi] %lu ms\n", (unsigned long)(millis() - t0));
  etat(buf, C_VERT);
}

// ---------------------------------------------------------------- onglet Deaf
static void parlerDeaf() {
  String texte, traduit;
  uint32_t t0 = millis();
  if (!ecouterEtTranscrire(texte)) return;
  etat("Traduction...", C_NUIT);
  if (!iaTraduire(texte, langueParCode(reglages.maLangue).nomPourIA, traduit)) {
    vueDeaf.texte = texte;                         // à défaut, on affiche le texte non traduit
    etat(traduit, C_ROUGE);
    return;
  }
  vueDeaf.texte = traduit;
  char buf[48];
  snprintf(buf, sizeof(buf), "Affiché (%.1f s)", (millis() - t0) / 1000.0f);
  etat(buf, C_VERT);
}

// ---------------------------------------------------------------- réception d'un message
static void recevoir(const Message& m) {
  String texte = m.texte;
  if (m.aTraduire) {
    String traduit;
    if (iaTraduire(m.texte, langueParCode(reglages.maLangue).nomPourIA, traduit)) texte = traduit;
  }
  vueComm.recuDe = m.de + " (n°" + String(m.numero) + ")";
  vueComm.recuTexte = texte;
  if (onglet != ONGLET_COMM || ecran != ECRAN_ONGLET) nonLus++;
  redessiner();
}

static void lireReseau() {
  Paquet p;
  bool listeChangee = false;
  while (reseauLire(p)) {
    JsonDocument doc;
    if (deserializeJson(doc, p.donnees)) continue;
    String type = doc["t"] | "";
    if (type == "adm") {
      // consignes du PC administrateur
      if (adminTraiter(p.ip, doc)) {
        if (adminMoiBanni())     etat("Cette Tab5 a été bannie par l'administrateur.", C_ROUGE);
        else if (adminMoiMuet()) etat("Cette Tab5 a été mise en sourdine (mute) par l'administrateur.", C_ROUGE);
        else                     etat("L'administrateur a rétabli cette Tab5.", C_VERT);
      }
      listeChangee |= annuaireRetirerBannis();
    } else if (type == "hi") {
      listeChangee |= annuaireTraiter(p.ip, doc);
    } else if (type == "msg") {
      // message ignoré si : je suis bannie, ou l'expéditeur est banni / en sourdine
      if (adminMoiBanni() || adminEstBanni(p.ip) || adminEstMuet(p.ip)) continue;
      Message m;
      if (messagerieDecoder(p.ip, doc, m)) recevoir(m);
    }
  }
  listeChangee |= annuaireTick();
  if (listeChangee && ecran == ECRAN_ONGLET && onglet == ONGLET_COMM) redessiner();
}

// ============================================================================
//  Wi-Fi depuis les Réglages
// ============================================================================
static void rechercherReseaux() {
  vueWifi.reseaux.clear();
  vueWifi.etat = "";
  ecran = ECRAN_LISTE_WIFI;
  uiDessinerAttente("Recherche des réseaux Wi-Fi...");
  reseauScanner(vueWifi.reseaux);
  redessiner();
}

static void connecterWifi(const String& ssid, const String& mdp) {
  uiDessinerAttente("Connexion à « " + ssid + " »...");
  if (reseauConnecter(ssid, mdp)) {
    reglages.ssid = ssid;
    reglages.motDePasse = mdp;
    reglagesSauver();
    ecran = ECRAN_ONGLET;
    onglet = ONGLET_REGLAGES;
    vueReglages.etat = "Connecté. Ce réseau sera utilisé automatiquement au prochain démarrage.";
    vueReglages.couleurEtat = C_VERT;
  } else {
    ecran = ECRAN_LISTE_WIFI;
    vueWifi.etat = "Connexion impossible : mot de passe incorrect ou réseau trop loin.";
    // on revient sur l'ancien réseau s'il y en avait un
    if (reglages.ssid.length() && reglages.ssid != ssid) reseauConnecter(reglages.ssid, reglages.motDePasse);
  }
  redessiner();
}

static void ouvrirClavier(ButClavier but, const String& titre, const String& valeur, bool motDePasse) {
  butClavier = but;
  vueClavier = VueClavier();
  vueClavier.titre = titre;
  vueClavier.saisie = valeur;
  vueClavier.motDePasse = motDePasse;
  ecran = ECRAN_CLAVIER;
  redessiner();
}

static void validerClavier() {
  String saisie = vueClavier.saisie;
  saisie.trim();
  if (butClavier == CLAVIER_NOM) {
    if (saisie.length()) { reglages.nom = saisie; reglagesSauver(); }
    ecran = ECRAN_ONGLET;
    vueReglages.etat = "Nom enregistré.";
    vueReglages.couleurEtat = C_VERT;
    redessiner();
  } else {
    connecterWifi(ssidChoisi, vueClavier.saisie);   // mot de passe : pas de trim (espaces possibles)
  }
}

static void toucheClavier(int code) {
  if (code == K_MAJ)           vueClavier.majuscules = !vueClavier.majuscules;
  else if (code == K_SYMBOLES) vueClavier.symboles = !vueClavier.symboles;
  else if (code == K_ESPACE)   vueClavier.saisie += ' ';
  else if (code == K_SUPPR) {
    // suppression du dernier caractère UTF-8 complet
    int i = (int)vueClavier.saisie.length() - 1;
    while (i > 0 && ((uint8_t)vueClavier.saisie[i] & 0xC0) == 0x80) i--;
    if (i >= 0) vueClavier.saisie.remove(i);
  } else if (vueClavier.saisie.length() < 63) {
    vueClavier.saisie += (char)code;
  }
  uiDessinerClavier(vueClavier);
}

// ============================================================================
//  Gestion des touches de l'écran (front → backend)
// ============================================================================
static void surTouche(int x, int y) {
  int param;
  IdBouton id = uiBoutonTouche(x, y, param);
  switch (id) {
    case BTN_ONGLET:
      onglet = (Onglet)param;
      ecran = ECRAN_ONGLET;
      if (onglet == ONGLET_COMM) nonLus = 0;
      redessiner();
      break;

    case BTN_PARLER:
      if (onglet == ONGLET_COMM) parlerComm();
      else if (onglet == ONGLET_DEAF) parlerDeaf();
      break;

    case BTN_MODE:
      vueComm.modeTraduction = (param == 0);
      redessiner();
      break;

    case BTN_DEST:
      if (param == 0) destTous = true;
      else if (param - 1 < (int)annuaireListe().size()) { destTous = false; destIp = annuaireListe()[param - 1].ip; }
      redessiner();
      break;

    case BTN_EFFACER:
      vueDeaf.texte = "";
      vueDeaf.etat = "";
      redessiner();
      break;

    case BTN_NOM:
      ouvrirClavier(CLAVIER_NOM, "Nom de cette Tab5", reglages.nom, false);
      break;

    case BTN_LANGUE:
      reglages.maLangue = LANGUES[param].code;
      reglagesSauver();
      vueReglages.etat = String("Langue : ") + LANGUES[param].nomAffiche;
      vueReglages.couleurEtat = C_VERT;
      redessiner();
      break;

    case BTN_WIFI_CHANGER:
    case BTN_WIFI_ACTUALISER:
      rechercherReseaux();
      break;

    case BTN_WIFI_RESEAU:
      if (param < (int)vueWifi.reseaux.size()) {
        ssidChoisi = vueWifi.reseaux[param].ssid;
        if (vueWifi.reseaux[param].protege)
          ouvrirClavier(CLAVIER_MOT_DE_PASSE, "Mot de passe de « " + ssidChoisi + " »", "", true);
        else
          connecterWifi(ssidChoisi, "");
      }
      break;

    case BTN_RETOUR:
      ecran = ECRAN_ONGLET;
      redessiner();
      break;

    case BTN_TOUCHE:          toucheClavier(param); break;
    case BTN_CLAVIER_VOIR:    vueClavier.voir = !vueClavier.voir; uiDessinerClavier(vueClavier); break;
    case BTN_CLAVIER_ANNULER: ecran = (butClavier == CLAVIER_MOT_DE_PASSE) ? ECRAN_LISTE_WIFI : ECRAN_ONGLET; redessiner(); break;
    case BTN_CLAVIER_OK:      validerClavier(); break;
    default: break;
  }
}

// ============================================================================
//  setup / loop
// ============================================================================
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);

  uiDemarrer();
  reglagesCharger();
  bool memoireOk = audioDemarrer();
  reseauDemarrer();

  if (reglages.ssid.length()) {
    uiDessinerAttente("Connexion à « " + reglages.ssid + " »...");
    reseauConnecter(reglages.ssid, reglages.motDePasse);
  }

  if (!reseauConnecte()) {
    onglet = ONGLET_REGLAGES;
    vueReglages.etat = "Bienvenue ! Touchez « Changer de réseau » pour choisir votre Wi-Fi.";
    vueReglages.couleurEtat = C_NUIT;
  } else {
    vueComm.etat = "Prêt. Choisissez un destinataire puis maintenez « Parler ».";
    vueComm.couleurEtat = C_VERT;
  }
  if (!memoireOk) { vueComm.etat = "Mémoire PSRAM indisponible : enregistrement impossible."; vueComm.couleurEtat = C_ROUGE; }
  redessiner();
}

void loop() {
  M5.update();
  auto t = M5.Touch.getDetail();
  if (t.wasPressed()) surTouche(t.x, t.y);

  lireReseau();

  // redessine le bandeau seulement si la connexion, le n° ou le signal ont changé (vérifié chaque seconde)
  static uint32_t derniereVerif = 0;
  static String dernierEtatReseau = "";
  if (millis() - derniereVerif > 1000) {
    derniereVerif = millis();
    String etatReseau = String(reseauConnecte()) + "/" + String(reseauMonNumero()) + "/" + String(reseauNiveauSignal());
    if (etatReseau != dernierEtatReseau) {
      dernierEtatReseau = etatReseau;
      if (ecran == ECRAN_ONGLET) redessiner();
    }
  }
  delay(10);
}
