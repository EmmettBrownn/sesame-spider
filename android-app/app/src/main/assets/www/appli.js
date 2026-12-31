// Écrans, visage et réglages.
// Nom envoyé au robot, nom affiché, visage du bouton s'il porte un autre nom.
const POSES = [['wave', 'Coucou'], ['dance', 'Danser en musique'], ['menace', 'Menace', 'angry'], ['affut', 'Affût', 'thinking'], ['ola', 'Ola', 'excited'], ['moonwalk', 'Moonwalk (au sol)', 'excited'],
  ['tambour', 'Tambour', 'happy'], ['dehanche', 'Déhanché', 'love'], ['pushup', 'Pompes'], ['bow', 'Révérence'], ['swim', 'Nager'], ['crab', 'Crabe'], ['worm', 'Ver de terre'], ['shake', 'Se secouer'],
  ['cute', 'Mignon'], ['freaky', 'Fou'], ['point', 'Montrer'], ['shrug', 'Hausser les épaules'], ['dead', 'Faire le mort']];
const VISAGE_DE = Object.fromEntries(POSES.map(([n, , v]) => [n, v || n]));
const HUMEURS = [['happy', 'Joyeux'], ['love', 'Amoureux'], ['excited', 'Excité'], ['surprised', 'Surpris'], ['confused', 'Perdu'], ['sad', 'Triste'], ['angry', 'Fâché'], ['sleepy', 'Fatigué'], ['thinking', 'Pensif']];

function dessiner(toile, b64, couleur) {
  const c = toile.getContext('2d'), o = b64Octets(b64), im = c.createImageData(128, 64), r = parseInt(couleur.slice(1), 16);
  for (let i = 0; i < 8192; i++) if (o[i >> 3] & (128 >> (i & 7))) im.data.set([r >> 16, r >> 8 & 255, r & 255, 255], i * 4);
  c.putImageData(im, 0, 0);
}
const pixel = () => getComputedStyle(document.documentElement).getPropertyValue('--pixel').trim() || '#8fe6f5';

const visage = {
  nom: '', image: 0, localJusqua: 0, prochainClin: 0,
  montrer(nom) { nom = nom && VISAGES[nom] ? nom : 'idle'; if (nom === this.nom) return; this.nom = nom; this.image = 0; this.peindre(); },
  local(nom) { this.localJusqua = Date.now() + 900; this.montrer(VISAGE_DE[nom] || nom); },     // montre tout de suite, puis le robot a le dernier mot
  peindre() { dessiner($('visage'), VISAGES[this.nom][this.image], pixel()); },
  tic() {
    if (this.nom === 'idle' && Date.now() > this.prochainClin) { this.prochainClin = Date.now() + 3000 + Math.random() * 4000; return this.cligner(0); }
    const n = VISAGES[this.nom].length; if (n > 1) { this.image = (this.image + 1) % n; this.peindre(); }
  },
  cligner(i) { const f = VISAGES.idle_blink; if (this.nom !== 'idle') return; if (i >= f.length) return this.peindre(); dessiner($('visage'), f[i], pixel()); setTimeout(() => this.cligner(i + 1), 110); },
};

let minuteurMot = 0;
function dire(t) { $('mot').textContent = t; $('mot').hidden = false; clearTimeout(minuteurMot); minuteurMot = setTimeout(() => $('mot').hidden = true, 5000); }
function batterie(n) {
  $('batterie').hidden = !(n >= 0); if (!(n >= 0)) return;
  $('batterie').querySelector('u').style.width = n + '%'; $('batterie').lastElementChild.textContent = 'env. ' + n + ' %';
}
function mouvementEnCours(nom) {
  document.body.classList.toggle('bouge', !!nom && nom !== 'rest' && nom !== 'stand');
  for (const b of document.querySelectorAll('[data-pose]')) b.classList.toggle('on', b.dataset.pose === nom);
}
const SOUS = { voix: 'parler', avance: 'reglages' };      // sous-pages, et l'onglet qui reste allumé
function page(nom) {
  document.body.dataset.page = nom;
  for (const s of document.querySelectorAll('main section')) s.hidden = s.id !== 'p-' + nom;
  for (const b of document.querySelectorAll('nav button')) b.dataset.page === (SOUS[nom] || nom) ? b.setAttribute('aria-current', 'page') : b.removeAttribute('aria-current');
  $('p-' + nom).scrollTop = 0; if (nom !== 'piloter') marche.arreter(); if ((nom === 'parler' || nom === 'voix') && !voix.veut) voix.arriver();
}
function style(nom) {
  document.documentElement.dataset.style = nom; garder('style', nom);
  const s = getComputedStyle(document.documentElement), v = n => s.getPropertyValue(n).trim(), long = c => c.length === 4 ? '#' + [...c.slice(1)].map(x => x + x).join('') : c;
  for (const b of document.querySelectorAll('#styles button')) b.classList.toggle('on', b.dataset.style === nom);
  Natif.couleur(long(v('--fond')), long(v('--feuille')), nom === 'nuit');
  if (visage.nom) visage.peindre();
  for (const t of document.querySelectorAll('.grille canvas')) dessiner(t, VISAGES[t.dataset.v][0], pixel());
}

// ---- Manette : le doigt choisit la direction, le lever arrête ----
{
  const m = $('manette'), boule = $('boule'); let doigt = null;
  const viser = e => {
    const r = m.getBoundingClientRect(), R = r.width / 2, x = e.clientX - r.left - R, y = e.clientY - r.top - R, d = Math.hypot(x, y), k = Math.min(1, R * .5 / (d || 1));
    boule.style.transform = `translate(${x * k}px,${y * k}px)`;
    // 1,3 : garde la direction en cours près des diagonales, pour ne pas hésiter entre deux ordres
    const lat = marche.dir === 'left' || marche.dir === 'right', long = marche.dir === 'forward' || marche.dir === 'backward';
    const h = Math.abs(x) * (lat ? 1.3 : 1) > Math.abs(y) * (long ? 1.3 : 1);
    if (d < R * .22) { montrer(''); marche.arreter(); }
    else { const dir = h ? x < 0 ? 'left' : 'right' : y < 0 ? 'forward' : 'backward'; montrer(robot.la ? dir : ''); marche.aller(dir); }
  };
  const montrer = dir => { for (const b of m.querySelectorAll('button')) b.classList.toggle('on', b.dataset.dir === dir); };
  const lacher = e => { if (e && e.pointerId !== doigt) return; doigt = null; boule.style.transform = ''; montrer(''); marche.arreter(); };
  m.onpointerdown = e => { if (doigt !== null) return; e.preventDefault(); doigt = e.pointerId; m.setPointerCapture(doigt); viser(e); };
  m.onpointermove = e => { if (e.pointerId === doigt && robot.la) viser(e); };
  m.onpointerup = m.onpointercancel = m.onlostpointercapture = lacher;
  m.oncontextmenu = e => e.preventDefault();
  // Clavier ou lecteur d'écran : un petit pas, que le robot termine seul.
  for (const b of m.querySelectorAll('button')) b.onclick = e => { if (!e.detail) robot.ordre('/cmd?go=' + b.dataset.dir); };
}

for (const [boite, liste, faire, cle] of [['mouvements', POSES, n => robot.pose(n), 'pose'], ['humeurs', HUMEURS, n => robot.humeur(n), 'humeur']])
  for (const [nom, titre] of liste) {
    const b = document.createElement('button'), t = document.createElement('canvas'); b.type = 'button'; b.dataset[cle] = nom;
    t.width = 128; t.height = 64; t.dataset.v = VISAGE_DE[nom] || nom; b.append(t, titre); b.onclick = () => { Natif.vibrer(); faire(nom); }; $(boite).append(b);
  }
for (const b of document.querySelectorAll('#posture button')) b.onclick = () => { Natif.vibrer(); robot.pose(b.dataset.pose); };
for (const b of document.querySelectorAll('nav button')) b.onclick = () => page(b.dataset.page);
for (const b of document.querySelectorAll('#styles button')) b.onclick = () => style(b.dataset.style);
$('stop').onpointerdown = e => { e.preventDefault(); Natif.vibrer(); robot.stop(); };
$('stop').onclick = e => { if (!e.detail) robot.stop(); };
$('liaison').onclick = () => { if (document.body.dataset.etat === 'code') robot.pasLa(); else if (!robot.la) robot.chercher(); };
$('parler').onclick = () => { if (!voix.veut) voix.arriver(); else voix.bouton(); };

// ---- Voix : un personnage règle tout, la voix et l'effet se changent ensuite à la main ----
function montrerVoix() {
  const p = timbre.perso(), v = timbre.nom(), e = timbre.effet() || 'aucun', autre = !TIMBRES[v];
  $('nomvoix').textContent = p.nom + (v === p.voix ? '' : ', ' + v);
  $('resume').textContent = p.nom + ', voix ' + v + (TIMBRES[v] ? ' (' + TIMBRES[v] + ')' : '') + (e === 'bete' ? ', effet petite bête' : e === 'robot' ? ', effet robot' : '');
  for (const b of document.querySelectorAll('#persos button')) { b.classList.toggle('on', b.dataset.perso === p.id); b.setAttribute('aria-pressed', b.dataset.perso === p.id); }
  for (const b of document.querySelectorAll('#effets button')) { b.classList.toggle('on', b.dataset.effet === e); b.setAttribute('aria-pressed', b.dataset.effet === e); }
  $('timbre').value = autre ? '?' : v; $('f-autre').hidden = !autre; if (autre) $('autre').value = v;
}
function changerVoix(o) {
  Natif.vibrer(); for (const k in o) garder(k, o[k]);
  if (voix.google) voix.finTour();             // Google fixe la voix au début : la conversation repart avec la nouvelle
  montrerVoix();
}
for (const p of PERSONNAGES) {
  const b = document.createElement('button'), n = document.createElement('b'), m = document.createElement('span'); b.type = 'button'; b.dataset.perso = p.id;
  n.textContent = p.nom; m.textContent = p.mot; b.append(n, m); b.onclick = () => changerVoix({ perso: p.id, voix: '', effet: '' }); $('persos').append(b);
}
for (const [v, d] of [...Object.entries(TIMBRES).map(([v, d]) => [v, v + ', ' + d]), ['?', 'Une autre, par son nom…']]) $('timbre').append(new Option(d, v));
$('timbre').onchange = () => { const v = $('timbre').value; if (v === '?') { $('f-autre').hidden = false; $('autre').value = ''; $('autre').focus(); } else changerVoix({ voix: v }); };
$('f-autre').onsubmit = e => { e.preventDefault(); const v = $('autre').value.trim(); if (!v) return; $('autre').blur(); refusees.delete(v); changerVoix({ voix: v }); };
for (const b of document.querySelectorAll('#effets button')) b.onclick = () => changerVoix({ effet: b.dataset.effet });
$('ecouter').onclick = () => { if (!voix.veut) voix.arriver(); else voix.essayer(); };
$('versvoix').onclick = $('versvoix2').onclick = () => page('voix');
document.querySelectorAll('[data-vers]').forEach(b => b.onclick = () => page(b.dataset.vers));
montrerVoix();

// ---- Réglages ----
function secret(nom, boite, fait) {
  const vide = () => { if (Natif.secretConnu(nom)) $(boite).placeholder = window.WEB ? 'Gardé dans ce navigateur' : 'Gardé dans ce téléphone'; };
  vide();
  $('f-' + boite).onsubmit = e => { e.preventDefault(); const v = $(boite).value.trim(); if (!v) return;
    if (!Natif.garderSecret(nom, v)) return dire('Impossible de le garder ici. Réessaie.');
    $(boite).value = ''; $(boite).blur(); vide(); dire('Gardé.'); fait(); };
}
secret('code', 'code', () => { robot.la = false; robot.chercher(); });
secret('cle', 'cle', () => {});
$('volume').value = lire('volume', 200); $('gain').value = lire('gain', 4);
$('volume').onchange = () => { garder('volume', $('volume').value); voix.auRobot('volume ' + $('volume').value); };
$('gain').onchange = () => garder('gain', $('gain').value);
let pleinePrete = 0;
$('pleine').onclick = async () => {
  if (Date.now() - pleinePrete > 4000) { pleinePrete = Date.now(); return dire('Chargée à fond ? Touche encore une fois pour confirmer.'); }
  pleinePrete = 0; if (await robot.ordre('/api/batterie/pleine')) { dire('C’est noté.'); robot.interroger(); }
};
$('page').onclick = () => Natif.page();

style(lire('style', 'panda')); visage.montrer('idle'); setInterval(() => visage.tic(), 500);
robot.annoncer('cherche', 'Je cherche Sesame…'); robot.chercher();
// Clavier : flèches pour marcher (onglet Piloter), Échap pour STOP.
const FLECHES = { ArrowUp: 'forward', ArrowDown: 'backward', ArrowLeft: 'left', ArrowRight: 'right' };
addEventListener('keydown', e => {
  if (e.key === 'Escape') return robot.stop();
  const d = FLECHES[e.key]; if (!d || $('p-piloter').hidden || e.ctrlKey || e.metaKey || e.altKey) return;
  e.preventDefault(); if (!e.repeat) marche.aller(d);
});
addEventListener('keyup', e => { if (FLECHES[e.key] && FLECHES[e.key] === marche.dir) marche.arreter(); });
addEventListener('blur', () => marche.arreter());
document.addEventListener('visibilitychange', () => { if (window.DEMO) return; if (window.WEB) return document.hidden && marche.arreter();   // dans un navigateur, la conversation continue onglet caché
  document.hidden ? robot.pause() : robot.reprise(); });
