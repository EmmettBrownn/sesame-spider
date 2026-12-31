#pragma once
// Trouve le tempo et l'instant des battements dans le son du micro.
// Aucun accès au matériel ici : ce fichier se teste aussi sur ordinateur.
//  1. Toutes les 10 ms, on mesure de combien le son vient d'augmenter, bande par bande : c'est « l'attaque ».
//  2. On cherche l'écart entre deux battements qui fait le mieux coïncider les attaques.
//  3. On cale une grille régulière sur les attaques pour savoir QUAND tombe chaque battement.
#include <math.h>
#include <stdint.h>
#include <string.h>

struct Battement {
  float periodeMs = 0;     // temps entre deux battements
  float instantMs = 0;     // un battement, compté depuis le premier échantillon reçu
  float clarte = 0;        // 0 = aucun rythme, 1 = métronome parfait
  float bpm() const { return periodeMs > 0 ? 60000.0f / periodeMs : 0; }
};

struct Bruit { float a, b; };          // les pattes ont bougé de la mesure a à la mesure b : ce son ne compte pas
struct Calage { float ecart = 0, contraste = 0; };   // écart au vrai battement (en mesures) et sûreté du rythme

class Tempo {
 public:
  static const int HZ = 16000, PAS = 160, N = 512, BANDES = 14;   // une mesure toutes les 10 ms
  static const int TRAMES = 1600, FENETRE = 800;                  // 16 s gardées (les plus vieilles s'effacent), 8 s analysées
  static const int SUIVI = 1000;                                  // 10 s pour rester calé pendant la danse
  static constexpr float PERIODE_MIN = 40, PERIODE_MAX = 86;      // 150 à 70 battements par minute
  static constexpr float RETARD_MS = -4;                          // réglage trouvé par les tests (attaques connues à la milliseconde)

  Tempo() {
    for (int i = 0; i < N; i++) fen[i] = 0.5f - 0.5f * cosf(2 * (float)M_PI * i / N);
    for (int i = 0; i < N / 2; i++) { co[i] = cosf(2 * (float)M_PI * i / N); si[i] = -sinf(2 * (float)M_PI * i / N); }
    for (int b = 0; b <= BANDES; b++) borne[b] = (int)(120.0f * powf(7000.0f / 120.0f, (float)b / BANDES) * N / HZ + 0.5f);
    for (int b = 1; b <= BANDES; b++) if (borne[b] <= borne[b - 1]) borne[b] = borne[b - 1] + 1;
    vider();
  }

  void vider() { nSon = 0; nb = 0; premiere = true; }
  float dureeMs() const { return nb * 1000.0f * PAS / HZ; }

  void ajouter(const int16_t* s, size_t n) {
    while (n) {
      size_t k = (size_t)(N - nSon) < n ? (size_t)(N - nSon) : n;
      memcpy(son + nSon, s, k * 2);
      nSon += k; s += k; n -= k;
      if (nSon == N) {
        env[nb % TRAMES] = attaque(); niv[nb % TRAMES] = niveauSon; nb = nb + 1;
        memmove(son, son + PAS, (N - PAS) * 2);
        nSon = N - PAS;
      }
    }
  }

  // attendu : période déjà connue en ms (0 = inconnue) ; on ne cherche alors qu'autour d'elle.
  // depuis : première mesure à prendre en compte.
  Battement analyser(float attendu = 0, int depuis = 0) {
    Battement r;
    int total = nb;                                  // le son peut continuer d'arriver pendant le calcul
    int deb = total > FENETRE ? total - FENETRE : 0;
    if (deb < depuis) deb = depuis;
    int n = total - deb;
    if (n < 250) return r;
    // Attaques au-dessus de la moyenne des 0,8 s voisines, puis léger lissage
    float som = 0; int a = 0, b = 0;
    for (int i = 0; i < n; i++) {
      while (b < n && b <= i + 40) som += env[(deb + b++) % TRAMES];
      while (a < i - 40) som -= env[(deb + a++) % TRAMES];
      float x = env[(deb + i) % TRAMES] - som / (b - a);
      tmp[i] = x > 0 ? x : 0;
    }
    float moy = 0;
    for (int i = 0; i < n; i++) {
      float g = i ? tmp[i - 1] : 0, d = i + 1 < n ? tmp[i + 1] : 0;
      lis[i] = 0.25f * g + 0.5f * tmp[i] + 0.25f * d;
      moy += lis[i];
    }
    moy /= n;
    float ac0 = 0;
    for (int i = 0; i < n; i++) { lis[i] -= moy; ac0 += lis[i] * lis[i]; }
    ac0 /= n;
    if (ac0 < 1e-9f) return r;
    // Ressemblance de la courbe avec elle-même, décalée de j trames
    int jMax = n / 2 < MAXDEC ? n / 2 : MAXDEC - 1;
    for (int j = 0; j <= jMax; j++) {
      float s = 0;
      for (int i = 0; i + j < n; i++) s += lis[i] * lis[i + j];
      ac[j] = s / (n - j) / ac0;
    }
    float pMin = PERIODE_MIN, pMax = PERIODE_MAX;
    if (attendu > 0) { float p = attendu * HZ / 1000.0f / PAS; pMin = p * 0.96f; pMax = p * 1.04f; }
    float mieux = -1e9f, P = 0;
    for (float p = pMin; p <= pMax; p += 0.1f) {
      float s = 0, poids = 0;
      for (int k = 1; k <= 4 && k * p < jMax - 1; k++) { s += lireAc(k * p); poids += 1; }
      if (!poids) continue;
      s /= poids;
      float o = log2f(p / 52.0f);                    // légère préférence vers 115 battements par minute
      if (attendu <= 0) s *= expf(-0.5f * o * o / (0.6f * 0.6f));
      if (s > mieux) { mieux = s; P = p; }
    }
    if (P <= 0) return r;
    // Grille régulière : période fine et phase ensemble
    float best = -1e9f, bp = P, bf = 0;
    for (float p = P * 0.985f; p <= P * 1.015f; p += P * 0.001f)
      for (float f = 0; f < p; f += 1.0f) {
        float s = grille(p, f, n);
        if (s > best) { best = s; bp = p; bf = f; }
      }
    float f0 = bf;
    for (float f = f0 - 1; f <= f0 + 1; f += 0.2f) { float s = grille(bp, f, n); if (s > best) { best = s; bf = f; } }
    r.periodeMs = bp * PAS * 1000.0f / HZ;
    float c = 0; int nc = 0;
    for (int k = 1; k <= 4 && k * bp < jMax - 1; k++) { c += lireAc(k * bp); nc++; }
    r.clarte = nc ? c / nc : 0;
    // Dernier battement de la fenêtre, au milieu de sa trame de mesure
    float dernier = bf + floorf((n - 1 - bf) / bp) * bp;
    r.instantMs = ((deb + dernier) * PAS + N / 2) * 1000.0f / HZ - RETARD_MS;
    return r;
  }

  // ---- Pendant la danse : on n'utilise que les instants où les pattes se taisent ----
  // battement et periode sont en mesures. Rend l'écart entre la danse et la musique.
  Calage suivre(float battement, float periode, const Bruit* bruits, int nBruits) {
    Calage r;
    int total = nb, deb = total > SUIVI ? total - SUIVI : 0, n = total - deb, np = 0;
    if (n < 300) return r;
    masquer(deb, n, bruits, nBruits);
    // Attaques au-dessus de la moyenne voisine, sans les instants bruyants
    float som = 0, moy = 0; int a = 0, b = 0, k = 0;
    for (int i = 0; i < n; i++) {
      while (b < n && b <= i + 40) { if (net[b]) { som += env[(deb + b) % TRAMES]; k++; } b++; }
      while (a < i - 40) { if (net[a]) { som -= env[(deb + a) % TRAMES]; k--; } a++; }
      float x = net[i] && k ? env[(deb + i) % TRAMES] - som / k : 0;
      tmp[i] = x > 0 ? x : 0;
    }
    for (int i = 0; i < n; i++) {
      if (net[i] && i && i + 1 < n && net[i - 1] && net[i + 1]) lis[i] = 0.25f * tmp[i - 1] + 0.5f * tmp[i] + 0.25f * tmp[i + 1];
      else { lis[i] = tmp[i]; }
      if (net[i]) { moy += lis[i]; np++; }
    }
    if (np < 60) return r;
    moy /= np;
    float var = 0;
    for (int i = 0; i < n; i++) if (net[i]) { lis[i] -= moy; var += lis[i] * lis[i]; }
    float ect = sqrtf(var / np);
    if (ect < 1e-6f) return r;
    float mieux = -1e9f, marge = periode * 0.15f, demi = periode / 2;
    float premier = battement - deb - floorf((battement - deb) / demi) * demi;     // demi-temps dans [0, demi[
    int rang = (int)floorf((battement - deb) / demi + 0.01f);                      // pair ou impair : temps ou contretemps
    for (float d = -marge; d <= marge; d += 0.5f) {
      float s = 0, p2 = 0; int j = 0;
      for (float x = premier + d; x < n - 1; x += demi, j++) {
        int i = (int)x;
        if (x < 0 || !net[i] || !net[i + 1]) continue;
        float w = (j - rang) % 2 == 0 ? 1 : 0.5f, u = x - i;
        s += w * (lis[i] * (1 - u) + lis[i + 1] * u); p2 += w * w;
      }
      if (p2 < 2) continue;
      s /= sqrtf(p2) * ect;
      if (s > mieux) { mieux = s; r.ecart = d; r.contraste = s; }
    }
    return r;
  }

  // Volume entendu (en décibels) depuis la mesure donnée, pattes immobiles. Rend faux s'il y a trop peu de son net.
  bool niveau(int depuis, const Bruit* bruits, int nBruits, float& db) {
    int total = nb, deb = depuis < 0 ? 0 : depuis;
    if (total - deb > FENETRE) deb = total - FENETRE;
    int n = total - deb, np = 0;
    if (n < 1) return false;
    masquer(deb, n, bruits, nBruits);
    float som = 0;
    for (int i = 0; i < n; i++) if (net[i]) { som += niv[(deb + i) % TRAMES]; np++; }
    if (np < 12) return false;
    db = som / np;
    return true;
  }

  float env[TRAMES], niv[TRAMES];
  volatile int nb;

 private:
  static const int MAXDEC = 360;
  int16_t son[N];
  int nSon;
  bool premiere;
  float fen[N], co[N / 2], si[N / 2], re[N], im[N], avant[BANDES];
  float tmp[SUIVI], lis[SUIVI], ac[MAXDEC];
  uint8_t net[SUIVI];
  float niveauSon = 0;

  void masquer(int deb, int n, const Bruit* bruits, int nBruits) {
    memset(net, 1, n);
    for (int j = 0; j < nBruits; j++) {
      int a = (int)floorf(bruits[j].a) - deb, b = (int)ceilf(bruits[j].b) - deb;
      for (int i = a < 0 ? 0 : a; i <= b && i < n; i++) net[i] = 0;
    }
  }
  int borne[BANDES + 1];

  float lireAc(float x) const { int i = (int)x; float u = x - i; return ac[i] * (1 - u) + ac[i + 1] * u; }

  float grille(float p, float f, int n) const {
    float s = 0; int k = 0;
    for (float x = f; x < n - 1; x += p) {
      if (x < 0) continue;
      int i = (int)x; float u = x - i;
      s += lis[i] * (1 - u) + lis[i + 1] * u; k++;
    }
    return k ? s / k : -1e9f;
  }

  void fft() {
    for (int i = 1, j = 0; i < N; i++) {
      int bit = N >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; }   // im vaut 0 partout au départ
    }
    for (int l = 2; l <= N; l <<= 1) {
      int d = l / 2, saut = N / l;
      for (int i = 0; i < N; i += l)
        for (int k = 0; k < d; k++) {
          float c = co[k * saut], s = si[k * saut];
          float xr = re[i + k + d] * c - im[i + k + d] * s, xi = re[i + k + d] * s + im[i + k + d] * c;
          re[i + k + d] = re[i + k] - xr; im[i + k + d] = im[i + k] - xi;
          re[i + k] += xr; im[i + k] += xi;
        }
    }
  }

  float attaque() {
    for (int i = 0; i < N; i++) { re[i] = son[i] * fen[i]; im[i] = 0; }
    fft();
    float total = 0, force = 0;
    for (int b = 0; b < BANDES; b++) {
      float e = 0;
      for (int k = borne[b]; k < borne[b + 1]; k++) e += re[k] * re[k] + im[k] * im[k];
      if (b >= 2) force += e;                        // au-dessus de 200 Hz : le ronflement ne compte pas
      e = logf(1.0f + sqrtf(e / (borne[b + 1] - borne[b])) / 300.0f);
      if (!premiere && e > avant[b]) total += e - avant[b];
      avant[b] = e;
    }
    premiere = false;
    niveauSon = 10 * log10f(1 + force);
    return total / BANDES;
  }
};

// Décide quand le rythme trouvé est assez sûr pour danser. À interroger toutes les 500 ms environ.
struct ChoixTempo {
  static constexpr float NET = 0.45f, FAIBLE = 0.20f, LIMITE_MS = 15000;
  float avant = 0; int accords = 0;
  // 1 : on danse. 0 : on écoute encore. -1 : pas de rythme.
  int juger(const Battement& b, float dureeMs) {
    bool pareil = avant > 0 && b.periodeMs > 0 && fabsf(b.periodeMs / avant - 1) < 0.03f;
    accords = pareil && b.clarte >= FAIBLE ? accords + 1 : 0;
    avant = b.periodeMs;
    if (dureeMs >= 4500 && b.clarte >= NET && accords >= 1) return 1;
    if (dureeMs >= 6500 && accords >= 3) return 1;
    return dureeMs >= LIMITE_MS ? -1 : 0;
  }
};
