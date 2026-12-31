package fr.sesame.pilote;

import android.content.Context;
import android.content.SharedPreferences;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.NetworkRequest;
import android.net.nsd.NsdManager;
import android.net.nsd.NsdServiceInfo;
import java.net.InetAddress;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;

/** Trouve le robot sur le Wi-Fi : dernière adresse connue, nom sesame-robot.local, annonce du robot, puis son propre Wi-Fi. */
final class Recherche {
  interface Fin { void fini(boolean trouve); }
  private static final String NOM = "sesame-robot";
  private final Liaison liaison;
  private final SharedPreferences prefs;
  private final ConnectivityManager reseaux;
  private final NsdManager annonces;
  private final ExecutorService file = Executors.newSingleThreadExecutor(), essais = Executors.newCachedThreadPool();
  private volatile Network wifi;
  private final ConnectivityManager.NetworkCallback suivi = new ConnectivityManager.NetworkCallback() {
    @Override public void onAvailable(Network n) { wifi = n; liaison.parReseau(n.getSocketFactory()); }
    @Override public void onLost(Network n) { if (n.equals(wifi)) { wifi = null; liaison.parReseau(null); } }
  };

  Recherche(Context c, Liaison l) {
    liaison = l; prefs = c.getSharedPreferences("robot", Context.MODE_PRIVATE);
    reseaux = c.getSystemService(ConnectivityManager.class); annonces = c.getSystemService(NsdManager.class);
    // Sans demander Internet : le Wi-Fi du robot n'en a pas.
    reseaux.requestNetwork(new NetworkRequest.Builder().addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
        .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET).build(), suivi);
  }
  void fermer() { reseaux.unregisterNetworkCallback(suivi); file.shutdownNow(); essais.shutdownNow(); }

  void chercher(Fin fin) {
    file.execute(() -> {
      boolean ok = essayer(ip(prefs.getString("ip", null))) || essayer(parNom()) || essayer(parAnnonce()) || essayer(ip("192.168.4.1"));
      if (ok) prefs.edit().putString("ip", liaison.adresse()).apply();
      fin.fini(ok);
    });
  }
  private boolean essayer(InetAddress ip) { return ip != null && liaison.verifier(ip); }
  private static InetAddress ip(String t) { try { return t == null ? null : InetAddress.getByName(t); } catch (Exception e) { return null; } }

  private InetAddress parNom() {
    Network n = wifi;
    Future<InetAddress> f = essais.submit(() -> n != null ? n.getByName(NOM + ".local") : InetAddress.getByName(NOM + ".local"));
    try { return f.get(2500, TimeUnit.MILLISECONDS); } catch (Exception e) { f.cancel(true); return null; }
  }

  @SuppressWarnings("deprecation")
  private InetAddress parAnnonce() {
    AtomicReference<InetAddress> ip = new AtomicReference<>(); CountDownLatch fini = new CountDownLatch(1);
    NsdManager.DiscoveryListener e = new NsdManager.DiscoveryListener() {
      @Override public void onServiceFound(NsdServiceInfo s) {
        if (!s.getServiceName().startsWith(NOM)) return;
        annonces.resolveService(s, new NsdManager.ResolveListener() {
          @Override public void onServiceResolved(NsdServiceInfo r) { ip.set(r.getHost()); fini.countDown(); }
          @Override public void onResolveFailed(NsdServiceInfo r, int code) { fini.countDown(); }
        });
      }
      @Override public void onStartDiscoveryFailed(String t, int code) { fini.countDown(); }
      @Override public void onStopDiscoveryFailed(String t, int code) {}
      @Override public void onDiscoveryStarted(String t) {}
      @Override public void onDiscoveryStopped(String t) {}
      @Override public void onServiceLost(NsdServiceInfo s) {}
    };
    try { annonces.discoverServices("_http._tcp", NsdManager.PROTOCOL_DNS_SD, e); fini.await(4, TimeUnit.SECONDS); }
    catch (Exception x) { return null; }
    try { annonces.stopServiceDiscovery(e); } catch (IllegalArgumentException x) { /* jamais démarrée */ }
    return ip.get();
  }
}
