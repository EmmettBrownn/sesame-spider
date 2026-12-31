# Programme du robot

[English](README.md) · **Français**

| Programme | Rôle |
| --- | --- |
| `test-modules` | Vérifier l'Atom, l'écran, la carte servos et les servos un par un, avant le montage |
| `sesame-spider` | Le robot complet |

## Réglages Arduino

Installe les cartes **esp32** d'Espressif (programme fabriqué avec la 3.3.13) et les bibliothèques **M5Unified** (0.3.2 ou plus récente), **Adafruit SSD1306** et **Adafruit GFX**.

| Menu Outils | Valeur |
| --- | --- |
| Board | ESP32S3 Dev Module |
| USB CDC On Boot | Enabled |
| Flash Size | 8MB (64Mb) |
| Partition Scheme | 8M with spiffs (3MB APP/1.5MB SPIFFS) |
| PSRAM | OPI PSRAM |
| Erase All Flash Before Sketch Upload | Disabled, pour garder le réglage des pattes |

**Avant l'envoi :** éteins le robot, débranche la batterie, puis branche l'USB.

**Premier envoi refusé ?** Tiens le bouton du côté de l'Atom environ 3 secondes, jusqu'à la lumière verte, puis recommence.

**Écran noir et carte qui redémarre en boucle ?** Si le Serial Monitor affiche `exceeds flash chip size 0x400000`, Flash Size était sur 4MB. Remets-le sur 8MB et renvoie le programme. Revérifie tout le tableau après avoir choisi le port, juste avant l'envoi.

## Tester les modules

Avec `test-modules`, ouvre le Serial Monitor et tape `etat`, `bip`, `micro` (enregistre et rejoue), `demo` (bouge les servos), `90` (envoie tous les servos à 90 degrés) ou `stop`.

## Premier démarrage

1. Le robot crée un Wi-Fi nommé **Sesame**. Son code aléatoire de 10 caractères défile sur l'écran.
2. Rejoins-le, puis ouvre `http://192.168.4.1`. Le nom est `sesame`, le mot de passe est ce même code.
3. Dans « Réglages », connecte-le au Wi-Fi de la maison. Le robot est alors à l'adresse `http://sesame-robot.local`.
4. Une patte un peu de travers ? Ouvre « Pattes, servos et Wi-Fi », mets le robot en Stand et corrige avec + et −.

## Bon à savoir

- **Impulsions des servos :** 500 à 2500 µs, pour des Miuzei MF90. Pour d'autres servos, change `MIN_US` et `MAX_US` dans `servo-unit.h`.
- **Les mouvements sont réglés pour ce corps.** Sur le corps d'origine, essaie-les d'abord robot soulevé.
- **La page web est fabriquée.** `page-sesame.h` vient de `android-app` et de `web`, avec `python tools/build-robot-page.py`. Ne la modifie pas à la main.
