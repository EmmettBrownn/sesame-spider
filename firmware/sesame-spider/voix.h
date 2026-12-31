#pragma once
// Voix de Sesame : micro, haut-parleur, bouton du dessus et liaison avec la page « Parler ».
// Tout tourne dans sa propre tâche. Les mouvements restent dans loop() : on lui envoie des ordres par une file.
#include <M5Unified.h>
#include <esp_http_server.h>
#include <freertos/stream_buffer.h>
#include <freertos/idf_additions.h>
#include <atomic>
#include <new>
#include "tempo.h"

struct Ordre { char type; char nom[23]; uint32_t ms; };   // M mouvement, V visage, S stop, T fin de parole, A page absente
extern QueueHandle_t fileOrdres;
bool voixEnvoyerOrdre(char type, const char* nom = "", uint32_t ms = 0);

enum EtatVoix { VOIX_REPOS, VOIX_ECOUTE, VOIX_PAROLE, VOIX_MUSIQUE };   // MUSIQUE : le micro sert à trouver le rythme

class Voix {
 public:
  static const int BOUTON = 41;
  static const uint32_t MICRO_HZ = 16000, SON_HZ = 24000;
  static const size_t RESERVE = 256 * 1024;      // environ 5 s de son d'avance

  std::atomic<int> etat{VOIX_REPOS};
  char jeton[17] = "";
  std::atomic<int> batterie{-1};

  // ---- Danse : loop() demande, la tâche voix écoute ----
  // Ordre de priorité : la voix de Sesame, puis l'écoute de la musique, puis la conversation.
  std::atomic<bool> danse{false};       // une danse est en cours : la conversation attend
  std::atomic<bool> oreille{false};     // le micro doit écouter la musique maintenant
  std::atomic<int> danseInfo{0};        // dit à la page : 0 fini, 1 écoute, -1 pas de rythme, sinon battements par minute
  Tempo* tempo = nullptr;

  void ecouterMusique() { blocs = 0; oreille = true; }
  void finMusique() { oreille = false; }
  void finDanse() { oreille = false; danse = false; danseInfo = 0; }
  // Durée de musique utilisable, 0 tant que le micro n'est pas prêt.
  float musiqueMs() const { return etat == VOIX_MUSIQUE && blocs >= 12 ? tempo->dureeMs() : 0; }
  // Passe du temps « échantillons » au temps de millis(), d'après l'heure d'arrivée des blocs.
  double versMillis(double ms) {
    portENTER_CRITICAL(&verrou);
    double n = poids, x = sx, y = sy, xx = sxx, xy = sxy, d = depart;
    portEXIT_CRITICAL(&verrou);
    pente = (n * xy - x * y) / (n * xx - x * x);
    if (!(pente > 0.97 && pente < 1.03)) pente = 1;
    return d + (y - pente * x) / n + pente * ms;
  }
  float dureeMesure() const { return pente * 1000.0 * Tempo::PAS / Tempo::HZ; }
  // L'inverse, compté en mesures de 10 ms.
  float versMesures(double t) { double zero = versMillis(0); return (t - zero) / pente * Tempo::HZ / 1000 / Tempo::PAS; }

  bool commencer() {
    pinMode(BOUTON, INPUT);
    tampon = xStreamBufferCreateWithCaps(RESERVE, 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!tampon) return false;
    void* place = heap_caps_malloc(sizeof(Tempo), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!place) return false;
    tempo = new (place) Tempo();
    nouveauJeton();
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    c.server_port = 81;
    c.ctrl_port = 32769;
    c.max_open_sockets = 3;
    c.lru_purge_enable = true;
    c.stack_size = 6144;
    c.global_user_ctx = this;
    c.global_user_ctx_free_fn = [](void*) {};
    c.close_fn = fermeture;
    if (httpd_start(&serveur, &c) != ESP_OK) return false;
    httpd_uri_t u = {};
    u.uri = "/voix"; u.method = HTTP_GET; u.handler = reception; u.user_ctx = this; u.is_websocket = true;
    httpd_register_uri_handler(serveur, &u);
    return xTaskCreatePinnedToCore([](void* p) { ((Voix*)p)->tache(); }, "voix", 8192, this, 3, nullptr, 0) == pdPASS;
  }

  bool pageConnectee() const { return client >= 0; }

  void nouveauJeton() { snprintf(jeton, sizeof(jeton), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random()); }

 private:
  httpd_handle_t serveur = nullptr;
  StreamBufferHandle_t tampon = nullptr;
  std::atomic<int> client{-1};
  std::atomic<int> voulu{VOIX_REPOS};
  std::atomic<bool> finRecue{false}, vider{false};
  std::atomic<uint32_t> derniereVie{0}, octetsJoues{0};
  uint8_t recu[4096];
  static const size_t N_MIC = 640, N_SON = 960;   // 40 ms chacun
  int16_t mic[3][N_MIC], son[3][N_SON];

  // ---- Réception (tâche du serveur) ----
  static esp_err_t reception(httpd_req_t* r) { return ((Voix*)r->user_ctx)->recevoir(r); }
  static void fermeture(httpd_handle_t h, int fd) {
    Voix* v = (Voix*)httpd_get_global_user_ctx(h);
    if (v) v->oublier(fd);
    close(fd);
  }
  void oublier(int fd) {
    int attendu = fd;
    if (client.compare_exchange_strong(attendu, -1)) {   // la page est partie : on se tait et on s'arrête
      voulu = VOIX_REPOS; vider = true;
      voixEnvoyerOrdre('S');
    }
  }

  esp_err_t recevoir(httpd_req_t* r) {
    if (r->method == HTTP_GET) return ESP_OK;             // ouverture de la liaison
    httpd_ws_frame_t f = {};
    if (httpd_ws_recv_frame(r, &f, 0) != ESP_OK || f.len >= sizeof(recu)) return ESP_FAIL;
    f.payload = recu;
    if (f.len && httpd_ws_recv_frame(r, &f, sizeof(recu) - 1) != ESP_OK) return ESP_FAIL;
    recu[f.len] = 0;
    int fd = httpd_req_to_sockfd(r);
    if (f.type == HTTPD_WS_TYPE_TEXT && !strncmp((char*)recu, "jeton ", 6)) {
      if (strcmp((char*)recu + 6, jeton)) return ESP_FAIL;
      int ancien = client.exchange(fd);
      if (ancien >= 0 && ancien != fd) httpd_sess_trigger_close(serveur, ancien);  // une seule page à la fois
      derniereVie = millis();
      voulu = VOIX_REPOS; vider = true;
      return ESP_OK;
    }
    if (fd != client) return ESP_FAIL;                    // pas de jeton : on coupe
    derniereVie = millis();
    if (f.type == HTTPD_WS_TYPE_BINARY) {
      if (etat == VOIX_PAROLE && voulu == VOIX_PAROLE && !vider) xStreamBufferSend(tampon, recu, f.len & ~1u, 0);
      return ESP_OK;
    }
    if (f.type != HTTPD_WS_TYPE_TEXT) return ESP_OK;
    char* mot = (char*)recu; char* arg = strchr(mot, ' ');
    if (arg) *arg++ = 0; else arg = mot + f.len;
    if (!strcmp(mot, "ecoute")) voulu = VOIX_ECOUTE;
    else if (!strcmp(mot, "coupe")) { if (voulu == VOIX_ECOUTE) voulu = VOIX_REPOS; }
    else if (!strcmp(mot, "parle")) { vider = true; finRecue = false; voulu = VOIX_PAROLE; }
    else if (!strcmp(mot, "fin")) finRecue = true;
    else if (!strcmp(mot, "stop")) { vider = true; voulu = VOIX_REPOS; voixEnvoyerOrdre('S'); }
    else if (!strcmp(mot, "arret")) voixEnvoyerOrdre('S');   // les pattes seulement, la voix continue
    else if (!strcmp(mot, "volume")) M5.Speaker.setVolume(constrain(atoi(arg), 0, 255));
    else if (!strcmp(mot, "mvt") && estPose(arg)) voixEnvoyerOrdre('M', arg);
    else if (!strcmp(mot, "tete") && strlen(arg) < 23) voixEnvoyerOrdre('V', arg);
    else if (!strcmp(mot, "marche")) {
      char* duree = strchr(arg, ' ');
      if (duree) *duree++ = 0;
      if (estMarche(arg)) voixEnvoyerOrdre('M', arg, dureeMarche(duree ? atol(duree) : 0));
    }
    return ESP_OK;
  }

  // ---- Envoi (tâche voix seulement) ----
  bool envoyer(httpd_ws_type_t type, const void* d, size_t n) {
    int fd = client;
    if (fd < 0) return false;
    httpd_ws_frame_t f = {};
    f.type = type; f.payload = (uint8_t*)d; f.len = n; f.final = true;
    if (httpd_ws_send_frame_async(serveur, fd, &f) == ESP_OK) return true;
    httpd_sess_trigger_close(serveur, fd);
    oublier(fd);
    return false;
  }
  void dire(const char* fmt, long v) {
    char t[40];
    envoyer(HTTPD_WS_TYPE_TEXT, t, snprintf(t, sizeof(t), fmt, v));
  }

  // ---- Changement micro / haut-parleur : jamais les deux en même temps ----
  void passer(int e) {
    if (etat == VOIX_ECOUTE || etat == VOIX_MUSIQUE) M5.Mic.end();
    if (etat == VOIX_PAROLE) { M5.Speaker.stop(); M5.Speaker.end(); }
    if (e == VOIX_ECOUTE || e == VOIX_MUSIQUE) {
      if (e == VOIX_MUSIQUE) { tempo->vider(); blocs = 0; chauffe = 0; }
      if (!M5.Mic.begin()) { if (e == VOIX_ECOUTE) voulu = VOIX_REPOS; oreille = false; e = VOIX_REPOS; }
      else for (iMic = 0; iMic < 2; iMic++) M5.Mic.record(mic[iMic], N_MIC, MICRO_HZ);
      lireMic = 0;
    } else if (e == VOIX_PAROLE) {
      if (!M5.Speaker.begin()) e = voulu = VOIX_REPOS;
      amorce = false; iSon = 0;
    }
    etat = e;
    dire("etat %ld", e == VOIX_MUSIQUE ? VOIX_REPOS : e);          // la page n'a pas à savoir que le micro sert à la danse
  }
  int iMic = 0, lireMic = 0, iSon = 0;
  bool amorce = false;

  void ecouter() {
    // 2 blocs en attente en permanence ; un bloc fini est envoyé, puis redemandé
    if (M5.Mic.isRecording() >= 2) return;
    if (!envoyer(HTTPD_WS_TYPE_BINARY, mic[lireMic], sizeof(mic[0]))) return;
    lireMic = (lireMic + 1) % 3;
    M5.Mic.record(mic[iMic], N_MIC, MICRO_HZ);
    iMic = (iMic + 1) % 3;
  }

  // Le micro met jusqu'à une seconde à se réveiller et ne donne alors que du vide : on attend le vrai son.
  void ecouterRythme() {
    if (M5.Mic.isRecording() >= 2) return;
    uint32_t t = millis();
    int16_t* bloc = mic[lireMic];
    lireMic = (lireMic + 1) % 3;
    M5.Mic.record(mic[iMic], N_MIC, MICRO_HZ);           // d'abord relancer : aucun trou dans le son
    iMic = (iMic + 1) % 3;
    if (chauffe < 4) {
      int16_t mini = 32767, maxi = -32768;
      for (size_t i = 0; i < N_MIC; i++) { if (bloc[i] < mini) mini = bloc[i]; if (bloc[i] > maxi) maxi = bloc[i]; }
      if (maxi - mini > 2) chauffe++;
      return;
    }
    tempo->ajouter(bloc, N_MIC);
    portENTER_CRITICAL(&verrou);
    if (!blocs) { depart = t; sx = sy = sxx = sxy = poids = 0; }
    double x = (blocs + 1) * (1000.0 * N_MIC / MICRO_HZ), y = (double)(uint32_t)(t - depart);
    const double oubli = 0.995;                          // les blocs de plus de 10 s comptent de moins en moins
    poids = poids * oubli + 1; sx = sx * oubli + x; sy = sy * oubli + y; sxx = sxx * oubli + x * x; sxy = sxy * oubli + x * y;
    blocs = blocs + 1;
    portEXIT_CRITICAL(&verrou);
  }
  std::atomic<int> blocs{0};
  int chauffe = 0;
  uint32_t depart = 0;
  double sx = 0, sy = 0, sxx = 0, sxy = 0, poids = 0, pente = 1;
  portMUX_TYPE verrou = portMUX_INITIALIZER_UNLOCKED;

  void parler() {
    size_t dispo = xStreamBufferBytesAvailable(tampon);
    if (!amorce && dispo < SON_HZ * 2 / 5 && !finRecue) return;   // 200 ms d'avance avant de commencer
    amorce = true;
    if (M5.Speaker.isPlaying(0) >= 2) return;
    if (dispo >= sizeof(son[0]) || (finRecue && dispo)) {
      size_t n = xStreamBufferReceive(tampon, son[iSon], sizeof(son[0]), 0);
      octetsJoues += n;
      M5.Speaker.playRaw(son[iSon], n / 2, SON_HZ, false, 1, 0);
      iSon = (iSon + 1) % 3;
    } else if (finRecue && !M5.Speaker.isPlaying(0)) {
      vTaskDelay(pdMS_TO_TICKS(150));                             // laisse sortir la fin du son
      voulu = VOIX_REPOS;
      voixEnvoyerOrdre('T');
      finDite = true;
    } else if (!dispo) amorce = false;                            // réseau trop lent : on refait une petite avance
  }
  bool finDite = false;

  void tache() {
    bool avant = false; uint32_t depuis = 0, dernierTic = 0, dernierLu = 0;
    bool page = false; int infoDite = 0;
    for (;;) {
      uint32_t t = millis();
      if (pageConnectee() != page) {
        page = pageConnectee();
        if (page) { octetsJoues = 0; dire("pret %ld", batterie); }
      }
      if (vider.exchange(false)) {
        uint8_t j[256]; while (xStreamBufferReceive(tampon, j, sizeof(j), 0)) {}
        if (etat == VOIX_PAROLE) { M5.Speaker.stop(); amorce = false; }
        octetsJoues = 0;
      }
      int e = voulu;
      if (danse && e != VOIX_PAROLE) e = oreille ? VOIX_MUSIQUE : VOIX_REPOS;
      int info = danseInfo;
      if (info != infoDite) { infoDite = info; dire("danse %ld", info); }
      if (e != etat) passer(e);
      if (finDite) { finDite = false; dire("finparole %ld", 0); }
      if (etat == VOIX_ECOUTE) ecouter();
      if (etat == VOIX_MUSIQUE) ecouterRythme();
      if (etat == VOIX_PAROLE) {
        parler();
        if (t - dernierLu > 100) { dernierLu = t; dire("lu %ld", (long)octetsJoues.load()); }
      }
      if (page && t - dernierTic > 1000) {
        dernierTic = t;
        dire("tic %ld", batterie);
        if (t - derniereVie > 6000 && (int32_t)(t - derniereVie) > 0) {   // la page ne répond plus
          int fd = client;
          if (fd >= 0) { httpd_sess_trigger_close(serveur, fd); oublier(fd); }
        }
      }
      bool appui = digitalRead(BOUTON) == LOW;
      if (appui != avant && t - depuis > 60) {
        avant = appui; depuis = t;
        if (appui) {
          if (danse) voixEnvoyerOrdre('S');              // pendant une danse, le bouton l'arrête
          else if (page) dire("bouton %ld", etat); else voixEnvoyerOrdre('A');
        }
      }
      vTaskDelay(pdMS_TO_TICKS(5));
    }
  }
};
