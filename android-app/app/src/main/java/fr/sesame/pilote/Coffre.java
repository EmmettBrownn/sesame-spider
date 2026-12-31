package fr.sesame.pilote;

import android.content.Context;
import android.content.SharedPreferences;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.util.Base64;
import java.nio.charset.StandardCharsets;
import java.security.KeyStore;
import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;

/** Code du robot et clé Google, chiffrés par le coffre-fort du téléphone. */
final class Coffre implements Liaison.Secrets {
  private static final String ALIAS = "sesame";
  private final SharedPreferences prefs;
  Coffre(Context c) { prefs = c.getSharedPreferences("coffre", Context.MODE_PRIVATE); }

  private static SecretKey cle() throws Exception {
    KeyStore k = KeyStore.getInstance("AndroidKeyStore"); k.load(null);
    SecretKey s = (SecretKey) k.getKey(ALIAS, null);
    if (s != null) return s;
    KeyGenerator g = KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore");
    g.init(new KeyGenParameterSpec.Builder(ALIAS, KeyProperties.PURPOSE_ENCRYPT | KeyProperties.PURPOSE_DECRYPT)
        .setBlockModes(KeyProperties.BLOCK_MODE_GCM).setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE).build());
    return g.generateKey();
  }

  synchronized boolean garder(String nom, String valeur) {
    try {
      Cipher c = Cipher.getInstance("AES/GCM/NoPadding"); c.init(Cipher.ENCRYPT_MODE, cle());
      String t = Base64.encodeToString(c.getIV(), Base64.NO_WRAP) + ":" + Base64.encodeToString(c.doFinal(valeur.getBytes(StandardCharsets.UTF_8)), Base64.NO_WRAP);
      return prefs.edit().putString(nom, t).commit();
    } catch (Exception e) { return false; }
  }
  boolean connu(String nom) { return prefs.contains(nom); }
  @Override public synchronized String lire(String nom) {
    String t = prefs.getString(nom, null); if (t == null) return null;
    try {
      String[] p = t.split(":"); Cipher c = Cipher.getInstance("AES/GCM/NoPadding");
      c.init(Cipher.DECRYPT_MODE, cle(), new GCMParameterSpec(128, Base64.decode(p[0], Base64.NO_WRAP)));
      return new String(c.doFinal(Base64.decode(p[1], Base64.NO_WRAP)), StandardCharsets.UTF_8);
    } catch (Exception e) { return null; }
  }
}
