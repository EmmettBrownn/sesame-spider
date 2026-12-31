package fr.sesame.pilote;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Insets;
import android.net.Uri;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.HapticFeedbackConstants;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.LinearLayout;
import org.json.JSONObject;

/** L'interface est dans assets/www ; cette classe la montre et lui prête le réseau et le coffre. */
public final class Ecran extends Activity implements Liaison.Sortie {
  private static long dernierePanne = -60000;
  private WebView vue;
  private View haut, bas;
  private Coffre coffre;
  private Liaison liaison;
  private Recherche recherche;

  @Override protected void onCreate(Bundle etat) {
    super.onCreate(etat);
    getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    coffre = new Coffre(this); liaison = new Liaison(this, coffre); recherche = new Recherche(this, liaison);

    // Deux bandes de couleur sous la barre d'état et la barre de navigation, la page entre les deux.
    LinearLayout pile = new LinearLayout(this); pile.setOrientation(LinearLayout.VERTICAL);
    haut = new View(this); bas = new View(this); vue = new WebView(this);
    haut.setBackgroundColor(getColor(R.color.fond)); bas.setBackgroundColor(Color.WHITE);
    pile.addView(haut, new LinearLayout.LayoutParams(-1, 0)); pile.addView(vue, new LinearLayout.LayoutParams(-1, 0, 1)); pile.addView(bas, new LinearLayout.LayoutParams(-1, 0));
    getWindow().setDecorFitsSystemWindows(false);
    WindowManager.LayoutParams f = getWindow().getAttributes(); f.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS; getWindow().setAttributes(f);
    pile.setOnApplyWindowInsetsListener((v, i) -> {
      Insets b = i.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout()), clavier = i.getInsets(WindowInsets.Type.ime());
      hauteur(haut, b.top); hauteur(bas, Math.max(b.bottom, clavier.bottom)); v.setPadding(b.left, 0, b.right, 0);
      return WindowInsets.CONSUMED;
    });

    WebSettings s = vue.getSettings();
    s.setJavaScriptEnabled(true); s.setDomStorageEnabled(true); s.setAllowContentAccess(false); s.setTextZoom(100);
    vue.setVerticalScrollBarEnabled(false); vue.setOverScrollMode(View.OVER_SCROLL_NEVER);
    vue.setBackgroundColor(getColor(R.color.fond));
    vue.setWebViewClient(new WebViewClient() {
      @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return true; }   // seule la page de l'appli
      // Si Android tue l'affichage (mémoire pleine), on arrête le robot et on rouvre l'écran au lieu de planter.
      @Override public boolean onRenderProcessGone(WebView v, RenderProcessGoneDetail d) {
        liaison.demander(0, "GET", "/cmd?stop=1", "");
        long t = SystemClock.elapsedRealtime(); boolean encore = t - dernierePanne < 20000; dernierePanne = t;
        if (encore) finish(); else recreate();
        return true;
      }
    });
    vue.addJavascriptInterface(new Natif(), "Natif");
    setContentView(pile);
    vue.loadUrl("file:///android_asset/www/index.html");
  }
  private static void hauteur(View v, int h) { v.getLayoutParams().height = h; v.requestLayout(); }

  @Override protected void onStop() { js("pause()"); super.onStop(); }
  @Override protected void onStart() { super.onStart(); if (vue != null) js("reprise()"); }
  @Override protected void onDestroy() { recherche.fermer(); liaison.fermer("robot"); liaison.fermer("google"); vue.destroy(); vue = null; super.onDestroy(); }

  private void js(String appel) { runOnUiThread(() -> { if (vue != null) vue.evaluateJavascript("window.natif&&natif." + appel, null); }); }
  private static String q(String t) { return JSONObject.quote(t); }

  @Override public void reponse(int id, int code, String t) { js("reponse(" + id + "," + code + "," + q(t) + ")"); }
  @Override public void ouvert(String nom) { js("ouvert(" + q(nom) + ")"); }
  @Override public void texte(String nom, String t) { js("texte(" + q(nom) + "," + q(t) + ")"); }
  @Override public void son(String nom, String b64) { js("son(" + q(nom) + ",'" + b64 + "')"); }
  @Override public void ferme(String nom, int code, String raison) { js("ferme(" + q(nom) + "," + code + "," + q(raison) + ")"); }

  /** Ce que la page peut demander. Les secrets entrent, mais ne ressortent jamais vers la page. */
  public final class Natif {
    @JavascriptInterface public void chercher() { recherche.chercher(ok -> js(ok ? "trouve()" : "introuvable()")); }
    @JavascriptInterface public void demander(int id, String methode, String chemin, String corps) { liaison.demander(id, methode, chemin, corps); }
    @JavascriptInterface public void ouvrir(String nom) { liaison.ouvrir(nom); }
    @JavascriptInterface public void envoyer(String nom, String t) { liaison.envoyer(nom, t); }
    @JavascriptInterface public void envoyerSon(String nom, String b64) { liaison.envoyerSon(nom, b64); }
    @JavascriptInterface public void fermer(String nom) { liaison.fermer(nom); }
    @JavascriptInterface public boolean secretConnu(String nom) { return coffre.connu(nom); }
    @JavascriptInterface public boolean garderSecret(String nom, String v) { return coffre.garder(nom, v); }
    @JavascriptInterface public void vibrer() { runOnUiThread(() -> { if (vue != null) vue.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP); }); }
    @JavascriptInterface public void page() {
      String ip = liaison.adresse();
      runOnUiThread(() -> { try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("http://" + (ip == null ? "sesame-robot.local" : ip) + "/avance"))); } catch (RuntimeException e) { /* pas de navigateur */ } });
    }
    @JavascriptInterface public void couleur(String fond, String feuille, boolean sombre) {
      runOnUiThread(() -> {
        haut.setBackgroundColor(Color.parseColor(fond)); bas.setBackgroundColor(Color.parseColor(feuille));
        WindowInsetsController c = getWindow().getInsetsController(); int m = WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS;
        if (c != null) c.setSystemBarsAppearance(sombre ? 0 : m, m);
      });
    }
  }
}
