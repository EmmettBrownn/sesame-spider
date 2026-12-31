package fr.sesame.pilote;

import java.io.IOException;
import java.net.InetAddress;
import java.nio.charset.StandardCharsets;
import java.util.Base64;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.TimeUnit;
import javax.net.SocketFactory;
import okhttp3.Call;
import okhttp3.Callback;
import okhttp3.ConnectionPool;
import okhttp3.Credentials;
import okhttp3.HttpUrl;
import okhttp3.MediaType;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.RequestBody;
import okhttp3.Response;
import okhttp3.WebSocket;
import okhttp3.WebSocketListener;
import okio.ByteString;

/** Réseau : ordres http au robot, liaison voix (port 81) et liaison Google. Sans Android, pour se tester sur ordinateur. */
final class Liaison {
  interface Sortie {
    void reponse(int id, int code, String texte);
    void ouvert(String nom);
    void texte(String nom, String t);
    void son(String nom, String b64);
    void ferme(String nom, int code, String raison);
  }
  interface Secrets { String lire(String nom); }

  static final String GOOGLE = "https://generativelanguage.googleapis.com/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent";

  private final Sortie sortie;
  private final Secrets secrets;
  private final String google;
  private final OkHttpClient base = new OkHttpClient.Builder().followRedirects(false).build();
  private volatile OkHttpClient robot;
  private volatile String adresse;                       // IP du robot, connue après verifier()
  private volatile int port = 80, portVoix = 81;
  private final Map<String, WebSocket> prises = new ConcurrentHashMap<>();

  Liaison(Sortie sortie, Secrets secrets) { this(sortie, secrets, GOOGLE); }
  Liaison(Sortie sortie, Secrets secrets, String google) { this.sortie = sortie; this.secrets = secrets; this.google = google; parReseau(null); }

  void ports(int http, int voix) { port = http; portVoix = voix; }   // pour les tests

  /** Le robot passe par le Wi-Fi, même quand Android préfère la 4G (Wi-Fi « Sesame » sans Internet). Google garde le réseau normal. */
  void parReseau(SocketFactory wifi) {
    // Le petit serveur du robot traite une connexion à la fois : on n'en garde aucune ouverte.
    OkHttpClient.Builder b = base.newBuilder().connectionPool(new ConnectionPool(0, 1, TimeUnit.SECONDS))
        .connectTimeout(1500, TimeUnit.MILLISECONDS).readTimeout(2500, TimeUnit.MILLISECONDS).callTimeout(3500, TimeUnit.MILLISECONDS)
        .retryOnConnectionFailure(false);
    if (wifi != null) b.socketFactory(wifi);
    robot = b.build();
  }

  private HttpUrl url(InetAddress ip, String chemin) { return new HttpUrl.Builder().scheme("http").host(ip.getHostAddress()).port(port).build().resolve(chemin); }

  /** Vrai si cette adresse est bien Sesame. Le code n'est jamais envoyé avant cette vérification. */
  boolean verifier(InetAddress ip) {
    try (Response r = robot.newCall(new Request.Builder().url(url(ip, "/api/status")).header("Connection", "close").build()).execute()) {
      String qui = r.header("WWW-Authenticate", "");
      boolean lui = r.code() == 401 ? qui.contains("realm=\"Sesame\"") : r.code() == 200 && r.body().string().contains("\"currentFace\"");
      if (lui) adresse = ip.getHostAddress();
      return lui;
    } catch (IOException | RuntimeException e) { return false; }
  }
  String adresse() { return adresse; }

  void demander(int id, String methode, String chemin, String corps) {
    String ip = adresse;
    if (ip == null || !chemin.startsWith("/")) { sortie.reponse(id, 0, ""); return; }
    HttpUrl u = new HttpUrl.Builder().scheme("http").host(ip).port(port).build().resolve(chemin);
    if (u == null || !u.host().equals(ip)) { sortie.reponse(id, 0, ""); return; }
    Request.Builder q = new Request.Builder().url(u).header("Connection", "close");
    String code = secrets.lire("code");
    if (code != null) q.header("Authorization", Credentials.basic("sesame", code));
    if (methode.equals("POST")) q.post(RequestBody.create(corps.getBytes(StandardCharsets.UTF_8), MediaType.get("application/json")));
    robot.newCall(q.build()).enqueue(new Callback() {
      @Override public void onFailure(Call c, IOException e) { sortie.reponse(id, 0, ""); }
      @Override public void onResponse(Call c, Response r) {
        int n = 0; String t = "";
        try (Response x = r) { t = x.body().string(); n = x.code(); } catch (IOException e) { t = ""; }
        sortie.reponse(id, n, t);
      }
    });
  }

  void ouvrir(String nom) {
    fermer(nom);
    OkHttpClient client; HttpUrl u;
    if (nom.equals("google")) {
      String cle = secrets.lire("cle");
      if (cle == null) { sortie.ferme(nom, 0, "il manque la clé"); return; }
      client = base; u = HttpUrl.get(google).newBuilder().addQueryParameter("key", cle).build();
    } else {
      if (adresse == null) { sortie.ferme(nom, 0, ""); return; }
      client = robot.newBuilder().callTimeout(0, TimeUnit.MILLISECONDS).readTimeout(8, TimeUnit.SECONDS).build();   // le robot parle chaque seconde
      u = new HttpUrl.Builder().scheme("http").host(adresse).port(portVoix).addPathSegment("voix").build();
    }
    synchronized (prises) { prises.put(nom, client.newWebSocket(new Request.Builder().url(u).build(), new Ecoute(nom))); }
  }

  private final class Ecoute extends WebSocketListener {
    final String nom;
    Ecoute(String nom) { this.nom = nom; }
    /** Une liaison déjà remplacée ou fermée par nous ne dit plus rien. */
    boolean vivante(WebSocket w) { synchronized (prises) { return prises.get(nom) == w; } }
    void finie(WebSocket w, int code, String raison) {
      synchronized (prises) { if (prises.get(nom) != w) return; prises.remove(nom); }
      sortie.ferme(nom, code, raison);
    }
    @Override public void onOpen(WebSocket w, Response r) { if (vivante(w)) sortie.ouvert(nom); }
    @Override public void onMessage(WebSocket w, String t) { if (vivante(w)) sortie.texte(nom, t); }
    @Override public void onMessage(WebSocket w, ByteString o) {
      if (!vivante(w)) return;
      if (nom.equals("google")) sortie.texte(nom, o.utf8()); else sortie.son(nom, o.base64());   // Google envoie son JSON en binaire
    }
    @Override public void onClosing(WebSocket w, int code, String raison) { w.close(1000, null); finie(w, code, raison); }
    @Override public void onFailure(WebSocket w, Throwable e, Response r) { finie(w, r == null ? 0 : r.code(), ""); }   // jamais le détail : il pourrait contenir la clé
  }

  void envoyer(String nom, String t) { WebSocket w = prises.get(nom); if (w != null) w.send(t); }
  void envoyerSon(String nom, String b64) { WebSocket w = prises.get(nom); if (w != null) w.send(ByteString.of(Base64.getDecoder().decode(b64))); }
  void fermer(String nom) {
    WebSocket w; synchronized (prises) { w = prises.remove(nom); }
    if (w != null && !w.close(1000, null)) w.cancel();
  }
}
