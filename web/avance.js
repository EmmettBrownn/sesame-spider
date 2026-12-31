// Page du robot seulement : pattes, servos, Wi-Fi, manette de jeu.
document.body.classList.add('web');
if (matchMedia('(pointer:fine)').matches) $('aide').textContent = 'Garde le bouton de la souris appuyé, ou les flèches du clavier.';
$('f-code').remove(); $('i-cle').textContent = 'Elle reste dans ce navigateur, jamais dans le robot.'; $('i-page').textContent = 'Réglages du robot lui-même.';
$('p-reglages').insertAdjacentHTML('afterend', `<section id="p-avance" hidden>
  <button type="button" class="retour" id="av-retour"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="m15 6-6 6 6 6"/></svg>Réglages</button>
  <h2>Régler les pattes</h2>
  <p>Robot sur sa boîte, pattes dans le vide. Un appui vaut 1 degré.</p>
  <button type="button" id="av-debout">Mettre debout</button>
  <p id="av-info" role="status"></p>
  <span class="titre">Pieds (+ : vers l’extérieur)</span><div id="av-pieds" class="liste"></div>
  <span class="titre">Épaules (+ : vers l’avant)</span><div id="av-epaules" class="liste"></div>
  <button type="button" id="av-zero">Tout remettre à 0</button>
  <h2>Wi-Fi</h2>
  <p id="av-wifi" role="status">Vérification…</p>
  <button type="button" id="av-chercher">Chercher les réseaux</button>
  <form id="av-f-wifi"><label for="av-ssid">Nom du réseau</label><input id="av-ssid" list="av-reseaux" autocomplete="off" autocapitalize="none" spellcheck="false"><datalist id="av-reseaux"></datalist>
  <div id="av-trouves" class="liste"></div>
  <label for="av-pass">Mot de passe</label><input id="av-pass" type="password" autocomplete="off">
  <button class="gros">Se connecter</button></form>
  <button type="button" id="av-oublier">Oublier ce Wi-Fi</button>
  <h2>Mouvements</h2>
  <form id="av-f-reg"><label for="av-frameDelay">Durée d’un demi-pas (ms)</label><input id="av-frameDelay" type="number" min="1" max="1000">
  <label for="av-walkCycles">Nombre de pas</label><input id="av-walkCycles" type="number" min="1" max="50">
  <label for="av-motorCurrentDelay">Pause entre deux servos (ms)</label><input id="av-motorCurrentDelay" type="number" min="0" max="500">
  <button>Appliquer</button><small>Jusqu’à la prochaine extinction du robot.</small></form>
  <h2>Bouger un servo à la main</h2>
  <p>Robot sur sa boîte. Le servo suit quand tu lâches le curseur.</p><div id="av-servos" class="liste"></div>
</section>`);
$('av-retour').onclick = () => page('reglages');
const appel = async (url, corps) => {
  const c = new AbortController(), t = setTimeout(() => c.abort(), 4000);
  try { return await fetch(url, corps ? { method: 'POST', body: new URLSearchParams(corps), signal: c.signal } : { signal: c.signal, cache: 'no-store' }); } finally { clearTimeout(t); }
};

// ---- Pattes ----
const PATTES = [[6, 'Avant gauche (L3)'], [5, 'Avant droit (R3)'], [7, 'Arrière gauche (L4)'], [4, 'Arrière droit (R4)'], [2, 'Avant gauche (L1)'], [0, 'Avant droite (R1)'], [3, 'Arrière gauche (L2)'], [1, 'Arrière droite (R2)']];
const pattes = {
  etat: null, occupe: false, minuteur: 0, zero: 0,
  dire(t) { $('av-info').textContent = t; },
  montrer(e) {
    this.etat = e; $('av-zero').disabled = !e.stand;
    e.pattes.forEach(([v], i) => { $('av-v' + i).textContent = (v > 0 ? '+' : v < 0 ? '−' : '') + Math.abs(v); for (const b of $('av-l' + i).querySelectorAll('button')) b.disabled = !e.stand; });
  },
  async demander(corps) { const r = await appel('/api/pattes', corps), e = await r.json(); this.montrer(e); return [r.status, e]; },     // l'état affiché vient toujours du robot
  async envoyer(corps, bon) {
    if (this.occupe) return; this.occupe = true;
    try {
      const [code, e] = await this.demander(corps);
      this.dire(!e.stand ? 'Touche d’abord « Mettre debout ».' : code !== 200 ? 'Pas pris en compte. Les valeurs sont à jour, réessaie.' : !e.garde ? 'Le robot a bougé mais n’a pas pu garder le réglage. Réessaie.' : bon);
    } catch (x) { this.dire('Le robot ne répond pas. Vérifie le Wi-Fi.'); }
    this.occupe = false;
  },
  changer(voie, pas) {
    if (!this.etat || this.occupe) return; const [v, mini, maxi] = this.etat.pattes[voie], n = v + pas;
    if (n < mini && mini === 0) return this.dire('Ce pied est au bout de sa course vers l’intérieur. Écarte plutôt les autres pieds avec +.');
    if (n < mini || n > maxi) return this.dire('Limite atteinte (' + maxi + ' degrés). Au-delà, il faut décaler la pièce d’un cran.');
    this.envoyer({ voie, valeur: n }, 'Gardé dans le robot.');
  },
  async attendre(essais) {
    clearTimeout(this.minuteur);
    try { const [, e] = await this.demander(); if (e.stand) return this.dire('Robot debout. Tu peux régler.'); } catch (x) {}
    if (essais > 0) this.minuteur = setTimeout(() => this.attendre(essais - 1), 500); else this.dire('Touche « Mettre debout » pour commencer.');
  },
};
PATTES.forEach(([voie, nom], i) => {
  const l = document.createElement('div'), t = document.createElement('span'), v = document.createElement('b'); l.id = 'av-l' + voie; v.id = 'av-v' + voie; t.textContent = nom; v.textContent = '0';
  const b = (signe, pas) => { const x = document.createElement('button'); x.type = 'button'; x.textContent = signe; x.disabled = true; x.setAttribute('aria-label', (i < 4 ? 'Pied ' : 'Épaule ') + nom + (pas > 0 ? ' plus' : ' moins')); x.onclick = () => pattes.changer(voie, pas); return x; };
  l.append(t, b('−', -1), v, b('+', 1)); $(i < 4 ? 'av-pieds' : 'av-epaules').append(l);
});
$('av-debout').onclick = async () => { pattes.dire('Le robot se met debout…'); if (await robot.ordre('/cmd?pose=stand')) pattes.attendre(12); };
$('av-zero').onclick = () => { if (Date.now() - pattes.zero > 4000) { pattes.zero = Date.now(); return pattes.dire('Touche encore une fois pour tout remettre à 0.'); } pattes.zero = 0; pattes.envoyer({ zero: 1 }, 'Tout est à 0, et gardé dans le robot.'); };

// ---- Wi-Fi : le nom des réseaux vient de l'extérieur, il n'est jamais écrit en HTML ----
const wifi = {
  dire(t) { $('av-wifi').textContent = t; },
  async etat() {
    try { const d = await (await appel('/api/wifi/status')).json(); this.dire(d.connected ? 'Connecté à ' + d.ssid + ', adresse http://' + (d.mdns ? d.host : d.ip) : d.connecting ? 'Connexion…' : 'Pas connecté : seul le Wi-Fi Sesame marche.'); } catch (x) { this.dire('État inconnu.'); }
  },
  async chercher(essai = 0) {
    this.dire('Recherche…'); let d = null; try { d = await (await appel('/api/wifi/scan')).json(); } catch (x) {}
    if (!Array.isArray(d)) { if (essai < 20) setTimeout(() => this.chercher(essai + 1), 1000); else this.dire('Recherche trop longue. Réessaie.'); return; }
    const noms = [...new Set(d.filter(n => n.ssid).sort((a, b) => b.rssi - a.rssi).map(n => n.ssid))];
    $('av-reseaux').replaceChildren(...noms.map(n => new Option(n)));
    $('av-trouves').replaceChildren(...noms.slice(0, 8).map(n => { const b = document.createElement('button'); b.type = 'button'; b.textContent = n; b.onclick = () => { $('av-ssid').value = n; $('av-pass').focus(); }; return b; }));
    this.dire(noms.length ? 'Choisis ton réseau dans la liste.' : 'Aucun réseau trouvé.');
  },
  async suivre(essai = 0) {
    let d = null; try { d = await (await appel('/api/wifi/status')).json(); } catch (x) {}
    if (d?.connected) return this.dire('Connecté ! Adresse du robot : http://' + (d.mdns ? d.host : d.ip));
    if (d && !d.connecting) return this.dire('Connexion impossible. Vérifie le mot de passe, et que le réseau est en 2,4 GHz.');
    if (essai < 30) setTimeout(() => this.suivre(essai + 1), 1000); else this.dire('Robot perdu. Rejoins son Wi-Fi et rouvre cette page.');
  },
};
$('av-chercher').onclick = () => wifi.chercher();
$('av-f-wifi').onsubmit = async e => {
  e.preventDefault(); const ssid = $('av-ssid').value.trim(); if (!ssid) return wifi.dire('Choisis ou tape un réseau.');
  wifi.dire('Connexion à ' + ssid + '… (environ 15 s)'); let d = { success: true };
  try { d = await (await appel('/api/wifi/connect', { ssid, password: $('av-pass').value })).json(); } catch (x) {}     // réponse coupée : l'essai continue sur le robot
  d.success ? setTimeout(() => wifi.suivre(), 1500) : wifi.dire('Le robot est déjà en train de se connecter. Attends un peu.');
};
let oubli = 0;
$('av-oublier').onclick = async () => { if (Date.now() - oubli > 4000) { oubli = Date.now(); return dire('Touche encore une fois pour oublier ce Wi-Fi.'); } oubli = 0; if (await robot.ordre('/api/wifi/oublier')) dire('Oublié au prochain allumage.'); };

// ---- Mouvements et servos ----
const REGLAGES = ['frameDelay', 'walkCycles', 'motorCurrentDelay'];
$('av-f-reg').onsubmit = async e => { e.preventDefault(); if (await robot.ordre('/setSettings?' + new URLSearchParams(REGLAGES.map(k => [k, $('av-' + k).value])))) dire('Appliqué.'); };
['R1', 'R2', 'L1', 'L2', 'R4', 'R3', 'L3', 'L4'].forEach((nom, i) => {
  const l = document.createElement('label'), t = document.createElement('span'), r = document.createElement('input'); r.type = 'range'; r.min = 0; r.max = 180; r.value = 90; t.textContent = nom + ' : 90°';
  r.oninput = () => t.textContent = nom + ' : ' + r.value + '°'; r.onchange = () => robot.ordre('/cmd?motor=' + (i + 1) + '&value=' + r.value); l.append(t, r); $('av-servos').append(l);
});
const pageDavant = page;
page = nom => {
  pageDavant(nom); clearTimeout(pattes.minuteur); if (nom !== 'avance') return;
  pattes.attendre(0); wifi.etat(); appel('/getSettings').then(r => r.json()).then(d => { for (const k of REGLAGES) $('av-' + k).value = d[k]; }).catch(() => {});
};
if (location.pathname === '/parler') page('parler'); else if (location.pathname === '/avance') page('avance');

// ---- Manette de jeu : croix ou stick pour marcher, mêmes boutons qu'avant ----
const BOUTONS = { 0: 'stand', 1: 'wave', 2: 'dance', 3: 'swim', 4: 'point', 5: 'pushup', 6: 'bow', 7: 'shake', 9: 'rest', 10: 'cute', 11: 'freaky', 17: 'worm' };
let boutonsAvant = [], dirAvant = '', manettePrise = 0;
const lireManette = () => {
  const m = [...navigator.getGamepads()].find(x => x); if (!m) { if (dirAvant) { dirAvant = ''; marche.arreter(); } return; }
  const b = m.buttons.map(x => x.pressed), [x = 0, y = 0] = m.axes;
  b.forEach((v, i) => { if (v && !boutonsAvant[i]) { if (i === 8 || i === 16) robot.stop(); else if (BOUTONS[i]) robot.pose(BOUTONS[i]); } });
  const d = b[12] ? 'forward' : b[13] ? 'backward' : b[14] ? 'left' : b[15] ? 'right' : Math.max(Math.abs(x), Math.abs(y)) < .5 ? '' : Math.abs(x) > Math.abs(y) ? x > 0 ? 'right' : 'left' : y > 0 ? 'backward' : 'forward';
  if (d !== dirAvant) { d ? marche.aller(d) : marche.arreter(); dirAvant = d; }
  boutonsAvant = b;
};
addEventListener('gamepadconnected', () => { dire('Manette connectée.'); if (!manettePrise) manettePrise = setInterval(lireManette, 80); });
