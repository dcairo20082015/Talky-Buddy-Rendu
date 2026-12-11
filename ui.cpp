// ui.cpp – FRONT : écrans Talky-Buddy (1280 × 720, paysage)
#include "ui.h"
#include "config.h"
#include <M5Unified.h>

#define D M5.Display

// ================================================================== zones tactiles
struct Zone { int x, y, w, h; IdBouton id; int param; };
static std::vector<Zone> zones;
static Zone zoneParler = {0, 0, 0, 0, BTN_AUCUN, 0};

static void ajouterZone(int x, int y, int w, int h, IdBouton id, int param = 0) {
  zones.push_back({x, y, w, h, id, param});
}

IdBouton uiBoutonTouche(int x, int y, int& param) {
  for (auto it = zones.rbegin(); it != zones.rend(); ++it) {     // les derniers dessinés sont au-dessus
    if (x >= it->x && x < it->x + it->w && y >= it->y && y < it->y + it->h) {
      param = it->param;
      return it->id;
    }
  }
  param = 0;
  return BTN_AUCUN;
}

// ================================================================== état du bandeau
static String statutBandeau = "";
static int    barresBandeau = 0;

void uiDefinirStatut(const String& statut, int barresWifi) {
  statutBandeau = statut;
  barresBandeau = barresWifi;
}

void uiDemarrer() {
  D.setRotation(1);                 // paysage (mettre 3 si l'écran est à l'envers)
  D.fillScreen(C_BLANC);
}

// ================================================================== primitives
static const int HAUT_BANDEAU = 80;

// Texte UTF-8 avec retour à la ligne par mots (et coupe les mots trop longs, ex. chinois).
static void texteMultiLigne(const String& txt, int x, int y, int w, int h, uint16_t couleur,
                            const lgfx::IFont* police, float taille = 1.0f) {
  D.setFont(police);
  D.setTextSize(taille);
  D.setTextColor(couleur);
  D.setTextDatum(top_left);
  const int hl = D.fontHeight() + 6;
  int yy = y;
  String ligne = "";

  auto emettre = [&](const String& l) -> bool {
    if (yy + hl > y + h) return false;
    D.drawString(l, x, yy);
    yy += hl;
    return true;
  };

  size_t i = 0;
  while (i <= txt.length()) {
    // lecture d'un mot
    size_t j = i;
    while (j < txt.length() && txt[j] != ' ' && txt[j] != '\n') j++;
    String mot = txt.substring(i, j);
    String essai = ligne.length() ? ligne + " " + mot : mot;

    if (D.textWidth(essai) <= w) {
      ligne = essai;
    } else {
      if (ligne.length() && !emettre(ligne)) break;
      ligne = "";
      // mot plus large que la zone : on le coupe caractère par caractère (UTF-8)
      while (D.textWidth(mot) > w) {
        size_t k = 0, dernierOk = 0;
        while (k < mot.length()) {
          size_t suivant = k + 1;
          while (suivant < mot.length() && ((uint8_t)mot[suivant] & 0xC0) == 0x80) suivant++;
          if (D.textWidth(mot.substring(0, suivant)) > w) break;
          dernierOk = suivant;
          k = suivant;
        }
        if (dernierOk == 0) dernierOk = 1;
        if (!emettre(mot.substring(0, dernierOk))) { D.setTextSize(1.0f); return; }
        mot = mot.substring(dernierOk);
      }
      ligne = mot;
    }
    if (j < txt.length() && txt[j] == '\n') {
      if (!emettre(ligne)) break;
      ligne = "";
    }
    i = j + 1;
  }
  if (ligne.length()) emettre(ligne);
  D.setTextSize(1.0f);
}

static void bouton(int x, int y, int w, int h, const String& libelle, uint16_t fond, uint16_t texte,
                   IdBouton id, int param = 0, const lgfx::IFont* police = &fonts::efontCN_24_b,
                   int bordure = -1) {
  D.fillRoundRect(x, y, w, h, 14, fond);
  if (bordure >= 0) D.drawRoundRect(x, y, w, h, 14, (uint16_t)bordure);
  D.setFont(police);
  D.setTextSize(1.0f);
  D.setTextColor(texte);
  D.setTextDatum(middle_center);
  D.drawString(libelle, x + w / 2, y + h / 2);
  if (id != BTN_AUCUN) ajouterZone(x, y, w, h, id, param);
}

static void etiquette(const String& txt, int x, int y, uint16_t couleur = C_GRIS) {
  D.setFont(&fonts::efontCN_16);
  D.setTextSize(1.0f);
  D.setTextColor(couleur);
  D.setTextDatum(top_left);
  D.drawString(txt, x, y);
}

static void barresSignal(int x, int y, int niveau, uint16_t allume, uint16_t eteint) {
  for (int b = 0; b < 4; b++) {
    int hb = 6 + b * 6;
    D.fillRect(x + b * 9, y + 24 - hb, 6, hb, b < niveau ? allume : eteint);
  }
}

static void boutonParler(int x, int y, int w, int h) {
  zoneParler = {x, y, w, h, BTN_PARLER, 0};
  bouton(x, y, w, h, "Maintenir pour parler", C_VERT, C_BLANC, BTN_PARLER);
}

void uiProgressionParler(float secondes) {
  char buf[48];
  snprintf(buf, sizeof(buf), "Relâcher pour envoyer  %.1f s", secondes);
  D.startWrite();
  bouton(zoneParler.x, zoneParler.y, zoneParler.w, zoneParler.h, buf, C_ROUGE, C_BLANC, BTN_AUCUN);
  D.endWrite();
}

// ================================================================== bandeau + onglets
static void bandeau(Onglet actif, int nonLus) {
  const int W = D.width();
  D.fillRect(0, 0, W, HAUT_BANDEAU, C_NUIT);
  struct { const char* nom; int w; Onglet o; } ongs[] = {
    {"Trad / Transcription", 310, ONGLET_COMM},
    {"Deaf",                 170, ONGLET_DEAF},
    {"Réglages",             200, ONGLET_REGLAGES},
  };
  int x = 0;
  for (auto& o : ongs) {
    bool sel = (o.o == actif);
    D.fillRect(x, 0, o.w, HAUT_BANDEAU, sel ? C_BLANC : C_NUIT);
    if (!sel) D.drawFastVLine(x + o.w - 1, 16, HAUT_BANDEAU - 32, C_GRIS);
    D.setFont(&fonts::efontCN_24_b);
    D.setTextSize(1.0f);
    D.setTextColor(sel ? C_NUIT : C_BLANC);
    D.setTextDatum(middle_center);
    D.drawString(o.nom, x + o.w / 2, HAUT_BANDEAU / 2);
    if (o.o == ONGLET_COMM && nonLus > 0 && !sel) {        // pastille « nouveaux messages »
      D.fillCircle(x + o.w - 22, 20, 13, C_ROUGE);
      D.setFont(&fonts::efontCN_16);
      D.setTextColor(C_BLANC);
      D.drawString(String(nonLus), x + o.w - 22, 20);
    }
    ajouterZone(x, 0, o.w, HAUT_BANDEAU, BTN_ONGLET, o.o);
    x += o.w;
  }
  // statut à droite : nom, n°, signal Wi-Fi
  D.setFont(&fonts::efontCN_16);
  D.setTextColor(C_BLANC);
  D.setTextDatum(middle_right);
  D.drawString(statutBandeau, W - 70, HAUT_BANDEAU / 2);
  barresSignal(W - 56, HAUT_BANDEAU / 2 - 14, barresBandeau, C_VERT, C_GRIS);
}

static void debutEcran(Onglet actif, int nonLus) {
  zones.clear();
  D.startWrite();
  D.fillScreen(C_BLANC);
  bandeau(actif, nonLus);
}

// ================================================================== onglet Trad / Transcription
void uiDessinerComm(const VueComm& v, int nonLus) {
  debutEcran(ONGLET_COMM, nonLus);
  const int W = D.width();
  const int XG = 24, WG = 836;            // colonne de gauche
  const int XD = 884, WD = W - XD - 24;   // colonne de droite

  // --- message reçu
  etiquette(v.recuDe.length() ? "Message reçu de " + v.recuDe : String("Message reçu"), XG + 8, 92);
  D.fillRoundRect(XG, 116, WG, 330, 18, C_PERLE);
  D.drawRoundRect(XG, 116, WG, 330, 18, C_VERT);
  texteMultiLigne(v.recuTexte, XG + 24, 136, WG - 48, 296, C_NOIR, &fonts::efontCN_24_b, 1.5f);

  // --- mon dernier envoi
  etiquette("Vous avez dit :", XG + 8, 462);
  texteMultiLigne(v.monTexte, XG + 8, 486, WG - 16, 62, C_NOIR, &fonts::efontCN_24);
  etiquette(v.envoyeA.length() ? "Envoyé à : " + v.envoyeA : String(""), XG + 8, 556);
  texteMultiLigne(v.etat, XG + 8, 600, WG - 16, 100, v.couleurEtat, &fonts::efontCN_24_b);

  // --- choix du mode
  etiquette("Mode", XD, 92);
  int wm = (WD - 10) / 2;
  bouton(XD, 116, wm, 60, "Traduction", v.modeTraduction ? C_NUIT : C_PERLE,
         v.modeTraduction ? C_BLANC : C_NUIT, BTN_MODE, 0);
  bouton(XD + wm + 10, 116, wm, 60, "Transcription", !v.modeTraduction ? C_NUIT : C_PERLE,
         !v.modeTraduction ? C_BLANC : C_NUIT, BTN_MODE, 1);

  // --- choix du destinataire
  etiquette("Envoyer à", XD, 194);
  int y = 218;
  for (size_t i = 0; i < v.destinations.size() && i < 5; i++) {
    bool sel = ((int)i == v.destSelection);
    bouton(XD, y, WD, 56, v.destinations[i], sel ? C_VERT : C_BLANC, sel ? C_BLANC : C_NOIR,
           BTN_DEST, (int)i, &fonts::efontCN_24, sel ? C_VERT : C_GRIS);
    y += 64;
  }
  if (v.destinations.size() <= 1) {
    etiquette("Aucune autre Tab5 détectée sur ce Wi-Fi", XD + 6, y + 4);
  }

  boutonParler(XD, 560, WD, 136);
  D.endWrite();
}

// ================================================================== onglet Deaf
void uiDessinerDeaf(const VueDeaf& v, int nonLus) {
  debutEcran(ONGLET_DEAF, nonLus);
  const int W = D.width();
  etiquette("Votre interlocuteur parle dans cette Tab5 : le texte s'affiche ici en " + v.nomLangue + ".", 32, 92);
  D.fillRoundRect(24, 116, W - 48, 424, 18, C_PERLE);
  D.drawRoundRect(24, 116, W - 48, 424, 18, C_VERT);
  texteMultiLigne(v.texte.length() ? v.texte : String("..."), 52, 140, W - 104, 380, C_NOIR,
                  &fonts::efontCN_24_b, 2.0f);

  bouton(24, 580, 240, 116, "Effacer", C_PERLE, C_NUIT, BTN_EFFACER);
  texteMultiLigne(v.etat, 290, 600, 570, 100, v.couleurEtat, &fonts::efontCN_24_b);
  boutonParler(884, 560, W - 884 - 24, 136);
  D.endWrite();
}

// ================================================================== onglet Réglages
void uiDessinerReglages(const VueReglages& v, int nonLus) {
  debutEcran(ONGLET_REGLAGES, nonLus);
  const int W = D.width();

  // --- nom
  etiquette("Nom de cette Tab5 (visible par les autres)", 40, 100);
  D.setFont(&fonts::efontCN_24_b);
  D.setTextSize(1.25f);
  D.setTextColor(C_NOIR);
  D.setTextDatum(middle_left);
  D.drawString(v.nom, 40, 150);
  D.setTextSize(1.0f);
  bouton(W - 280, 120, 240, 60, "Modifier", C_NUIT, C_BLANC, BTN_NOM);

  // --- langue
  etiquette("Ma langue (les messages reçus s'affichent dans cette langue)", 40, 210);
  int wl = (W - 80 - (NB_LANGUES - 1) * 10) / NB_LANGUES;
  for (int i = 0; i < NB_LANGUES; i++) {
    bool sel = (v.langueCode == LANGUES[i].code);
    bouton(40 + i * (wl + 10), 236, wl, 64, LANGUES[i].nomAffiche, sel ? C_VERT : C_PERLE,
           sel ? C_BLANC : C_NOIR, BTN_LANGUE, i);
  }

  // --- Wi-Fi
  etiquette("Réseau Wi-Fi", 40, 336);
  D.setFont(&fonts::efontCN_24_b);
  D.setTextColor(C_NOIR);
  D.setTextDatum(middle_left);
  D.drawString(v.wifi, 40, 384);
  if (v.monNumero > 0) {
    etiquette("Les autres Tab5 voient cette tablette sous le n°" + String(v.monNumero) + ".", 40, 412, C_GRIS);
  }
  bouton(W - 360, 354, 320, 64, "Changer de réseau", C_NUIT, C_BLANC, BTN_WIFI_CHANGER);

  texteMultiLigne(v.etat, 40, 470, W - 80, 120, v.couleurEtat, &fonts::efontCN_24_b);
  etiquette("Talky-Buddy v" TB_VERSION, 40, 680, C_GRIS);
  D.endWrite();
}

// ================================================================== liste des réseaux Wi-Fi
void uiDessinerListeWifi(const VueListeWifi& v, int nonLus) {
  debutEcran(ONGLET_REGLAGES, nonLus);
  const int W = D.width();
  D.setFont(&fonts::efontCN_24_b);
  D.setTextColor(C_NOIR);
  D.setTextDatum(middle_left);
  D.drawString("Choisissez un réseau Wi-Fi", 40, 120);
  bouton(W - 500, 92, 220, 60, "Actualiser", C_PERLE, C_NUIT, BTN_WIFI_ACTUALISER);
  bouton(W - 260, 92, 220, 60, "Retour", C_NUIT, C_BLANC, BTN_RETOUR);

  int y = 170;
  for (size_t i = 0; i < v.reseaux.size() && i < 7; i++) {
    const auto& r = v.reseaux[i];
    D.fillRoundRect(40, y, W - 80, 64, 12, C_PERLE);
    ajouterZone(40, y, W - 80, 64, BTN_WIFI_RESEAU, (int)i);
    D.setFont(&fonts::efontCN_24_b);
    D.setTextColor(C_NOIR);
    D.setTextDatum(middle_left);
    D.drawString(r.ssid, 64, y + 32);
    D.setFont(&fonts::efontCN_16);
    D.setTextColor(C_GRIS);
    D.setTextDatum(middle_right);
    D.drawString(r.protege ? "Protégé" : "Ouvert", W - 120, y + 32);
    int niveau = r.rssi >= -55 ? 4 : r.rssi >= -65 ? 3 : r.rssi >= -75 ? 2 : r.rssi >= -85 ? 1 : 0;
    barresSignal(W - 100, y + 18, niveau, C_VERT, C_BLANC);
    y += 74;
  }
  if (v.reseaux.empty() && v.etat.length() == 0) etiquette("Aucun réseau trouvé.", 40, 180);
  texteMultiLigne(v.etat, 40, y + 6, W - 80, 60, C_ROUGE, &fonts::efontCN_24_b);
  D.endWrite();
}

// ================================================================== clavier tactile (AZERTY)
static const char* CLAVIER_LETTRES[4]  = {"1234567890", "azertyuiop", "qsdfghjklm", "wxcvbn,.-_"};
static const char* CLAVIER_SYMBOLES[4] = {"1234567890", "!@#$%&*()?", "+=/:;'\"[]~", "<>{}|^`\\,."};

void uiDessinerClavier(const VueClavier& v) {
  zones.clear();
  D.startWrite();
  D.fillScreen(C_BLANC);
  const int W = D.width();

  // titre + champ de saisie
  D.fillRect(0, 0, W, HAUT_BANDEAU, C_NUIT);
  D.setFont(&fonts::efontCN_24_b);
  D.setTextColor(C_BLANC);
  D.setTextDatum(middle_left);
  D.drawString(v.titre, 24, HAUT_BANDEAU / 2);

  D.fillRoundRect(24, 100, W - 48 - (v.motDePasse ? 190 : 0), 76, 14, C_PERLE);
  D.drawRoundRect(24, 100, W - 48 - (v.motDePasse ? 190 : 0), 76, 14, C_VERT);
  String affiche = v.saisie;
  if (v.motDePasse && !v.voir) { affiche = ""; for (size_t i = 0; i < v.saisie.length(); i++) affiche += "*"; }
  D.setFont(&fonts::efontCN_24_b);
  D.setTextSize(1.25f);
  D.setTextColor(C_NOIR);
  D.setTextDatum(middle_left);
  D.drawString(affiche + "|", 48, 138);
  D.setTextSize(1.0f);
  if (v.motDePasse) bouton(W - 204, 100, 180, 76, v.voir ? "Masquer" : "Afficher", C_PERLE, C_NUIT, BTN_CLAVIER_VOIR);

  // touches
  const char** rangees = v.symboles ? CLAVIER_SYMBOLES : CLAVIER_LETTRES;
  const int kw = 110, kh = 80, gap = 8;
  const int x0 = (W - (10 * kw + 9 * gap)) / 2;
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 10; c++) {
      char ch = rangees[r][c];
      if (v.majuscules && ch >= 'a' && ch <= 'z') ch = ch - 'a' + 'A';
      char lib[2] = {ch, 0};
      bouton(x0 + c * (kw + gap), 196 + r * (kh + gap), kw, kh, lib, C_PERLE, C_NOIR, BTN_TOUCHE, (int)(uint8_t)ch);
    }
  }
  // rangée du bas : Maj | 123 | Espace | Suppr | Annuler | OK
  int y = 196 + 4 * (kh + gap);
  int x = x0;
  struct { const char* lib; int w; IdBouton id; int p; uint16_t fond; uint16_t txt; } bas[] = {
    {v.majuscules ? "MAJ" : "Maj", 150, BTN_TOUCHE, K_MAJ, (uint16_t)(v.majuscules ? C_NUIT : C_PERLE), (uint16_t)(v.majuscules ? C_BLANC : C_NOIR)},
    {v.symboles ? "abc" : "123",   150, BTN_TOUCHE, K_SYMBOLES, C_PERLE, C_NOIR},
    {"Espace",                     330, BTN_TOUCHE, K_ESPACE, C_PERLE, C_NOIR},
    {"Effacer",                    150, BTN_TOUCHE, K_SUPPR, C_PERLE, C_NOIR},
    {"Annuler",                    180, BTN_CLAVIER_ANNULER, 0, C_PERLE, C_ROUGE},
    {"Valider",                    180, BTN_CLAVIER_OK, 0, C_VERT, C_BLANC},
  };
  for (auto& b : bas) {
    bouton(x, y, b.w, kh, b.lib, b.fond, b.txt, b.id, b.p);
    x += b.w + gap;
  }
  D.endWrite();
}

// ================================================================== écran d'attente
void uiDessinerAttente(const String& message) {
  zones.clear();
  D.startWrite();
  D.fillScreen(C_BLANC);
  D.fillRect(0, 0, D.width(), HAUT_BANDEAU, C_NUIT);
  D.setFont(&fonts::efontCN_24_b);
  D.setTextColor(C_BLANC);
  D.setTextDatum(middle_left);
  D.drawString("Talky-Buddy", 24, HAUT_BANDEAU / 2);
  D.setTextColor(C_NUIT);
  D.setTextDatum(middle_center);
  D.setTextSize(1.25f);
  D.drawString(message, D.width() / 2, D.height() / 2);
  D.setTextSize(1.0f);
  D.endWrite();
}
