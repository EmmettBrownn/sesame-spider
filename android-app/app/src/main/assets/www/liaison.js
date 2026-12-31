// Liaison avec le robot. Le réseau passe par la partie Android (window.Natif), qui répond dans window.natif.
const $ = i => document.getElementById(i);
const lire = (k, d) => { try { return localStorage.getItem('sesame-' + k) ?? d; } catch (x) { return d; } };
const garder = (k, v) => { try { localStorage.setItem('sesame-' + k, v); } catch (x) {} };

const attentes = new Map(); let numero = 0;
window.natif = {
  reponse(id, code, texte) { const f = attentes.get(id); attentes.delete(id); if (f) f({ code, texte }); },
  trouve() { robot.trouve(); }, introuvable() { robot.introuvable(); },
  ouvert(nom) { prises[nom]?.ouvert(); }, texte(nom, t) { prises[nom]?.texte(t); },
  son(nom, b64) { prises[nom]?.son?.(b64); }, ferme(nom, code, raison) { prises[nom]?.ferme(code, raison); },
  pause() { robot.pause(); }, reprise() { robot.reprise(); },
};
const prises = {};      // 'robot' (voix, port 81) et 'google', remplies par voix.js

// code 0 : pas de réponse du robot
const demander = (chemin, methode = 'GET', corps = '') => new Promise(ok => {
  const id = ++numero; attentes.set(id, ok); Natif.demander(id, methode, chemin, corps);
});

const robot = {
  la: false, actif: true, echecs: 0, minuteur: 0, cherche: false, tour: 0,
  annoncer(etat, texte) {
    this.la = etat === 'la';
    document.body.classList.toggle('la', this.la); document.body.classList.toggle('absent', !this.la);
    document.body.dataset.etat = etat; $('etat').textContent = texte;
    if (!this.la) { $('batterie').hidden = true; marche.oublier(); mouvementEnCours(''); }
    voix.robotChange();
  },
  chercher() {
    clearTimeout(this.minuteur); if (!this.actif || this.cherche) return;
    this.cherche = true; if (!this.la) this.annoncer('cherche', 'Je cherche Sesame…');
    Natif.chercher();
  },
  trouve() { this.cherche = false; this.echecs = 0; if (this.actif) this.interroger(); },
  introuvable() {
    this.cherche = false; if (!this.actif) return;
    this.annoncer('perdu', 'Sesame ne répond pas'); this.minuteur = setTimeout(() => this.chercher(), 4000);
  },
  async interroger() {
    clearTimeout(this.minuteur); const tour = ++this.tour;
    const { code, texte } = await demander('/api/status');
    if (tour !== this.tour || !this.actif) return;
    if (code === 401) return this.codeFaux();
    let d = null; try { if (code === 200) d = JSON.parse(texte); } catch (x) {}
    if (!d) { if (++this.echecs >= 3) { this.la = false; return this.chercher(); } }
    else {
      this.echecs = 0; if (!this.la) this.annoncer('la', window.DEMO ? 'Robot simulé' : 'Connecté');
      batterie(d.batterie); if (Date.now() > visage.localJusqua) { visage.montrer(d.currentFace); mouvementEnCours(d.currentCommand); }
    }
    this.minuteur = setTimeout(() => this.interroger(), 1200);
  },
  codeFaux() { clearTimeout(this.minuteur); this.tour++;
    this.annoncer('code', Natif.secretConnu('code') ? 'Code refusé' : 'Il manque le code'); },
  // Rend true si le robot a accepté l'ordre.
  async ordre(chemin, methode, corps) {
    if (!this.la) { this.pasLa(); return false; }
    const { code } = await demander(chemin, methode, corps);
    if (code === 401) this.codeFaux(); else if (code === 400 && chemin.startsWith('/cmd?pose=')) dire('Ce mouvement demande le nouveau programme du robot.');
    else if (code !== 200) dire('Sesame n’a pas reçu l’ordre. Réessaie.');
    return code === 200;
  },
  pasLa() { if (document.body.dataset.etat === 'code') { page('reglages'); $('code').focus(); } else dire('Sesame n’est pas connecté. Vérifie qu’il est allumé et sur le même Wi-Fi.'); },
  async pose(nom) { visage.local(nom); mouvementEnCours(nom); if (!await this.ordre('/cmd?pose=' + nom)) { visage.localJusqua = 0; mouvementEnCours(''); } },
  async humeur(nom) { visage.local(nom); if (!await this.ordre('/api/command', 'POST', JSON.stringify({ face: nom }))) visage.localJusqua = 0; },
  stop() { marche.oublier(); mouvementEnCours(''); visage.localJusqua = 0; voix.toutArreter(); this.envoyerStop(); },
  // STOP part toujours, même si l'appli croit le robot absent, et recommence en cas d'échec.
  async envoyerStop() {
    const vol = marche.enVol;
    for (let i = 0; i < 3; i++) { const { code } = await demander('/cmd?stop=1'); if (code === 200) break; if (i === 2) dire('STOP n’est pas arrivé à Sesame.'); }
    if (vol) { await vol; if (!marche.dir) demander('/cmd?stop=1'); }   // un ordre de marche encore en route ne doit pas passer après le stop
  },
  pause() { if (!this.actif) return; if (marche.dir) marche.arreter(); voix.quitter(); this.actif = false; clearTimeout(this.minuteur); this.cherche = false; },
  reprise() { if (this.actif) return; this.actif = true; this.la = false; this.echecs = 0; if (!$('p-parler').hidden || !$('p-voix').hidden) voix.veut = true; this.chercher(); },
};

// Marche : l'ordre est rappelé tant que le doigt appuie. Sans rappel, le robot s'arrête seul en 1,5 s.
const marche = {
  dir: '', minuteur: 0, enVol: null,
  aller(dir) {
    if (dir === this.dir) return;
    if (!robot.la) return robot.pasLa();
    this.dir = dir; Natif.vibrer(); clearInterval(this.minuteur); this.rappeler(); this.minuteur = setInterval(() => this.rappeler(), 500);
  },
  async rappeler() {
    if (this.enVol || !this.dir) return;
    const dir = this.dir; visage.local('walk'); mouvementEnCours(dir);
    this.enVol = demander('/cmd?go=' + dir); const { code } = await this.enVol; this.enVol = null;
    if (code === 401) robot.codeFaux(); else if (this.dir && this.dir !== dir) this.rappeler();
  },
  oublier() { clearInterval(this.minuteur); this.dir = ''; },
  arreter() { if (!this.dir) return; this.oublier(); visage.localJusqua = 0; mouvementEnCours(''); robot.envoyerStop(); },
};
