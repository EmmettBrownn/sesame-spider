# Sesame Spider

[English](README.md) · **Français**

Une petite araignée sauteuse blanche et noire qui marche, danse sur ta musique et discute avec toi. C'est une version modifiée du [Sesame Robot](https://github.com/dorianborian/sesame-robot) de [Dorian Todd](https://www.doriantodd.com/), avec un nouveau corps, une électronique à brancher et une voix.

<p align="center">
  <img src="docs/images/front.jpg" width="49%" alt="Le robot de face, son visage allumé sur le petit écran">
  <img src="docs/images/walking.gif" width="45%" alt="Le robot qui marche sur une moquette">
</p>

## Ce qui change par rapport au Sesame d'origine

| | Sesame d'origine | Sesame Spider |
| --- | --- | --- |
| **Corps** | Capot chat, ou les autres capots | Nouvelle coque et nouveau couvercle d'araignée, trappe de batterie à une vis |
| **Électronique** | Carte câblée à la main ou circuit sur mesure | Modules M5Stack à brancher, 5 soudures sur le convertisseur |
| **Voix** | Commande vocale par une appli Python à part | Micro et haut-parleur dans le robot, conversation en direct avec Google Gemini |
| **Danse** | Danse fixe | Écoute la musique, trouve le tempo et danse jusqu'à la fin du morceau |
| **Mouvements** | Marche et expressions | Les mêmes, plus menace, affût, ola, moonwalk, tambour et déhanché |
| **Pilotage** | Page web du robot | Nouvelle page web, et une appli Android avec la même interface |
| **Sécurité** | Mot de passe Wi-Fi identique pour tous | Code aléatoire créé par chaque robot, STOP qui interrompt tout, marche qui s'arrête seule |

Les pattes, les visages et la démarche viennent du projet d'origine.

## Où en est le projet

C'est un projet de loisir, fait par une seule personne et partagé tel quel. Un seul robot existe pour l'instant.

| Partie | État |
| --- | --- |
| Corps, pattes, marche, mouvements d'origine | Construits et validés sur le vrai robot |
| Conversation vocale | Validée sur le vrai robot |
| Danse en musique | Première version essayée sur le vrai robot. La version continue de ce dépôt **n'est pas encore validée en vrai** |
| Nouveaux mouvements, choix de la voix, nouvelle page web, appli Android 1.1 | Testés sur ordinateur seulement, **pas encore validés en vrai** |
| Niveau de batterie | Une estimation, jamais comparée à une vraie mesure |

L'interface, les consignes de la voix et les commentaires du code sont en **français**. Les traductions sont les bienvenues.

## En construire un

1. **Acheter les pièces :** [liste et branchements](hardware/README.fr.md).
2. **Imprimer le corps :** 9 fichiers pour l'araignée et 8 pattes du projet d'origine, [réglages ici](hardware/README.fr.md#impression).
3. **Envoyer le programme :** [réglages Arduino](firmware/README.fr.md). À faire avant de monter les pattes.
4. **Le monter :** [guide de montage illustré](docs/build-guide.fr.md), 13 étapes. Il existe aussi un [guide interactif en 3D](docs/guide-3d/index.html) : télécharge le dépôt et ouvre le fichier dans un navigateur.
5. **En option :** [fabriquer l'appli Android](android-app/README.md) (page en anglais).

> [!WARNING]
> Ce robot utilise une batterie au lithium. Ne branche jamais la batterie de 7,4 V directement sur la carte servos ou sur l'Atom : elle doit passer par le convertisseur 5 V. Ne branche jamais l'USB et la batterie en même temps. Sors la batterie pour la recharger, et reste dans la pièce.

## Parler avec Sesame

La conversation utilise l'API Gemini Live : il faut une connexion Internet et **ta propre clé Google**. Les prix et les limites de Google s'appliquent, et ce que le micro entend pendant une conversation est envoyé à Google. La clé se saisit dans l'appli ou la page web et reste sur ton appareil. Elle n'est jamais gardée dans le robot ni dans ce dépôt.

<p align="center"><img src="docs/images/app.png" width="90%" alt="Quatre écrans de l'appli : piloter, bouger, parler et choisir la voix"></p>

## Ce que contient ce dépôt

| Dossier | Contenu |
| --- | --- |
| [`firmware/`](firmware/README.fr.md) | Programme du robot, et un petit programme pour tester les modules un par un |
| [`hardware/`](hardware/README.fr.md) | Liste des pièces, branchements, fichiers STL, source paramétrique du corps |
| [`android-app/`](android-app/README.md) | Appli Android. Ses pages web servent aussi de page web au robot |
| `web/` | Fichiers propres à la page web du robot |
| `tools/` | Script qui range la page web dans le programme |
| `docs/` | Guides de montage et images |

## Crédits et licence

- **Robot d'origine :** [Sesame Robot Project](https://github.com/dorianborian/sesame-robot) de Dorian Todd, licence Apache 2.0. Si ce robot te plaît, va mettre une étoile à l'original.
- **Corps d'araignée, version M5Stack, voix, danse et appli :** [EmmettBrownn](https://github.com/EmmettBrownn), avec l'aide de Claude (Anthropic).

Publié sous [licence Apache 2.0](LICENSE), comme l'original. Le fichier [NOTICE](NOTICE) dit ce qui vient d'où et ce qui a été modifié. Projet non officiel, sans lien avec Dorian Todd, M5Stack, Google ou Bambu Lab.
