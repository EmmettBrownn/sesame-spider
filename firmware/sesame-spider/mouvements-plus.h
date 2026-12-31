#pragma once
// Mouvements souples : au lieu de sauter d'une position à l'autre, les pattes glissent.
// Vitesse limitée, donc moins d'à-coups et moins de courant qu'un mouvement brusque.
// Chaque mouvement a été contrôlé sur le modèle 3D du corps v3 : chocs, équilibre, garde au sol, effort des servos.
#include <math.h>

static const float VITESSE_MAX = 280;      // degrés par seconde (un MF90 à vide peut en faire environ 500)

struct Pose8 { float a[8]; };              // dans l'ordre R1 R2 L1 L2 R4 R3 L3 L4

// Pose symétrique, donnée pour le côté gauche : épaule avant, pied avant, épaule arrière, pied arrière.
inline Pose8 sym(float l1, float l3, float l2, float l4) {
  Pose8 p;
  p.a[L1] = l1; p.a[R1] = 180 - l1; p.a[L3] = l3; p.a[R3] = 180 - l3;
  p.a[L2] = l2; p.a[R2] = 180 - l2; p.a[L4] = l4; p.a[R4] = 180 - l4;
  return p;
}
static const Pose8 P_DEBOUT = {{135, 45, 45, 135, 0, 180, 0, 180}};
static const Pose8 P_VENTRE = {{135, 45, 45, 135, 90, 90, 90, 90}};   // couché, pieds à l'horizontale

inline void ecrirePose(const Pose8& p) {
  for (int i = 0; i < 8; i++) {
    int v = (int)(constrain(p.a[i], 0.0f, 180.0f) + 0.5f);
    if (v == dernierAngle[i] || arretDemande) continue;
    dernierAngle[i] = v;
    servoUnit.write(i, constrain(v + servoSubtrim[i], 0, 180));
  }
}

// Rejoint la pose en douceur. La durée s'allonge s'il faut dépasser la vitesse permise.
inline void glisser(const Pose8& but, float ms, float vitesse = VITESSE_MAX) {
  Pose8 de;
  float ecart = 0;
  for (int i = 0; i < 8; i++) {
    de.a[i] = dernierAngle[i] < 0 ? but.a[i] : dernierAngle[i];
    ecart = fmaxf(ecart, fabsf(but.a[i] - de.a[i]));
  }
  ms = fmaxf(ms, ecart * 1.571f * 1000 / vitesse);        // 1,571 : pointe de vitesse au milieu du trajet
  unsigned long t0 = millis();
  while (!arretDemande) {
    float u = (millis() - t0) / ms;
    if (u > 1) u = 1;
    float s = 0.5f - 0.5f * cosf((float)M_PI * u);
    Pose8 p;
    for (int i = 0; i < 8; i++) p.a[i] = de.a[i] + (but.a[i] - de.a[i]) * s;
    ecrirePose(p);
    if (u >= 1) break;
    delayWithFace(15);
  }
}

// Joue une pose calculée à chaque instant : f(secondes) pendant ms.
template <class F> inline void animer(unsigned long ms, F f) {
  unsigned long t0 = millis();
  while (!arretDemande && millis() - t0 < ms) {
    ecrirePose(f((millis() - t0) / 1000.0f));
    delayWithFace(15);
  }
}
inline float rampe(float t, float duree) { return t <= 0 ? 0 : t >= duree ? 1 : 0.5f - 0.5f * cosf((float)M_PI * t / duree); }

inline void debutSouple(const char* visage) {
  if (dernierAngle[0] < 0) runStandPose(0);               // tout premier ordre : position inconnue
  setFaceWithMode(visage, FACE_ANIM_LOOP);
}
inline void finSouple(const char* nom) {
  glisser(P_DEBOUT, 500);
  if (!arretDemande) enterIdle();
  if (currentCommand == nom) currentCommand = "";
}

// Araignée menaçante : l'arrière se baisse, le nez se lève, chaque patte avant griffe l'air à son tour,
// puis il s'aplatit et dresse les deux pattes avant ensemble en tremblant.
// (Se dresser vraiment sur l'arrière est impossible : les épaules arrière toucheraient le corps.)
inline void runMenace() {
  debutSouple("angry");
  Pose8 base = sym(20, 0, 90, 128);
  glisser(sym(20, 0, 90, 180), 500);
  glisser(base, 700);
  for (int i = 0; i < 6 && !arretDemande; i++) {
    bool droite = i % 2;
    Pose8 haut = base, bas = base;
    if (droite) { haut.a[R3] = 180 - 85; haut.a[R1] = 172; bas.a[R3] = 180 - 50; bas.a[R1] = 150; }
    else        { haut.a[L3] = 85;       haut.a[L1] = 8;   bas.a[L3] = 50;       bas.a[L1] = 30; }
    glisser(haut, 260, 420);
    glisser(bas, 120, 420);                               // deux coups de griffe
    glisser(haut, 120, 420);
    glisser(base, 220, 420);
    delayWithFace(i == 3 ? 350 : 60);
  }
  glisser(sym(20, 90, 90, 90), 600);
  glisser(sym(20, 172, 90, 90), 200, 420);                // « bouh ! »
  animer(1500, [](float t) {
    float s = 8 * sinf(2 * (float)M_PI * 4 * t) * rampe(1.5f - t, 0.3f);
    Pose8 p = sym(20, 168, 90, 90);
    p.a[L3] += s; p.a[R3] += s;
    return p;
  });
  glisser(sym(20, 90, 90, 90), 500);
  finSouple("menace");
}

// Affût : il se tapit, recule un peu, frétille de l'arrière, puis se détend vers l'avant.
inline void runAffut() {
  debutSouple("thinking");
  glisser(sym(45, 45, 135, 135), 900);
  glisser(sym(30, 48, 120, 132), 700);
  delayWithFace(500);
  animer(1500, [](float t) {
    float s = sinf(2 * (float)M_PI * 3.2f * t) * rampe(t, 0.4f) * rampe(1.5f - t, 0.2f);
    Pose8 p = sym(30, 48, 120, 132);
    p.a[L2] += 8 * s; p.a[R2] += 8 * s;
    return p;
  });
  delayWithFace(600);
  setFaceWithMode("angry", FACE_ANIM_LOOP);
  glisser(sym(66, 0, 160, 180), 120, 420);                // la détente
  delayWithFace(700);
  setFaceWithMode("happy", FACE_ANIM_LOOP);
  finSouple("affut");
}

// Ola : couché, les pattes se lèvent l'une après l'autre, de plus en plus vite.
inline void runOla() {
  debutSouple("excited");
  glisser(P_VENTRE, 600);
  static const uint8_t PIED[4] = {L3, R3, R4, L4};        // le tour du corps
  animer(8000, [](float t) {
    float f = 0.45f + 0.09f * t;                          // tours par seconde
    float tours = 0.45f * t + 0.045f * t * t;
    float haut = fminf(68, VITESSE_MAX / (2 * (float)M_PI * f)) * rampe(t, 0.5f) * rampe(8 - t, 0.4f);
    Pose8 p = P_VENTRE;
    for (int k = 0; k < 4; k++) {
      float s = sinf(2 * (float)M_PI * (tours - k / 4.0f));
      float m = haut * (s > 0 ? s : 0);
      p.a[PIED[k]] = 90 + (PIED[k] == L3 || PIED[k] == R4 ? m : -m);
    }
    return p;
  });
  glisser(sym(45, 160, 135, 20), 350);                    // toutes ensemble
  delayWithFace(500);
  glisser(P_VENTRE, 500);
  finSouple("ola");
}

// Roulement de tambour : les deux pieds avant tapent le sol à tour de rôle, de plus en plus vite.
// Toujours un seul pied levé : les trois autres portent le robot.
inline void runTambour() {
  debutSouple("excited");
  Pose8 base = sym(20, 0, 90, 180);
  glisser(base, 600);
  for (int i = 0; i < 40 && !arretDemande; i++) {
    float periode = i < 26 ? 330 - 7.5f * i : 135;        // de 3 à plus de 7 coups par seconde
    float haut = fminf(26, periode * 0.12f);
    Pose8 p = base;
    if (i % 2) p.a[R3] -= haut; else p.a[L3] += haut;
    ecrirePose(p);
    delayWithFace(periode / 2);
    ecrirePose(base);
    delayWithFace(periode / 2);
  }
  delayWithFace(400);
  glisser(sym(20, 35, 90, 145), 200);                     // le coup final : il se baisse et se redresse
  glisser(base, 200, 420);
  delayWithFace(500);
  finSouple("tambour");
}

// Moonwalk : il recule en glissant (mêmes appuis que la marche arrière), sans à-coups.
inline void runMoonwalk() {
  debutSouple("happy");
  Pose8 p = P_DEBOUT;
  auto va = [&](int r1, int l2, int l1, int r2, float ms) { p.a[R1] = r1; p.a[L2] = l2; p.a[L1] = l1; p.a[R2] = r2; glisser(p, ms); };
  auto pieds = [&](int r3, int l4, int l3, int r4, float ms) { p.a[R3] = r3; p.a[L4] = l4; p.a[L3] = l3; p.a[R4] = r4; glisser(p, ms); };
  pieds(143, 148, 10, 14, 250);
  for (int i = 0; i < 4 && !arretDemande; i++) {
    va(102, 164, 10, 76, 420);
    pieds(171, 176, 38, 42, 170);
    delayWithFace(120);
    va(170, 106, 78, 18, 420);
    pieds(143, 148, 10, 14, 170);
    delayWithFace(120);
  }
  finSouple("moonwalk");
}

// Déhanché : les quatre pieds restent au sol, le corps tourne comme avec un cerceau.
inline void runDehanche() {
  debutSouple("love");
  Pose8 base = sym(45, 20, 135, 160);
  glisser(base, 500);
  animer(6000, [&](float t) {
    float g = rampe(t, 0.8f) * rampe(6 - t, 0.8f), w = 2 * (float)M_PI * (0.6f * t + 0.03f * t * t);
    Pose8 p = base;
    p.a[L3] += 15 * g * sinf(w);
    p.a[R3] -= 15 * g * sinf(w - (float)M_PI / 2);
    p.a[R4] += 15 * g * sinf(w - (float)M_PI);
    p.a[L4] -= 15 * g * sinf(w + (float)M_PI / 2);
    return p;
  });
  finSouple("dehanche");
}
