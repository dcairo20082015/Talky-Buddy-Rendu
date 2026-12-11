# Talky-Buddy v2

## Installation
1. Dézipper : on obtient un dossier `talky_buddy_v2` contenant tous les fichiers `.ino`, `.h` et `.cpp`.
2. **Copier votre `secrets.h`** (celui de la v1, avec `OPENAI_API_KEY`) dans ce dossier.
   Les lignes `WIFI_SSID` / `WIFI_PASSWORD` sont facultatives : le Wi-Fi se choisit maintenant à l'écran.
3. Ouvrir `talky_buddy_v2.ino` **depuis une fenêtre où la carte M5Tab5 est déjà choisie**
   (File → Open), sinon : liste du haut → Select other board and port → M5Tab5 + port USB.
4. Téléverser sur chaque Tab5. **Le même code va sur toutes les Tab5** : plus rien à modifier
   dans le code, chaque tablette se règle depuis son onglet Réglages.

## Premier démarrage (sur chaque Tab5)
1. L'onglet **Réglages** s'ouvre : toucher **Changer de réseau**, choisir le Wi-Fi dans la liste,
   taper le mot de passe sur le clavier, **Valider**.
2. **Modifier** le nom (ex. « Accueil », « Victorina ») et choisir **Ma langue**.
   Tout est mémorisé, même après extinction.

## Utilisation
| Onglet | Utilisation |
|---|---|
| **Trad / Transcription** | Choisir **Traduction** ou **Transcription**, choisir le destinataire (« Toutes les Tab5 » ou une Tab5 de la liste), maintenir **Parler**, parler, relâcher. |
| **Deaf** | La personne malentendante tend sa Tab5 ; l'interlocuteur maintient **Parler** et parle ; le texte s'affiche en grand sur la même Tab5, dans la langue de son propriétaire. |
| **Réglages** | Nom, langue, réseau Wi-Fi. |

- Les autres Tab5 apparaissent **automatiquement** dans la liste « Envoyer à » (en 3 s environ), sous la
  forme `Nom · n°14 · EN` : seul le dernier nombre de l'adresse est affiché.
- Un message reçu pendant qu'on est sur un autre onglet fait apparaître une **pastille rouge**.
- En mode **Traduction**, chaque Tab5 qui reçoit traduit dans **sa** langue : en envoi « à toutes »,
  chacun lit le message dans sa langue.

## Organisation du code
| Fichier | Rôle | Côté |
|---|---|---|
| `config.h` | constantes, couleurs, langues | — |
| `reglages.*` | mémorisation (flash) | backend |
| `reseau.*` | Wi-Fi, recherche de réseaux, UDP | backend |
| `annuaire.*` | découverte des autres Tab5 | backend |
| `messagerie.*` | format des messages | backend |
| `audio.*` | enregistrement micro | backend |
| `ia.*` | transcription + traduction (OpenAI) — seul fichier à changer pour un autre service | backend |
| `admin.*` | consignes de l'administrateur (Tab5 bannies / en sourdine) | backend |
| `ui.*` | dessin des écrans, clavier, zones tactiles | front |
| `talky_buddy_v2.ino` | relie front et backend | contrôleur |

## Page web administrateur (PC)
Permet à un administrateur, depuis un PC, de **bannir** une Tab5 du réseau ou de la mettre en **sourdine (mute)**.

1. Installer Python 3 sur le PC (rien d'autre : bibliothèque standard uniquement).
2. Connecter le PC **au même Wi-Fi que les Tab5**.
3. Lancer : `python3 admin/admin_talky.py` (Mac/Linux ; `python` ou `py` sous Windows) puis ouvrir **http://localhost:8080**.
   Sous Windows, accepter la demande du pare-feu (réseau privé) : il doit laisser passer le **port UDP 5005**.
4. Les Tab5 apparaissent en 3 s environ. Boutons **Bannir / Réintégrer** et **Mute / Réactiver le son**.

| Action | Sur la Tab5 visée | Sur les autres Tab5 |
|---|---|---|
| **Bannir** | bandeau « BANNIE », ne peut plus envoyer, ignore les messages reçus | la retirent de « Envoyer à » et ignorent ses paquets |
| **Mute** | bandeau « MUET », ne peut plus envoyer, reçoit toujours | ignorent ses messages |

Principe : le PC écoute les annonces `hi` des Tab5 (qui contiennent maintenant leur état `ok`/`mute`/`ban`)
et renvoie toutes les 2 s le paquet `{"t":"adm","ban":[...],"mute":[...]}` (IP des Tab5 concernées),
en diffusion et en direct à chaque Tab5. Une Tab5 qui redémarre récupère donc l'état en 2 s au plus.
La colonne « État appliqué » de la page est la confirmation renvoyée par la Tab5 elle-même.
Les décisions sont gardées dans `admin/admin_etat.json` (redémarrage du PC sans perte).
Par défaut la page n'est accessible que depuis le PC lui-même (`--ouvert` pour l'ouvrir au réseau).

**Limites (perspectives cybersécurité)** : les Tab5 sont identifiées par leur adresse IP et le paquet `adm`
n'est ni chiffré ni signé ; un appareil malveillant du même Wi-Fi pourrait l'imiter ou changer d'IP.
À prévoir : authentification (clé partagée + signature HMAC des consignes) et chiffrement des messages.

## Tests à faire (et à noter dans le dossier de vérification)
1. Choisir un Wi-Fi, éteindre, rallumer → reconnexion automatique.
2. Deux Tab5 sur le même Wi-Fi → chacune voit l'autre dans « Envoyer à » en moins de 5 s.
3. Éteindre une Tab5 → elle disparaît de la liste de l'autre en environ 10 s.
4. Envoi à une Tab5 précise → seule celle-ci reçoit. Envoi à « Toutes » → toutes reçoivent.
5. Tab5 A en Français, Tab5 B en English, mode Traduction → B lit en anglais.
6. Même test en mode Transcription → B lit le texte original.
7. Onglet Deaf → le texte s'affiche sur la même Tab5, rien n'est envoyé aux autres.
8. Noter la durée affichée (« Envoyé (x,x s) ») → mesure de latence pour REQ-07.
9. Page admin : les Tab5 allumées apparaissent avec l'état « Normal » en moins de 5 s.
10. Bannir la Tab5 A → bandeau « BANNIE » sur A, A disparaît de la liste de B, A ne peut plus envoyer,
    les messages de B ne s'affichent plus sur A. Réintégrer → tout revient en moins de 5 s.
11. Mute sur A → A ne peut plus envoyer (message rouge), mais reçoit toujours les messages de B.
12. Bannir A, redémarrer A → A est de nouveau bannie dès sa reconnexion.

## Limites connues
- 5 destinataires visibles à l'écran au maximum (« Toutes » + 4 Tab5).
- Un partage de connexion d'iPhone peut bloquer les échanges entre appareils : si les Tab5
  ne se voient pas, utiliser un autre point d'accès (box, routeur, partage Android).
- La traduction et la transcription nécessitent internet et du crédit sur le compte OpenAI.
