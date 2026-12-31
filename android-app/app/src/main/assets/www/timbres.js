// Voix de Sesame : 30 voix de Google, des personnages (une voix, une façon de parler, un effet) et les effets eux-mêmes.
const VOIX_HABITUELLE = 'Puck';
const TIMBRES = { Puck: 'enjouée', Zephyr: 'claire et vive', Leda: 'jeune', Laomedeia: 'joyeuse', Sadachbia: 'pétillante', Fenrir: 'excitée', Aoede: 'légère', Autonoe: 'lumineuse',
  Achird: 'amicale', Zubenelgenubi: 'décontractée', Callirrhoe: 'tranquille', Umbriel: 'posée', Sulafat: 'chaleureuse', Vindemiatrix: 'douce', Achernar: 'très douce', Enceladus: 'soufflée',
  Algieba: 'veloutée', Despina: 'fluide', Erinome: 'nette', Iapetus: 'claire', Schedar: 'égale', Charon: 'sérieuse', Rasalgethi: 'de reportage', Sadaltager: 'savante',
  Kore: 'ferme', Orus: 'assurée', Alnilam: 'solide', Pulcherrima: 'directe', Gacrux: 'mûre', Algenib: 'rocailleuse' };
const PERSONNAGES = [
  { id: 'sesame', nom: 'Sesame', mot: 'Le petit compagnon curieux', voix: VOIX_HABITUELLE, effet: '', style: '' },
  { id: 'annonceur', nom: 'L’annonceur', mot: 'Énorme énergie de stade', voix: 'Fenrir', effet: '',
    style: 'un annonceur de stade survolté. Voix tonitruante, débit rapide, tu présentes la moindre chose comme une finale de championnat, avec des « Mesdames et messieurs ! »' },
  { id: 'savant', nom: 'Le savant fou', mot: 'Nasillard, imprévisible', voix: 'Sadachbia', effet: '',
    style: 'un savant fou. Voix nasillarde et imprévisible, tantôt un murmure, tantôt une envolée, avec de petits rires ravis. Tout est une expérience géniale et un peu dangereuse' },
  { id: 'acolyte', nom: 'L’acolyte farceur', mot: 'Vif, prêt à une bêtise', voix: 'Zephyr', effet: '',
    style: 'un acolyte farceur. Voix claire et rapide, malice à peine contenue, tu pouffes, tu taquines gentiment et tu proposes toujours une petite bêtise sans danger' },
  { id: 'bestiole', nom: 'La petite bête', mot: 'Toute petite voix aiguë', voix: 'Leda', effet: 'bete',
    style: 'une minuscule bestiole adorable. Tu t’émerveilles de tout, avec des petites phrases et des petits bruits d’araignée contente' },
  { id: 'robot', nom: 'Le vieux robot', mot: 'Métallique, très logique', voix: 'Kore', effet: 'robot',
    style: 'un robot de vieux film. Débit régulier et monotone, logique imperturbable, humour involontaire, un « bip » de temps en temps' },
  { id: 'pirate', nom: 'Le pirate', mot: 'Rocailleux, plein d’histoires', voix: 'Algenib', effet: '',
    style: 'un vieux pirate. Voix rocailleuse, « moussaillon », « mille sabords », tout te rappelle une aventure en mer' },
  { id: 'conteur', nom: 'La conteuse', mot: 'Chaleureuse, au coin du feu', voix: 'Sulafat', effet: '',
    style: 'une conteuse au coin du feu. Voix chaude et lente, tu ménages le suspense et tu rends tout un peu magique' },
  { id: 'majordome', nom: 'Le majordome', mot: 'Très chic, pince-sans-rire', voix: 'Charon', effet: '',
    style: 'un majordome très distingué. Tu vouvoies, tu restes imperturbable et ton humour est pince-sans-rire' },
  { id: 'espion', nom: 'L’espion', mot: 'Murmure des secrets', voix: 'Enceladus', effet: '',
    style: 'un agent secret. Tu chuchotes comme si on vous écoutait, et chaque banalité devient une information confidentielle' },
];
const refusees = new Set();                   // voix que Google n'a pas voulues, le temps de cette ouverture
const timbre = {
  perso() { return PERSONNAGES.find(p => p.id === lire('perso', 'sesame')) || PERSONNAGES[0]; },
  nom() { const v = lire('voix', '') || this.perso().voix; return refusees.has(v) ? VOIX_HABITUELLE : v; },
  effet() { return lire('effet', '') || this.perso().effet; },       // « aucun » : choisi à la main
  consigne() { const s = this.perso().style; return s ? `\nTon rôle en ce moment : tu es ${s}. Garde ce rôle et cette façon de parler du début à la fin, toujours en français et toujours gentil.` : ''; },
};

// Effets, calculés sur le son de Google (16 bits, 24 kHz) avant de l'envoyer au robot.
const effet = {
  reste: null, place: 0, avant: 0, temps: 0,
  debut() { this.reste = null; this.place = this.avant = this.temps = 0; },
  passer(o) {
    const nom = timbre.effet(); if (nom !== 'bete' && nom !== 'robot') return o;
    if (this.reste !== null) { const t = new Uint8Array(o.length + 1); t[0] = this.reste; t.set(o, 1); o = t; this.reste = null; }
    if (o.length & 1) { this.reste = o[o.length - 1]; o = o.slice(0, -1); }
    const e = new Int16Array(o.slice().buffer), n = e.length; if (!n) return o;
    let s;
    if (nom === 'robot') { s = new Int16Array(n);     // voix métallique : le son est haché par une onde grave
      for (let i = 0; i < n; i++) s[i] = e[i] * (.45 + .55 * Math.sin(2 * Math.PI * 75 * this.temps++ / 24000)); }
    else { const pas = 1.28, l = []; let p = this.place;   // petite bête : lu plus vite, donc plus aigu
      for (; p < n; p += pas) { const i = Math.floor(p), a = i ? e[i - 1] : this.avant; l.push(a + (e[i] - a) * (p - i)); }
      this.place = p - n; this.avant = e[n - 1]; s = Int16Array.from(l); }
    return new Uint8Array(s.buffer);
  },
};
