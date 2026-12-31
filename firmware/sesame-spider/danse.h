#pragma once
// Danse en rythme : écouter la musique, trouver le tempo, puis danser sans s'arrêter tant qu'elle joue.
// Le bruit des servos gêne le micro. La danse compte donc « un, deux, trois, tenu » : la pose tenue d'un temps
// fait partie de la danse, et c'est là que Sesame écoute s'il est toujours en rythme et si la musique joue encore.
// Toutes les positions viennent des mouvements déjà vérifiés avec le corps v3 (movement-sequences.h) : aucune nouvelle.

struct Geste { uint8_t servo, angle; };
struct Figure { const char* visage; Geste entree[9]; Geste a[9]; Geste b[9]; };   // chaque liste finit par {FIN, 0}
static const uint8_t FIN = 255;

static const Figure FIGURES[] = {
  {"dance", {{R1, 90}, {R2, 90}, {L1, 90}, {L2, 90}, {R4, 160}, {R3, 160}, {L3, 10}, {L4, 10}, {FIN, 0}},
            {{R4, 115}, {R3, 115}, {L3, 10}, {L4, 10}, {FIN, 0}},
            {{R4, 160}, {R3, 160}, {L3, 65}, {L4, 65}, {FIN, 0}}},
  {"shake", {{R1, 135}, {L1, 45}, {L3, 65}, {R3, 115}, {L2, 90}, {R2, 90}, {FIN, 0}},
            {{R4, 35}, {L4, 145}, {FIN, 0}},
            {{R4, 0}, {L4, 180}, {FIN, 0}}},
  {"crab",  {{R1, 90}, {R2, 90}, {L1, 90}, {L2, 90}, {R4, 0}, {R3, 180}, {L3, 45}, {L4, 135}, {FIN, 0}},
            {{R4, 45}, {R3, 135}, {L3, 0}, {L4, 180}, {FIN, 0}},
            {{R4, 0}, {R3, 180}, {L3, 45}, {L4, 135}, {FIN, 0}}},
  {"swim",  {{R1, 90}, {R2, 90}, {L1, 90}, {L2, 90}, {R4, 90}, {R3, 90}, {L3, 90}, {L4, 90}, {FIN, 0}},
            {{R1, 135}, {R2, 45}, {L1, 45}, {L2, 135}, {FIN, 0}},
            {{R1, 90}, {R2, 90}, {L1, 90}, {L2, 90}, {FIN, 0}}},
  {"worm",  {{R1, 180}, {R2, 0}, {L1, 0}, {L2, 180}, {R4, 37}, {R3, 143}, {L3, 37}, {L4, 143}, {FIN, 0}},
            {{R3, 115}, {L3, 65}, {R4, 10}, {L4, 170}, {FIN, 0}},
            {{R3, 170}, {L3, 10}, {R4, 65}, {L4, 115}, {FIN, 0}}},
  {"cute",  {{L2, 160}, {R2, 20}, {R4, 180}, {L4, 0}, {L1, 0}, {R1, 180}, {L3, 180}, {R3, 0}, {FIN, 0}},
            {{R4, 180}, {L4, 45}, {FIN, 0}},
            {{R4, 135}, {L4, 0}, {FIN, 0}}},
};
static const int N_FIGURES = sizeof(FIGURES) / sizeof(FIGURES[0]);

static const unsigned long DANSE_MAX_MS = 300000; // 5 minutes d'affilée au plus : servos et batterie
static const int DANSE_BATTERIE_MIN = 10;         // en dessous (si le niveau est connu), on salue et on s'arrête
static const int DANSE_AVANCE_MS = 90;            // un servo met du temps à arriver : on part avant le battement
static const int BRUIT_APRES_MS = 200;            // le servo finit sa course après le dernier ordre
static constexpr float SILENCE_DB = 10;           // baisse de volume qui fait croire à la fin de la musique
static constexpr float RETOUR_DB = 6;             // la musique est revenue si le volume remonte à moins de 6 dB
static const int SILENCE_MS = 3000;               // silence confirmé : fin de la danse
static constexpr float RYTHME_NET = 3.8f;         // essais : musique 4 à 17, paroles et bruit moins de 3,9
static const int RYTHME_PERDU_MS = 12000;

Battement dernierRythme;                          // montré par /api/status
struct { float volume = 0, repere = 0, contraste = 0, ecart = 0, courant = 0; int duree = 0; const char* fin = ""; } suiviDanse;   // idem
static double danseBattement = 0, dansePeriode = 0;   // prochain battement (en millis) et écart entre deux
static struct { unsigned long a, b; } rafales[64];    // derniers mouvements des pattes
static int nRafales = 0;

extern float courantSomme; extern int courantMesures;  // remplis par mesurerBatterie()
inline float courantMoyen() { float m = courantMesures ? courantSomme / courantMesures : 0; courantSomme = 0; courantMesures = 0; return m; }

inline bool danseContinue() { return !arretDemande && currentCommand == "dance"; }

// Les mouvements récents, en mesures de 10 ms, pour les retirer de l'écoute.
inline int bruitsRecents(Bruit* sortie) {
  int n = nRafales < 64 ? nRafales : 64;
  for (int i = 0; i < n; i++) {
    sortie[i].a = voix.versMesures(rafales[i].a) - 4;                 // une mesure regarde 32 ms de son
    sortie[i].b = voix.versMesures(rafales[i].b + BRUIT_APRES_MS);
  }
  return n;
}
inline void noterRafale(unsigned long a) { rafales[nRafales % 64] = {a, millis()}; nRafales++; if (nRafales >= 128) nRafales -= 64; }

// Écoute, pattes immobiles, jusqu'à trouver un rythme. reprise : la danse a déjà commencé, 8 s au plus.
// attendu > 0 : on vérifie d'abord que ce rythme-là continue.
inline bool trouverRythme(float attendu, bool reprise) {
  ChoixTempo choix;
  bool ok = false;
  unsigned long debut = millis();
  setFaceWithMode("surprised", FACE_ANIM_BOOMERANG);
  if (!reprise) voix.ecouterMusique();
  float zero = reprise ? voix.musiqueMs() : 0, vu = 0;
  while (danseContinue() && !ok && millis() - debut < 60000) {
    delayWithFace(50);
    float ms = voix.musiqueMs() - zero;
    if (ms < vu) { vu = zero = 0; choix = ChoixTempo(); continue; }   // Sesame a parlé entre-temps : on recommence
    if (ms < 3000 || ms - vu < 500) continue;
    vu = ms;
    Battement b = voix.tempo->analyser(attendu, (int)(zero / 10));
    int avis;
    if (attendu > 0) {
      avis = b.clarte >= 0.20f ? 1 : 0;
      if (!avis && ms >= 4000) attendu = 0;                           // le morceau a peut-être changé
    } else {
      avis = choix.juger(b, ms);
      if (!avis && reprise && ms >= 8000) avis = -1;
    }
    if (voix.musiqueMs() - zero < ms) continue;                       // le son a été coupé pendant le calcul
    dernierRythme = b;
    if (avis < 0) break;
    if (avis > 0) {
      ok = true;
      dansePeriode = b.periodeMs;
      danseBattement = voix.versMillis(b.instantMs);
      voix.tempo->niveau((int)((zero + ms) / 10) - 300, nullptr, 0, suiviDanse.repere);
    }
  }
  return ok && danseContinue();
}

inline void prochainBattement(int marge) {
  double t = millis() + marge;
  if (danseBattement < t) danseBattement += ceil((t - danseBattement) / dansePeriode) * dansePeriode;
}

// Fait ces gestes pour qu'ils arrivent sur le prochain battement.
inline bool surLeTemps(const Geste* g) {
  int k = 0;
  for (const Geste* x = g; x->servo != FIN; x++) k += dernierAngle[x->servo] != x->angle;
  double depart = danseBattement - DANSE_AVANCE_MS - k * motorCurrentDelay / 2;
  while (danseContinue() && (double)millis() < depart) delayWithFace(1);
  unsigned long a = millis();
  for (; danseContinue() && g->servo != FIN; g++)
    if (dernierAngle[g->servo] != g->angle) setServoAngle(g->servo, g->angle);
  if (k) noterRafale(a);
  danseBattement += dansePeriode;
  return danseContinue();
}

enum SuiteDanse { DANSE_OK, DANSE_PERDUE, DANSE_AUTRE, DANSE_FINIE };
static unsigned long rythmeSurA = 0, verifierApres = 0;

// Pose tenue un temps : on écoute la musique toute seule.
inline SuiteDanse tenir() {
  unsigned long debut = nRafales ? rafales[(nRafales - 1) % 64].b : millis();
  danseBattement += dansePeriode;                                     // le temps tenu
  double fin = danseBattement - DANSE_AVANCE_MS - 4 * motorCurrentDelay / 2 - 40;
  while (danseContinue() && (double)millis() < fin) delayWithFace(1);
  if (!danseContinue()) return DANSE_FINIE;
  if (voix.musiqueMs() < 3000) { rythmeSurA = millis(); return DANSE_OK; }   // Sesame vient de parler : pas assez de son
  Bruit bruits[64];
  int n = bruitsRecents(bruits);
  float db;
  if (voix.tempo->niveau((int)voix.versMesures(debut), bruits, n, db)) {
    suiviDanse.volume = db;
    if (db < suiviDanse.repere - SILENCE_DB) {                        // plus rien ? On se fige, prêt à repartir
      unsigned long t0 = millis();
      setFaceWithMode("surprised", FACE_ANIM_BOOMERANG);
      while (danseContinue()) {
        delayWithFace(50);
        int la = (int)voix.versMesures(millis());
        if (voix.tempo->niveau(la - 45, bruits, n, db) && db > suiviDanse.repere - RETOUR_DB) break;
        if (millis() - t0 > SILENCE_MS) { suiviDanse.fin = "silence"; return DANSE_FINIE; }
      }
      if (!danseContinue()) return DANSE_FINIE;
      if (millis() - t0 > 1200) return DANSE_AUTRE;                   // sans doute un autre morceau : on cherche son rythme
      prochainBattement(150);
      return DANSE_OK;
    }
    suiviDanse.repere += (db > suiviDanse.repere ? 0.1f : 0.03f) * (db - suiviDanse.repere);
  }
  Calage c = voix.tempo->suivre(voix.versMesures(danseBattement), dansePeriode / voix.dureeMesure(), bruits, n);
  suiviDanse.contraste = c.contraste;
  if (c.contraste >= RYTHME_NET) {
    float e = c.ecart * 10;
    suiviDanse.ecart = e;
    danseBattement += 0.25 * e;
    dansePeriode += 0.012 * e;
    rythmeSurA = millis();
  } else if (millis() - rythmeSurA > RYTHME_PERDU_MS && (long)(millis() - verifierApres) >= 0) return DANSE_PERDUE;
  return DANSE_OK;
}

// Une figure : debout, entrée, puis des pas. Un temps sur quatre est tenu.
inline SuiteDanse danserFigure(const Figure& f, int temps) {
  static const Geste debout[] = {{R1, 135}, {R2, 45}, {L1, 45}, {L2, 135}, {R4, 0}, {R3, 180}, {L3, 0}, {L4, 180}, {FIN, 0}};
  if (!surLeTemps(debout)) return DANSE_FINIE;
  setFaceWithMode(f.visage, FACE_ANIM_LOOP);
  if (!surLeTemps(f.entree)) return DANSE_FINIE;
  for (int i = 2, pas = 0; i < temps; i++) {
    if (i % 4 == 3) {
      SuiteDanse s = tenir();
      if (s != DANSE_OK) return s;
      setFaceWithMode(f.visage, FACE_ANIM_LOOP);
    } else if (!surLeTemps(pas++ % 2 ? f.b : f.a)) return DANSE_FINIE;
  }
  return DANSE_OK;
}

inline void runDanseMusique() {
  Serial.println(F("DANSE : j'ecoute la musique"));
  voix.danse = true;
  voix.danseInfo = 1;
  suiviDanse = {};
  nRafales = 0;
  int ordre[N_FIGURES], suivante = N_FIGURES, derniere = -1;
  for (int i = 0; i < N_FIGURES; i++) ordre[i] = i;
  bool danse = false;
  if (trouverRythme(0, false)) {
    danse = true;
    unsigned long debut = millis();
    double ampereMs = 0;
    rythmeSurA = verifierApres = debut;
    prochainBattement(300);
    for (;;) {
      voix.danseInfo = (int)(60000.0 / dansePeriode + 0.5);
      if (suivante == N_FIGURES) {                        // toutes faites : on rebat les cartes
        for (int j = N_FIGURES - 1; j > 0; j--) { int k = random(0, j + 1), x = ordre[j]; ordre[j] = ordre[k]; ordre[k] = x; }
        if (ordre[0] == derniere) { ordre[0] = ordre[1]; ordre[1] = derniere; }
        suivante = 0;
      }
      derniere = ordre[suivante++];
      unsigned long t0 = millis();
      SuiteDanse s = danserFigure(FIGURES[derniere], random(0, 2) ? 16 : 8);
      ampereMs += courantMoyen() * (millis() - t0);
      suiviDanse.duree = (millis() - debut) / 1000;
      suiviDanse.courant = ampereMs / (millis() - debut + 1);
      if (s == DANSE_FINIE || !danseContinue()) break;
      if (s != DANSE_OK) {
        runStandPose(0);
        delayWithFace(300);
        if (!trouverRythme(s == DANSE_PERDUE ? dansePeriode : 0, true)) { suiviDanse.fin = "rythme perdu"; break; }
        rythmeSurA = millis();
        verifierApres = millis() + 40000;                 // rythme difficile à suivre : pas de pause trop souvent
        prochainBattement(300);
      }
      int b = voix.batterie;
      if (millis() - debut >= DANSE_MAX_MS) { suiviDanse.fin = "5 minutes"; break; }
      if (b >= 0 && b < DANSE_BATTERIE_MIN) { suiviDanse.fin = "batterie"; break; }
    }
  }
  voix.finMusique();
  if (danseContinue()) {
    if (danse) runBowPose();                              // le salut final
    else {
      voix.danseInfo = -1;
      setFaceWithMode("confused", FACE_ANIM_BOOMERANG);
      delayWithFace(1000);
      runDancePose();                                     // pas de rythme : la danse d'avant
    }
  } else suiviDanse.fin = "arret";
  if (currentCommand == "dance") currentCommand = "";
  voix.finDanse();
}
