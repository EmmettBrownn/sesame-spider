// Page servie par le robot : le navigateur remplace la partie Android de l'appli (window.Natif).
window.WEB = true;
window.Natif = (() => {
  const prise = {}, plus = (n, ...a) => setTimeout(() => window.natif[n](...a), 0);
  const GOOGLE = 'wss://generativelanguage.googleapis.com/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=';
  const fermer = nom => { const w = prise[nom]; delete prise[nom]; if (w) { w.onopen = w.onmessage = w.onclose = null; w.close(); } };
  return {
    chercher() { fetch('/api/status', { signal: AbortSignal.timeout(4000), cache: 'no-store' }).then(r => r.ok || r.status === 401).catch(() => false).then(ok => plus(ok ? 'trouve' : 'introuvable')); },
    async demander(id, methode, chemin, corps) {
      const c = new AbortController(), t = setTimeout(() => c.abort(), 4000); let code = 0, texte = '';
      try { const r = await fetch(chemin, methode === 'POST' ? { method: 'POST', body: corps, headers: { 'Content-Type': 'application/json' }, signal: c.signal } : { signal: c.signal, cache: 'no-store' }); texte = await r.text(); code = r.status; } catch (x) {}
      clearTimeout(t); window.natif.reponse(id, code, texte);
    },
    ouvrir(nom) {
      fermer(nom); let w;
      try { w = new WebSocket(nom === 'google' ? GOOGLE + encodeURIComponent(lire('cle', '')) : 'ws://' + location.hostname + ':81/voix'); } catch (x) { return plus('ferme', nom, 0, ''); }
      prise[nom] = w; w.binaryType = 'arraybuffer';
      w.onopen = () => window.natif.ouvert(nom);
      w.onmessage = e => typeof e.data === 'string' ? window.natif.texte(nom, e.data)
        : nom === 'google' ? window.natif.texte(nom, new TextDecoder().decode(e.data)) : window.natif.son(nom, octetsB64(new Uint8Array(e.data)));
      w.onclose = e => { if (prise[nom] === w) { delete prise[nom]; window.natif.ferme(nom, e.code, e.reason); } };
    },
    envoyer(nom, t) { if (prise[nom]?.readyState === 1) prise[nom].send(t); },
    envoyerSon(nom, b64) { if (prise[nom]?.readyState === 1) prise[nom].send(b64Octets(b64)); },
    fermer,
    secretConnu: nom => nom === 'code' || !!lire(nom, ''),       // le code est déjà connu du navigateur
    garderSecret(nom, v) { garder(nom, v); return lire(nom, '') === v; },
    vibrer() {}, page() { page('avance'); }, couleur() {},
  };
})();
