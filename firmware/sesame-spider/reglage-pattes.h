#pragma once
// Réglage fin des 8 servos depuis la page web du robot.
// Une correction s'ajoute à l'angle demandé par chaque mouvement (servoSubtrim).
// Valeur montrée à l'écran : + avance une épaule, + écarte un pied.
// Le signe et les limites sont gérés ici, puis gardés dans la mémoire du robot.
#include <stdint.h>
#include <string.h>

static const int REGLAGE_MAX = 12;   // degrés : un peu plus d'un demi-cran de l'axe

//                                      R1   R2  L1   L2  R4   R3  L3   L4   (sorties 0 à 7)
static const int16_t REGLAGE_STAND[8] = {135, 45, 45, 135,  0, 180,  0, 180};
static const int8_t  REGLAGE_SENS[8]  = {  1,  1, -1,  -1,  1,  -1,  1,  -1};

static const uint8_t REGLAGE_MARQUE = 0xA5;   // repère : la mémoire contient bien un réglage
static const size_t  REGLAGE_TAILLE = 10;     // repère + 8 valeurs + somme de contrôle

// Une correction n'est acceptée que si elle se voit en Stand sans sortir de 0 à 180 degrés.
inline bool reglageValide(int voie, int correction) {
  if (voie < 0 || voie > 7) return false;
  if (correction < -REGLAGE_MAX || correction > REGLAGE_MAX) return false;
  int angle = REGLAGE_STAND[voie] + correction;
  return angle >= 0 && angle <= 180;
}

// Limites, dans le sens montré à l'écran.
inline int reglageMini(int voie) {
  int v = 0;
  while (reglageValide(voie, (v - 1) * REGLAGE_SENS[voie])) v--;
  return v;
}
inline int reglageMaxi(int voie) {
  int v = 0;
  while (reglageValide(voie, (v + 1) * REGLAGE_SENS[voie])) v++;
  return v;
}

inline uint8_t reglageSomme(const uint8_t* m) {
  uint8_t s = 0x3C;
  for (size_t i = 0; i < REGLAGE_TAILLE - 1; i++) s = (uint8_t)(s * 31 + m[i]);
  return s;
}

inline void reglageVersMemoire(const int8_t* trim, uint8_t* m) {
  m[0] = REGLAGE_MARQUE;
  memcpy(m + 1, trim, 8);
  m[REGLAGE_TAILLE - 1] = reglageSomme(m);
}

// Mémoire vide ou abîmée : on garde 0 partout.
inline bool reglageDepuisMemoire(const uint8_t* m, size_t taille, int8_t* trim) {
  if (taille != REGLAGE_TAILLE || m[0] != REGLAGE_MARQUE || m[REGLAGE_TAILLE - 1] != reglageSomme(m)) return false;
  int8_t lu[8];
  memcpy(lu, m + 1, 8);
  for (int i = 0; i < 8; i++) if (!reglageValide(i, lu[i])) return false;
  memcpy(trim, lu, 8);
  return true;
}
