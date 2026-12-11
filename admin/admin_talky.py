#!/usr/bin/env python3
"""
admin_talky.py – Page web administrateur du réseau Talky-Buddy (à lancer sur un PC).

Le PC doit être connecté au MÊME Wi-Fi que les Tab5.
    python3 admin_talky.py            puis ouvrir http://localhost:8080 dans le navigateur
    python3 admin_talky.py --port 9000
    python3 admin_talky.py --ouvert   (page aussi accessible depuis les autres PC : http://<ip-du-PC>:8080)

Fonctionnement :
  - écoute le port UDP 5005 : les annonces « hi » des Tab5 donnent la liste des tablettes
    (nom, langue, n°, état réellement appliqué : ok / mute / ban) ;
  - toutes les 2 s, envoie aux Tab5 l'état décidé par l'administrateur :
        {"t":"adm","ban":["192.168.1.12"],"mute":["192.168.1.14"]}
    (en diffusion + en direct à chaque Tab5 connue, pour être sûr qu'il arrive) ;
  - sert une page web (port 8080) avec, pour chaque tablette, les boutons Bannir / Mute.
Les décisions sont gardées dans admin_etat.json : elles survivent à un redémarrage du PC.

Uniquement la bibliothèque standard de Python 3 (aucune installation nécessaire).
"""
import argparse
import json
import os
import socket
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

PORT_UDP = 5005                # identique à PORT_UDP dans config.h
PERIODE_ENVOI_S = 2.0          # renvoi de l'état aux Tab5
EXPIRE_S = 10.0                # identique à ANNONCE_EXPIRE_MS : au-delà, la Tab5 est « hors ligne »
FICHIER_ETAT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "admin_etat.json")

verrou = threading.Lock()
tablettes = {}                 # ip -> {"nom", "lang", "etat", "vu"}
bannis = set()                 # ip
muets = set()                  # ip
journal = []                   # derniers évènements (texte)


def noter(texte):
    ligne = time.strftime("%H:%M:%S") + "  " + texte
    print(ligne, flush=True)
    journal.append(ligne)
    del journal[:-50]


def charger_etat():
    global bannis, muets
    try:
        with open(FICHIER_ETAT, encoding="utf-8") as f:
            d = json.load(f)
        bannis = set(d.get("ban", []))
        muets = set(d.get("mute", []))
        for ip, info in d.get("connues", {}).items():
            tablettes[ip] = {"nom": info.get("nom", "?"), "lang": info.get("lang", "?"), "etat": "?", "vu": 0}
    except FileNotFoundError:
        pass
    except (ValueError, OSError) as e:
        print("admin_etat.json illisible, on repart à zéro :", e)


def sauver_etat():
    d = {"ban": sorted(bannis), "mute": sorted(muets),
         "connues": {ip: {"nom": t["nom"], "lang": t["lang"]} for ip, t in tablettes.items()}}
    with open(FICHIER_ETAT, "w", encoding="utf-8") as f:
        json.dump(d, f, ensure_ascii=False, indent=2)


# ---------------------------------------------------------------------------- UDP
def ouvrir_udp():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    s.bind(("", PORT_UDP))
    return s


def mon_ip():
    """Adresse du PC sur le réseau local (aucun paquet n'est réellement envoyé)."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))
        return s.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        s.close()


def boucle_reception(sock):
    while True:
        try:
            donnees, (ip, _) = sock.recvfrom(4096)
            paquet = json.loads(donnees.decode("utf-8"))
        except (ValueError, UnicodeDecodeError):
            continue
        except OSError:
            time.sleep(0.5)
            continue
        type_ = paquet.get("t")
        with verrou:
            if type_ == "hi":
                nouvelle = ip not in tablettes or tablettes[ip]["vu"] == 0
                tablettes[ip] = {"nom": paquet.get("nom", "?"), "lang": paquet.get("lang", "?"),
                                 "etat": paquet.get("etat", "?"), "vu": time.time()}
                if nouvelle:
                    noter(f"Tab5 « {tablettes[ip]['nom']} » ({ip}) connectée")
                    sauver_etat()
            elif type_ == "msg":
                nom = paquet.get("nom", "?")
                bloque = " [IGNORÉ : bannie/muette]" if ip in bannis or ip in muets else ""
                noter(f"Message de « {nom} » ({ip}) : {paquet.get('texte', '')}{bloque}")


def boucle_envoi(sock):
    while True:
        with verrou:
            paquet = json.dumps({"t": "adm", "ban": sorted(bannis), "mute": sorted(muets)}).encode()
            destinations = list(tablettes.keys())
        ip_pc = mon_ip()
        diffusions = {"255.255.255.255", ".".join(ip_pc.split(".")[:3]) + ".255"}
        for dest in list(diffusions) + destinations:
            try:
                sock.sendto(paquet, (dest, PORT_UDP))
            except OSError:
                pass
        time.sleep(PERIODE_ENVOI_S)


# ---------------------------------------------------------------------------- web
PAGE = r"""<!DOCTYPE html>
<html lang="fr"><head><meta charset="utf-8">
<title>Talky-Buddy · Administration</title>
<style>
 body{font-family:system-ui,Segoe UI,Arial,sans-serif;margin:0;background:#EAECEB;color:#111}
 header{background:#123952;color:#fff;padding:16px 32px;display:flex;justify-content:space-between;align-items:center}
 header h1{margin:0;font-size:22px} header span{opacity:.8;font-size:14px}
 main{max-width:1000px;margin:24px auto;padding:0 16px}
 table{width:100%;border-collapse:collapse;background:#fff;border-radius:8px;overflow:hidden;box-shadow:0 1px 3px #0002}
 th,td{padding:12px 14px;text-align:left;border-bottom:1px solid #eee} th{background:#f6f7f7;font-size:13px;color:#666}
 .pastille{display:inline-block;padding:3px 10px;border-radius:12px;font-size:12px;font-weight:600;color:#fff}
 .ok{background:#18A558}.mute{background:#d98a00}.ban{background:#c62828}.off{background:#999}
 button{padding:7px 14px;margin-right:6px;border:0;border-radius:6px;cursor:pointer;font-weight:600;color:#fff}
 .b-ban{background:#c62828}.b-mute{background:#d98a00}.b-ret{background:#666}
 .vide{color:#666;text-align:center;padding:30px}
 h2{font-size:16px;margin-top:32px}
 pre{background:#111;color:#cfc;padding:12px;border-radius:8px;height:220px;overflow:auto;font-size:12px}
 small{color:#666}
</style></head><body>
<header><h1>Talky-Buddy · Administration du réseau</h1><span id="info"></span></header>
<main>
 <table><thead><tr><th>Tablette</th><th>Adresse</th><th>Langue</th><th>Connexion</th><th>État appliqué</th><th>Actions</th></tr></thead>
 <tbody id="liste"><tr><td colspan="6" class="vide">Recherche des Tab5...</td></tr></tbody></table>
 <p><small><b>Bannir</b> : la Tab5 ne peut plus envoyer ni recevoir, et disparaît de la liste des autres.
 <b>Mute</b> : la Tab5 reçoit toujours mais ne peut plus envoyer. « État appliqué » est confirmé par la Tab5 elle-même.</small></p>
 <h2>Journal</h2><pre id="journal"></pre>
</main>
<script>
const libelle = {ok:"Normal", mute:"En sourdine", ban:"Bannie", "?":"Inconnu"};
function esc(t){return String(t).replace(/[&<>"']/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]))}
async function action(ip, a){
  await fetch("/api/action",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({ip:ip,action:a})});
  rafraichir();
}
async function rafraichir(){
  let d; try{ d = await (await fetch("/api/etat")).json(); }catch(e){ document.getElementById("info").textContent="PC administrateur injoignable"; return; }
  document.getElementById("info").textContent = "PC : " + d.ip_pc + "  ·  " + d.tablettes.filter(t=>t.en_ligne).length + " Tab5 en ligne";
  const tb = document.getElementById("liste");
  if(!d.tablettes.length){ tb.innerHTML='<tr><td colspan="6" class="vide">Aucune Tab5 détectée. Le PC est-il sur le même Wi-Fi ? Le pare-feu laisse-t-il passer le port UDP 5005 ?</td></tr>'; }
  else tb.innerHTML = d.tablettes.map(t=>{
    const ip = esc(t.ip);
    const ban = t.banni ? `<button class="b-ret" onclick="action('${ip}','unban')">Réintégrer</button>`
                        : `<button class="b-ban" onclick="action('${ip}','ban')">Bannir</button>`;
    const mute = t.muet ? `<button class="b-ret" onclick="action('${ip}','unmute')">Réactiver le son</button>`
                        : `<button class="b-mute" onclick="action('${ip}','mute')">Mute</button>`;
    const cls = t.en_ligne ? (t.etat in libelle ? t.etat : "off") : "off";
    return `<tr><td><b>${esc(t.nom)}</b></td><td>${ip} (n°${esc(t.ip.split(".")[3])})</td><td>${esc(t.lang).toUpperCase()}</td>
      <td>${t.en_ligne ? "En ligne" : "Hors ligne"}</td>
      <td><span class="pastille ${cls}">${t.en_ligne ? libelle[t.etat]||t.etat : "—"}</span></td>
      <td>${ban}${mute}</td></tr>`;
  }).join("");
  const j = document.getElementById("journal"); const bas = j.scrollTop + j.clientHeight >= j.scrollHeight - 5;
  j.textContent = d.journal.join("\n"); if(bas) j.scrollTop = j.scrollHeight;
}
rafraichir(); setInterval(rafraichir, 1000);
</script></body></html>
"""


class Gestionnaire(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass  # pas de trace à chaque rafraîchissement

    def repondre(self, code, contenu, type_="application/json; charset=utf-8"):
        corps = contenu.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", type_)
        self.send_header("Content-Length", str(len(corps)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(corps)

    def do_GET(self):
        if self.path in ("/", "/index.html"):
            self.repondre(200, PAGE, "text/html; charset=utf-8")
        elif self.path == "/api/etat":
            maintenant = time.time()
            with verrou:
                liste = [{"ip": ip, "nom": t["nom"], "lang": t["lang"], "etat": t["etat"],
                          "en_ligne": maintenant - t["vu"] < EXPIRE_S,
                          "banni": ip in bannis, "muet": ip in muets}
                         for ip, t in tablettes.items()]
                # tablettes bannies/muettes jamais vues (ex. après effacement) : on les montre quand même
                for ip in (bannis | muets) - tablettes.keys():
                    liste.append({"ip": ip, "nom": "?", "lang": "?", "etat": "?", "en_ligne": False,
                                  "banni": ip in bannis, "muet": ip in muets})
                rep = {"ip_pc": mon_ip(), "tablettes": sorted(liste, key=lambda t: tuple(int(x) for x in t["ip"].split("."))),
                       "journal": list(journal)}
            self.repondre(200, json.dumps(rep, ensure_ascii=False))
        else:
            self.repondre(404, '{"erreur":"introuvable"}')

    def do_POST(self):
        if self.path != "/api/action":
            return self.repondre(404, '{"erreur":"introuvable"}')
        try:
            taille = int(self.headers.get("Content-Length", 0))
            d = json.loads(self.rfile.read(taille))
            ip, act = d["ip"], d["action"]
            socket.inet_aton(ip)
        except (ValueError, KeyError, OSError, TypeError):
            return self.repondre(400, '{"erreur":"requête invalide"}')
        with verrou:
            nom = tablettes.get(ip, {}).get("nom", "?")
            if act == "ban":
                bannis.add(ip)
            elif act == "unban":
                bannis.discard(ip)
            elif act == "mute":
                muets.add(ip)
            elif act == "unmute":
                muets.discard(ip)
            else:
                return self.repondre(400, '{"erreur":"action inconnue"}')
            textes = {"ban": "bannie", "unban": "réintégrée", "mute": "mise en sourdine", "unmute": "son réactivé"}
            noter(f"ADMIN : Tab5 « {nom} » ({ip}) {textes[act]}")
            sauver_etat()
        self.repondre(200, '{"ok":true}')


def main():
    parser = argparse.ArgumentParser(description="Page web administrateur Talky-Buddy")
    parser.add_argument("--port", type=int, default=8080, help="port de la page web (défaut 8080)")
    parser.add_argument("--ouvert", action="store_true",
                        help="rendre la page accessible depuis les autres PC du réseau (par défaut : ce PC seulement)")
    args = parser.parse_args()

    charger_etat()
    sock = ouvrir_udp()
    threading.Thread(target=boucle_reception, args=(sock,), daemon=True).start()
    threading.Thread(target=boucle_envoi, args=(sock,), daemon=True).start()

    # Par défaut la page n'est accessible que depuis ce PC : sans mot de passe, il ne faut pas
    # qu'un autre appareil du Wi-Fi puisse bannir les Tab5.
    serveur = ThreadingHTTPServer(("0.0.0.0" if args.ouvert else "127.0.0.1", args.port), Gestionnaire)
    print(f"Administration Talky-Buddy : ouvrir http://localhost:{args.port}  (PC : {mon_ip()})")
    print(f"Écoute des Tab5 sur le port UDP {PORT_UDP}. Ctrl+C pour arrêter.")
    try:
        serveur.serve_forever()
    except KeyboardInterrupt:
        print("\nArrêt.")


if __name__ == "__main__":
    main()
