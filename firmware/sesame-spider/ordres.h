#pragma once
// Liste fermée des mouvements, et estimation de la batterie.
// Aucun accès au matériel ici : ce fichier se teste aussi sur ordinateur.
#include <stdint.h>
#include <string.h>

static const char* const MARCHES[] = {"forward", "backward", "left", "right"};
static const char* const POSES[] = {"rest", "stand", "wave", "dance", "swim", "point", "pushup", "bow",
                                    "cute", "freaky", "worm", "shake", "shrug", "dead", "crab",
                                    "menace", "affut", "ola", "moonwalk", "tambour", "dehanche"};

inline bool estMarche(const char* m) {
  for (const char* x : MARCHES) if (!strcmp(x, m)) return true;
  return false;
}
inline bool estPose(const char* m) {
  for (const char* x : POSES) if (!strcmp(x, m)) return true;
  return false;
}
inline bool ordreConnu(const char* m) { return estMarche(m) || estPose(m); }

// Une marche s'arrête seule : 1,5 s si rien ne la relance, 3 s au plus par ordre.
static const uint32_t MARCHE_DEFAUT_MS = 1500, MARCHE_MAX_MS = 3000;
inline uint32_t dureeMarche(long ms) {
  if (ms <= 0) return MARCHE_DEFAUT_MS;
  return ms > (long)MARCHE_MAX_MS ? MARCHE_MAX_MS : (uint32_t)ms;
}

// ---- Batterie : ESTIMATION, pas une mesure ----
// On compte l'énergie consommée depuis l'appui sur « Batterie pleine ».
// Servos : capteur de courant de la carte 8 servos. Atom, écran et Wi-Fi : valeur fixe estimée.
struct Jauge {
  static constexpr float UTILE_WH = 5.0f;     // 0,8 Ah x 7,4 V = 5,9 Wh, moins une marge
  static constexpr float BASE_A = 0.15f;      // Atom + écran + Wi-Fi sous 5 V (estimé)
  static constexpr float RENDEMENT = 0.90f;   // convertisseur (estimé)
  float consommeWh = -1;                      // -1 : jamais remis à plein, niveau inconnu

  void plein() { consommeWh = 0; }
  bool connue() const { return consommeWh >= 0; }
  void ajoute(float servosA, uint32_t ms) {
    if (!connue()) return;
    if (!(servosA >= 0)) servosA = 0;         // valeur négative ou illisible
    if (servosA > 4) servosA = 4;
    consommeWh += (servosA + BASE_A) * 5.0f / RENDEMENT * ms / 3600000.0f;
  }
  int pourcent() const {
    if (!connue()) return -1;
    float p = 100.0f * (1.0f - consommeWh / UTILE_WH);
    return p < 0 ? 0 : (int)(p + 0.5f);
  }
};
