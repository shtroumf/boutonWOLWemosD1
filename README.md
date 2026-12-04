# Bouton WOL — Wemos D1 mini

À chaque boot (mise sous tension ou appui sur `RST`), le D1 mini :

1. se connecte au WiFi `yourwifi` (WPA2, **2,4 GHz**),
2. envoie plusieurs **magic packets Wake-on-LAN** à `AA:BB:CC:DD:EE:FF`,
3. coupe le WiFi et passe en **sommeil profond infini**.

Appuyer sur `RST` = réveiller la puce = renvoyer un paquet = allumer le PC.

---

## 1. Matériel

- Wemos D1 mini (ESP8266).
- Chargeur USB 5 V **toujours alimenté** (pas le port USB du PC : sinon plus
  d'alimentation quand le PC est éteint).
- Pas de câblage nécessaire. **Ne pas** souder de cavalier `D0 → RST` : le
  réveil se fait uniquement par le bouton, et `ESP.deepSleep(0)` dort sans
  limite.

> Éviter les power banks qui coupent leur sortie quand le courant consommé
> devient trop faible : en veille, la carte ne consomme que quelques mA.

## 2. Prérequis côté PC (Ethernet)

À vérifier une seule fois :

- [ ] Le PC est relié en **Ethernet** au même routeur / même sous-réseau que le
      WiFi `yourwifi` (pas de VLAN invité ni d'isolation client).
- [ ] BIOS/UEFI : Wake-on-LAN / « Power On By PCI-E » activé, ErP désactivé.
- [ ] Gestionnaire de périphériques → carte réseau → **Gestion de
      l'alimentation** : « Autoriser ce périphérique à réveiller l'ordinateur »
      + « Seul un paquet magique… ».
- [ ] Carte réseau → **Avancé** : « Wake on Magic Packet » activé,
      « Shutdown Wake-On-Lan » activé si présent.
- [ ] Windows : **désactiver le démarrage rapide** (Panneau de configuration →
      Alimentation). Sinon l'arrêt est hybride et le réveil depuis S5 échoue.
- [ ] L'adresse MAC utilisée est celle de la carte **Ethernet** (celle qui reste
      alimentée PC éteint), pas celle du WiFi.

## 3. Installation Arduino IDE

1. Ouvrir Arduino IDE 2.
2. **File → Preferences → Additional boards manager URLs** :
   ```
   https://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
3. **Boards Manager** → rechercher `esp8266` → installer
   *ESP8266 Community* (dernière version).
4. Sélectionner la carte **LOLIN(WEMOS) D1 R2 & mini**.
5. Brancher la carte, sélectionner le port COM.

## 4. Compilation / upload

1. Ouvrir `boutonWOLWemosD1.ino` (le dossier et le fichier portent le même nom,
   requis par Arduino IDE).
2. Cliquer sur **Upload**.
3. Si la carte est déjà endormie et que l'upload échoue : maintenir `RST`
   pendant le début de l'upload, ou débrancher/rebrancher puis uploader.

## 5. Utilisation

- Brancher la carte sur son chargeur : elle envoie un paquet puis s'endort.
- Appuyer sur `RST` : le PC s'allume.
- Ouvrir le moniteur série à **115200 bauds** pour voir le détail (uniquement
  pendant les quelques secondes qui suivent un reset).

### Signification de la LED

| LED | Signification |
| --- | --- |
| 3 clignotements rapides | WiFi OK, magic packet envoyé |
| 5 clignotements lents | Échec de connexion WiFi, aucun paquet envoyé |
| Aucun clignotement | Problème d'alimentation / carte non flashée |

En cas d'échec WiFi, la carte s'endort quand même : appuyer sur `RST` pour
réessayer.

## 6. Dépannage

| Symptôme | Piste |
| --- | --- |
| 5 clignotements lents | SSID en 5 GHz, portée insuffisante, mot de passe, réseau masqué |
| 3 clignotements mais PC éteint | WOL BIOS/NIC, démarrage rapide Windows, PC en WiFi |
| Le paquet part mais rien ne se passe | Port 9 bloqué → tester le port 7 ; routeur avec isolation client |
| Marche une fois puis plus | Routeur qui change de sous-réseau, ou carte réseau PC non alimentée en veille |
| Upload impossible | Appuyer sur `RST` au moment de l'upload |

Pour isoler le problème : tester d'abord avec une application WOL depuis un
autre appareil du même réseau. Si ça ne réveille pas le PC, le souci est côté
PC/BIOS, pas côté D1 mini.

## 7. Personnalisation

En tête du `.ino` :

```cpp
static const char*    WIFI_SSID = "yourwifi";
static const char*    WIFI_PASS = "yourpassword";
static const uint8_t  TARGET_MAC[6] = { 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF };
static const uint16_t WOL_PORTS[] = { 9, 7 };
static const uint8_t  REPEAT = 3;
static const uint32_t WIFI_TIMEOUT_MS = 20000;
```

- Augmenter `REPEAT` si le réveil est aléatoire.
- Réduire `WIFI_TIMEOUT_MS` pour un appui plus « instantané » (l'échec est plus
  rapide, mais moins tolérant).
- Pour rendre le port 9 seul : `WOL_PORTS[] = { 9 };`.

## 8. Sécurité

Le mot de passe WiFi est en clair dans le sketch. Ne pas publier ce dossier tel
quel (dépôt public, partage, capture d'écran). En cas de fuite, changer le mot
de passe du réseau `yourwifi`.
