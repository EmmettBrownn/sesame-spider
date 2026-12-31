# Guide de montage

[English](build-guide.md) · **Français**

Avant de commencer, il te faut toutes les [pièces imprimées](../hardware/README.fr.md#impression), le convertisseur [soudé et mesuré](../hardware/README.fr.md#branchements), chaque module testé avec `test-modules`, et le [programme envoyé](../firmware/README.fr.md). Étiquette les huit servos : L1 à L4, R1 à R4.

Les étapes 1 à 8 se font sans le couvercle, pendant qu'il s'imprime. La [version interactive en 3D](guide-3d/index.html) montre chaque geste : télécharge le dépôt et ouvre-la dans un navigateur.

## 1. Servos des hanches

<img src="images/step-01.jpg" width="60%" alt="Servos des hanches">

1. Commence par **L1**, à l'avant gauche. L'avant est le côté arrondi, avec les deux creux des crocs.
2. Passe sa prise et tout son câble **par la fenêtre**, de l'extérieur vers l'intérieur.
3. Descends le servo dans sa poche, **l'axe du côté du bout du robot**, et mets deux vis M2x6.
4. Même chose pour **L2** (arrière gauche), **R1** (avant droite) et **R2** (arrière droite).

**C’est bon si :** Les quatre axes pointent vers le haut et les quatre câbles sont dans la coque.

## 2. Carte servos

<img src="images/step-02.jpg" width="60%" alt="Carte servos">

1. Branche le câble **Grove** sur la carte dès maintenant : ta main n'aurait plus la place ensuite.
2. Descends la carte à plat sur ses deux picots, **bornier orange vers l'avant**.
3. Ajoute la bride et sa vis M2x6.

**C’est bon si :** La carte ne bouge plus et ses broches regardent vers le haut.

## 3. Convertisseur

<img src="images/step-03.jpg" width="60%" alt="Convertisseur">

1. Sur la table, glisse le convertisseur dans son support, **soudures en haut**, jusqu'au clic.
2. Pose le support sur ses deux plots, **soudures vers la carte servos**, et mets deux vis M2x6.

**C’est bon si :** Le convertisseur ne bouge plus quand tu le pousses du doigt.

## 4. Interrupteur et prise

<img src="images/step-04.jpg" width="60%" alt="Interrupteur et prise">

1. Descends l'interrupteur dans la fente arrière, **collerette dehors**. Mets-le sur **O**.
2. Fais passer la prise du robot par le trou carré, à l'arrière droite. Elle arrive dans le logement de la batterie.

**C’est bon si :** Tu vois la prise en retournant la coque.

## 5. Les huit prises

<img src="images/step-05.jpg" width="60%" alt="Les huit prises">

1. Pose chaque câble de pied dans l'encoche ouverte de son côté : L3 et L4 à gauche, R3 et R4 à droite. Garde environ **12 cm** dehors pour chaque pied.
2. Branche de CH0 à CH7 : **R1, R2, L1, L2, R4, R3, L3, L4**. Fil marron du côté G.
3. **Laisse le plus de vide possible entre les quatre poteaux de l'Atom.** La place est juste : c'était le plus dur du premier montage.

**C’est bon si :** Les prises sont au même niveau et aucun câble ne dépasse des bords.

## 6. Écran et Atom

<img src="images/step-06.jpg" width="60%" alt="Écran et Atom">

1. Branche les quatre fils de l'écran ([tableau](../hardware/README.fr.md#branchements)).
2. Glisse l'écran dans les deux rails de l'avant, **vitre devant, prises en haut**.
3. Mets l'Atom dans son pont, branche-lui le câble Grove, puis pose le pont sur ses poteaux, **USB vers l'arrière**. Deux vis M2x6 à droite.

**C’est bon si :** L'Atom est à plat et aucun fil n'est coincé sous le pont.

## 7. Batterie et trappe

<img src="images/step-07.jpg" width="60%" alt="Batterie et trappe">

1. Interrupteur sur **O**, USB débranché.
2. Colle la prise du robot à plat sur le ventre, à côté du logement : trou vers l'avant, fils vers l'arrière. **Une toute petite goutte au milieu**, loin du trou. Laisse sécher.
3. Pose la batterie, fils vers l'arrière, et branche-la : **rouge sur rouge, noir sur noir**.
4. Entre les deux crans avant de la trappe, rabats l'arrière sans appuyer et mets une vis M2x6.

**C’est bon si :** La trappe se ferme sans forcer et rien n'appuie sur la batterie.

## 8. Premier test, sans couvercle

<img src="images/step-08.jpg" width="60%" alt="Premier test, sans couvercle">

1. Laisse les axes libres, puis mets l'interrupteur sur **I**. Le visage s'affiche.
2. Rejoins le Wi-Fi du robot et touche **Se coucher** (Rest). Les huit servos vont au milieu.
3. Remets sur **O**. À partir de là, ne tourne plus les axes à la main.

**C’est bon si :** Le visage s'affiche et les huit servos ont répondu. Une odeur, de la chaleur ou un redémarrage en boucle : éteins et débranche la batterie tout de suite.

## 9. Yeux, taches et crocs

<img src="images/step-09.jpg" width="60%" alt="Yeux, taches et crocs">

1. Essaie d'abord chaque pièce à sec dans son creux.
2. Colle-les avec **une toute petite goutte**, en appuyant dix secondes. Les yeux et les taches vont sur le couvercle, les crocs sur la coque.
3. Laisse sécher dix minutes **loin de l'écran** : les vapeurs peuvent blanchir la vitre.

**C’est bon si :** Tout est à plat dans son creux.

## 10. Couvercle

<img src="images/step-10.jpg" width="60%" alt="Couvercle">

1. Repousse les câbles vers l'intérieur et descends le couvercle **bien droit**. Il doit toucher la coque tout autour sans forcer.
2. D'un côté, enlève les **deux vis de servo du milieu**. Pose la bride, son bec sur le bord blanc, les câbles des pieds dans son passage.
3. Remets les vis par-dessus la bride, en M2x8 si tu en as, en alternant. Même chose de l'autre côté.

**C’est bon si :** Tire doucement sur le couvercle : rien ne bouge. Ne serre jamais les vis pour fermer un jour, c'est qu'un câble est coincé.

## 11. Pattes

<img src="images/step-11.jpg" width="60%" alt="Pattes">

1. Prépare d'abord les 8 pièces de pattes, avec leurs palonniers et les servos des pieds, comme dans le [guide d'origine](https://github.com/dorianborian/sesame-robot/blob/main/docs/build-guide/README.md) (en anglais).
2. Allume, touche **Se coucher** (Rest), éteins.
3. Enfonce chaque épaule **perpendiculaire au corps**, puis chaque pied **à l'horizontale, vers l'extérieur**. L3 va avec L1, L4 avec L2, R3 avec R1, R4 avec R2.
4. Entre deux crans ? Prends celui qui tourne l'épaule **vers l'extérieur**.

**C’est bon si :** Vu de dessus, les pattes dessinent un H bien droit.

## 12. Debout, puis les dernières vis

<img src="images/step-12.jpg" width="60%" alt="Debout, puis les dernières vis">

1. Pose le robot sur une boîte, **pattes dans le vide**. Touche Se coucher (Rest), puis **Debout** (Stand).
2. Une patte est décalée d'un cran ? Éteins et déplace-la.
3. Éteins **en position debout**, puis mets les huit vis au centre des axes. En Rest, les vis des pieds sont cachées.
4. Pose-le sur la table et touche Debout.

**C’est bon si :** L'araignée tient debout toute seule et aucun servo ne grésille en continu.

## 13. Recharger

<img src="images/step-13.jpg" width="60%" alt="Recharger">

1. Interrupteur sur **O**. Enlève la vis de la trappe et ouvre par l'arrière.
2. Tiens la prise collée et tire celle de la batterie **par le plastique**, jamais par les fils.
3. Sors la batterie et charge-la sur son chargeur. Reste dans la pièce.

**C’est bon si :** Une vis pour ouvrir, une vis pour fermer. Une batterie qui gonfle, chauffe ou sent bizarre ne se réutilise pas.
