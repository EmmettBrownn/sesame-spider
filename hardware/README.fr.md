# Matériel

[English](README.md) · **Français**

## Liste des pièces

| Pièce | Nombre | Notes |
| --- | --- | --- |
| M5Stack Atom EchoS3R / VoiceS3R (C126-ECHO) | 1 | Cerveau, micro, haut-parleur, Wi-Fi |
| M5Stack Unit 8Servos (U165) | 1 | Son câble Grove et son bornier sont fournis |
| Convertisseur 5 V 8 A, DFRobot DFR0753 | 1 | Entrée 6 à 14 V. Le support est fait pour sa taille exacte |
| Servo type MG90, 180 degrés | 8 | Ici, des Miuzei MF90. Il faut la version 180 degrés |
| Écran OLED 0,96 pouce SSD1306 I2C, 128 x 64 | 1 | Broches dans l'ordre GND, VCC, SCL, SDA |
| Interrupteur à bascule KCD1 | 1 |  |
| Batterie Bambu Lab 14500, 7,4 V 800 mAh, et son chargeur | 1 |  |
| Câble XH2.54 qui va sur la prise de la batterie | 1 | Ne coupe jamais la prise de la batterie |
| Fils Dupont mâle-femelle, 10 cm | 4 | De l'écran à l'Atom |
| Vis autotaraudeuses M2 x 6 mm | environ 40 | 4 en M2 x 8 sont préférables pour les brides du couvercle |
| Petites vis des sachets de servos, ou M2,5 x 5 | 8 | Centre des axes de servos |
| Colle cyanoacrylate, fil fin, gaine thermorétractable |  |  |

Le corps est fait pour ces pièces exactes. Une autre carte, un autre convertisseur ou une autre batterie demande de modifier la source 3D.

## Branchements

```
batterie (7,4 V) -> prise -> interrupteur -> VIN du convertisseur
batterie (-)     -> prise ----------------> GND du convertisseur
VOUT du convertisseur (5 V) -> carte servos, entrée 5 V du bornier
GND du convertisseur        -> carte servos, GND du bornier
carte servos --- câble Grove --- Atom
écran --- 4 fils Dupont --- Atom, prises du dessous
```

La carte servos alimente l'Atom par le câble Grove. Le bornier a aussi une entrée 9 à 24 V : **laisse-la vide, et n'y mets jamais les 7,4 V, pas plus que sur l'entrée 5 V.**

**Soudures :** VIN, VOUT et deux GND sur le convertisseur, plus le fil rouge entre la prise de la batterie et l'interrupteur. Mesure bien 5 V à la sortie du convertisseur **avant** de brancher la carte servos.

| Écran | Atom | |
| --- | --- | --- |
| VCC | 3V3 | rangée de 5, trou 1 |
| SDA | G5 | rangée de 5, trou 2 |
| SCL | G6 | rangée de 5, trou 3 |
| GND | GND | rangée de 4, dernier trou |

Compte les trous depuis le côté **opposé** à la prise USB. Les noms de l'étiquette ne sont pas en face des trous. Le trou voisin de GND est le 5 V : rien ne s'y branche.

**Servos sur la carte,** fil marron du côté G :

| CH0 | CH1 | CH2 | CH3 | CH4 | CH5 | CH6 | CH7 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| R1 | R2 | L1 | L2 | R4 | R3 | L3 | L4 |

L est la gauche du robot, R sa droite, vu de derrière. 1 est une épaule avant, 2 une épaule arrière, 3 un pied avant, 4 un pied arrière.

## Impression

PLA, remplissage 15 % en nid d'abeille, sans bordure. Imprimé sur une Bambu Lab P1S. Le nom des fichiers donne la couleur utilisée ici. Pour le couvercle, active « Évitez de traverser les périmètres » : il y aura moins de fils de plastique.

| Fichier | Pièce | Couche (mm) | Parois | Supports |
| --- | --- | --- | --- | --- |
| `body-shell_black.stl` | Coque, avec 3 blocs de soutien intégrés | 0.20 | 3 | Aucun. Retire les 3 blocs du logement de la batterie à la pince |
| `cover_white.stl` | Couvercle | 0.16 | 3 | Arborescents, sur plateau uniquement, seuil 30 |
| `battery-hatch_white.stl` | Trappe de batterie | 0.20 | 3 | Aucun |
| `cover-clamps-x2_white.stl` | 2 brides du couvercle | 0.20 | 6 | Aucun |
| `atom-bridge_black.stl` | Pont de l'Atom | 0.20 | 3 | Aucun |
| `converter-cradle_black.stl` | Support du convertisseur | 0.20 | 3 | Aucun |
| `servo-board-clamp.stl` | Bride de la carte servos | 0.20 | 3 | Aucun |
| `eyes-and-spots_black.stl` | 4 yeux, 8 taches | 0.12 | 3 | Aucun |
| `fangs_white.stl` | 2 crocs | 0.12 | 4 | Aucun |
| `L1..L4, R1..R4 -v117.stl` | 8 pièces de pattes, projet d'origine | voir l'original | voir l'original | [Guide d'origine](https://github.com/dorianborian/sesame-robot/blob/main/hardware/printing/README.md) |

La coque garde quatre trous de vis pour le couvercle, au fond des tunnels du dessous. Ils sortent mal à l'impression et ne servent pas : ce sont les deux brides qui tiennent le couvercle.

## Modifier le corps

[`cad/spider_body.py`](cad/spider_body.py) dessine toutes les pièces de l'araignée, sauf le support du convertisseur et la bride de la carte servos. Les cotes sont en haut de chaque partie, avec des commentaires en français.

```sh
pip install numpy scipy trimesh manifold3d shapely networkx
python spider_body.py out
```

Les fichiers 3D du robot d'origine, pattes comprises, sont dans le [dépôt d'origine](https://github.com/dorianborian/sesame-robot/tree/main/hardware/cad).
