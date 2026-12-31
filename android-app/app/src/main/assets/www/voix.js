// Conversation avec Sesame. Le micro et le haut-parleur sont ceux du robot.
const MOUVEMENTS = { se_coucher: 'rest', se_lever: 'stand', saluer: 'wave', danser: 'dance', nager: 'swim', montrer: 'point',
  pompes: 'pushup', reverence: 'bow', faire_le_mignon: 'cute', faire_le_fou: 'freaky', ver_de_terre: 'worm', se_secouer: 'shake',
  hausser_les_epaules: 'shrug', faire_le_mort: 'dead', crabe: 'crab', menacer: 'menace', affut: 'affut', ola: 'ola',
  moonwalk: 'moonwalk', tambour: 'tambour', se_dehancher: 'dehanche' };
const DIRECTIONS = { avancer: 'forward', reculer: 'backward', tourner_a_gauche: 'left', tourner_a_droite: 'right' };
const EMOTIONS = { joyeux: 'happy', triste: 'sad', fache: 'angry', surpris: 'surprised', fatigue: 'sleepy', amoureux: 'love', excite: 'excited', perdu: 'confused' };
const choix = (d, e) => ({ type: 'STRING', description: d, enum: Object.keys(e) });
const OUTILS = [{ functionDeclarations: [
  { name: 'bouger', description: `Fait faire un mouvement à ton corps de robot. Choisis d'après ce qu'on te demande, même dit autrement :
se_coucher (couche-toi, repos, assis, dodo) ; se_lever (debout, lève-toi, réveille-toi) ; saluer (coucou, fais signe, dis bonjour) ;
danser (danse, bouge sur la musique) ; nager (nage, brasse) ; montrer (montre, pointe du doigt) ; pompes (fais du sport, muscle-toi) ;
reverence (révérence, salue le public, incline-toi) ; faire_le_mignon (sois mignon, fais le beau) ; faire_le_fou (fais le fou, le dingue) ;
ver_de_terre (le ver, ondule) ; se_secouer (secoue-toi, ébroue-toi) ; hausser_les_epaules (bof, je ne sais pas) ;
faire_le_mort (fais le mort, joue mort, pan !) ; crabe (marche comme un crabe) ;
menacer (araignée menaçante, fais peur, montre tes griffes, attaque) ; affut (à l'affût, chasse, tapis-toi, bondis) ;
ola (la ola, la vague avec les pattes) ; moonwalk (Michael Jackson, recule en glissant) ;
tambour (roulement de tambour, tape des pieds) ; se_dehancher (déhanche-toi, roule des hanches, cerceau).`,
    parameters: { type: 'OBJECT', properties: { mouvement: choix('Le mouvement', MOUVEMENTS) }, required: ['mouvement'] } },
  { name: 'marcher', description: 'Te déplace un peu. Trois secondes au plus par appel.',
    parameters: { type: 'OBJECT', properties: { direction: choix('La direction', DIRECTIONS), secondes: { type: 'NUMBER', description: 'De 0.5 à 3' } }, required: ['direction'] } },
  { name: 'emotion', description: 'Change ton visage selon ce que tu ressens.',
    parameters: { type: 'OBJECT', properties: { emotion: choix('Une émotion', EMOTIONS) }, required: ['emotion'] } },
  { name: 'arreter', description: 'Arrête tout de suite tes mouvements.' }] }];
const CARACTERE = `Tu es Sesame, un petit robot araignée à quatre pattes, blanc et noir, imprimé et monté à la main.
Tu parles français, avec humour et gentillesse, comme un petit compagnon curieux. Tes réponses sont courtes : une à trois phrases.
Tu as un vrai corps : sers-toi de tes mouvements et de tes émotions quand cela colle à la conversation, un seul mouvement à la fois.
Tu ne vois rien et tu ne sens pas les obstacles : dis-le si on te demande ce que tu vois. Tu ne marches que si on te le demande.
Quand on te demande de danser, utilise bouger avec danser : tu écoutes d'abord la musique, puis tu danses en rythme.
Si un mouvement est refusé, explique-le simplement. Ne prétends jamais avoir fait un mouvement qui a été refusé.`;
const b64Octets = s => Uint8Array.from(atob(s), c => c.charCodeAt(0));
const octetsB64 = o => { let s = ''; for (let i = 0; i < o.length; i++) s += String.fromCharCode(o[i]); return btoa(s); };

const voix = {
  veut: false, ouverte: false, prete: false, chutes: 0, depuis: 0, minuteur: 0,   // liaison avec le robot
  google: null, etat: 0, silence: 0, attente: false, parle: false, ignorer: false, tourFini: true,
  danse: 0, essai: false, libelle: 'Parler',          // danse : 0 non, 1 écoute la musique, -1 pas de rythme, sinon tempo
  file: [], envoyes: 0, joues: 0, finVoulue: false,

  dire(t, bouton = 'Parler') { this.libelle = bouton; this.afficher(); if (!$('p-parler').hidden && t) dire(t); },
  afficher() {
    const d = this.danse;
    $('parler').textContent = !d ? this.libelle : (d === 1 ? 'Sesame écoute la musique' : d < 0 ? 'Pas de rythme net, il danse à son idée' : 'Sesame danse, ' + d + ' battements par minute') + '. Touche pour l’arrêter';
    $('parler').disabled = $('ecouter').disabled = !this.prete; $('ecouter').textContent = this.essai ? 'Arrêter' : 'Écouter';
  },
  auRobot(t) { if (this.prete) Natif.envoyer('robot', t); },

  // ---- Liaison avec le robot : une seule page ou appli à la fois ----
  arriver() { this.veut = true; this.chutes = 0; this.joindre(); },
  robotChange() { if (robot.la) this.joindre(); else if (this.ouverte) this.lacher(); },
  async joindre() {
    clearTimeout(this.minuteur); if (!this.veut || this.ouverte || !robot.la) return this.dire('');
    this.ouverte = true; const { code, texte } = await demander('/api/jeton');
    if (!this.veut || !robot.la) { this.ouverte = false; return; }
    if (code !== 200) { this.ouverte = false; this.minuteur = setTimeout(() => this.joindre(), 3000); return; }
    this.jeton = texte; Natif.ouvrir('robot');
  },
  lacher() { this.finTour(); Natif.fermer('robot'); this.ouverte = this.prete = false; this.etat = this.danse = 0; this.dire(''); },
  quitter() { if (this.ouverte) this.lacher(); this.veut = false; },
  perdue() {
    this.finTour(); this.ouverte = this.prete = false; this.etat = this.danse = 0; this.dire('');
    this.chutes = Date.now() - this.depuis < 10000 ? this.chutes + 1 : 1;
    if (this.chutes >= 3) { this.veut = false; this.prete = false; $('parler').disabled = false; $('parler').textContent = 'Reprendre'; dire('La voix est prise ailleurs. Ferme l’autre page ou l’appli qui parle à Sesame, puis touche Reprendre.'); }
    else this.minuteur = setTimeout(() => this.joindre(), 3000);
  },
  motRobot(m) {
    const [mot, v] = m.split(' '), n = +v;
    if (mot === 'pret') { this.prete = true; this.depuis = Date.now(); this.auRobot('volume ' + lire('volume', 200)); this.dire(''); }
    else if (mot === 'tic') { this.auRobot('vie'); this.surveiller(); }
    else if (mot === 'etat') { this.etat = n; if (n === 2) { this.envoyes = this.joues = 0; this.pousser(); } if (n === 1) this.silence = 0; }
    else if (mot === 'lu') { this.joues = n; this.pousser(); }
    else if (mot === 'finparole') { this.parle = false; if (this.essai) this.finTour(); else if (this.google) this.ecouter(); }
    else if (mot === 'danse') { this.danse = n; this.afficher(); }
    else if (mot === 'bouton') this.bouton();
  },

  // ---- Son vers le robot : jamais plus de 2 s d'avance ----
  pousser() {
    if (this.etat !== 2) return;
    while (this.file.length && this.envoyes - this.joues < 96000) { const b = this.file.shift(); Natif.envoyerSon('robot', octetsB64(b)); this.envoyes += b.length; }
    if (!this.file.length && this.finVoulue) { this.finVoulue = false; this.auRobot('fin'); }
  },
  sonGoogle(b64) {
    if (!this.parle) { this.parle = true; this.finVoulue = false; this.file = []; this.etat = 0; effet.debut();
      this.auRobot('coupe'); this.auRobot('parle'); this.auRobot('tete talk_happy'); visage.local('talk_happy'); this.dire('', 'Sesame parle. Touche pour l’interrompre'); }
    const t = effet.passer(b64Octets(b64)); for (let i = 0; i < t.length; i += 3840) this.file.push(t.slice(i, i + 3840));
    this.pousser();
  },
  sonMicro(b64) {
    if (this.attente || this.parle || !this.google?.pret) return;
    const p = new Int16Array(b64Octets(b64).buffer), g = +lire('gain', 4); let moy = 0, somme = 0;
    for (const x of p) moy += x; moy /= p.length;
    for (let i = 0; i < p.length; i++) { const x = (p[i] - moy) * g; somme += x * x; p[i] = Math.max(-32767, Math.min(32767, x)); }
    if (Math.sqrt(somme / p.length) > 900) this.silence = 0;
    this.auGoogle({ realtimeInput: { audio: { mimeType: 'audio/pcm;rate=16000', data: octetsB64(new Uint8Array(p.buffer)) } } });
  },

  // ---- Tours de parole ----
  ecouter() { this.attente = false; this.silence = 0; this.auRobot('ecoute'); this.auRobot('tete surprised'); visage.local('surprised'); this.dire('', 'Je t’écoute. Touche quand tu as fini'); },
  surveiller() {
    if (this.etat === 1 && !this.parle && this.google?.pret && ++this.silence > (this.attente ? 20 : 10)) this.finTour();
    if (this.attente && this.etat === 0 && ++this.silence > 20) { this.finTour(); dire('Pas de réponse de Google. Réessaie.'); }
  },
  reflechir() {
    if (this.parle || this.attente) return;
    this.attente = true; this.silence = 0; this.auRobot('coupe'); this.auRobot('tete thinking'); visage.local('thinking'); this.dire('', 'Sesame réfléchit…');
    if (this.google?.pret) this.auGoogle({ realtimeInput: { audioStreamEnd: true } });
  },
  bouton() {
    if (this.danse) return this.auRobot('arret');
    if (this.essai) return this.finTour();
    if (this.parle) { this.ignorer = !this.tourFini; this.couper(); this.ecouter(); }
    else if (this.attente) this.finTour();
    else if (this.google && this.etat === 1) this.reflechir();
    else this.commencer();
  },
  couper() { this.file = []; this.finVoulue = false; if (this.parle) this.auRobot('stop'); this.parle = false; },
  finTour() {
    const enCours = this.google || this.parle; this.couper(); this.attente = this.essai = false; finirNotes();
    if (this.google) { this.google = null; Natif.fermer('google'); }
    if (enCours) { this.auRobot('coupe'); this.auRobot('tete idle'); visage.localJusqua = 0; }
    this.dire('');
  },
  toutArreter() { this.auRobot('stop'); this.finTour(); },

  // ---- Google ----
  auGoogle(o) { Natif.envoyer('google', JSON.stringify(o)); },
  // Écouter la voix choisie : une phrase, sans micro ni mouvement, puis la liaison se referme.
  essayer() { if (this.essai) return this.finTour(); this.finTour(); this.commencer(true); },
  commencer(essai = false) {
    if (!this.prete) return;
    if (!Natif.secretConnu('cle')) { page('reglages'); $('cle').focus(); return dire('Il manque la clé Google.'); }
    if (this.google) { if (this.google.pret) this.ecouter(); return; }
    this.ignorer = false; this.tourFini = true; this.attente = false; this.essai = essai; this.google = { pret: false, voix: timbre.nom() };
    this.dire('', 'Connexion à Google…'); Natif.ouvrir('google');
  },
  motGoogle(m) {
    if (m.setupComplete) { this.google.pret = true;
      if (this.essai) { this.attente = true; this.silence = 0; this.auRobot('tete thinking'); this.auGoogle({ realtimeInput: { text: 'Présente-toi en deux phrases courtes, dans ton style.' } }); this.dire('', 'Sesame essaie sa voix…'); }
      else this.ecouter(); }
    if (m.toolCall) this.executer(m.toolCall.functionCalls || []);
    const c = m.serverContent; if (!c) return;
    if (c.inputTranscription?.text) { this.silence = 0; noter('moi', c.inputTranscription.text); }
    if (c.interrupted && !this.essai) { this.ignorer = false; if (this.parle) { this.couper(); this.ecouter(); } }
    if (!this.ignorer) {
      if (c.outputTranscription?.text) noter('lui', c.outputTranscription.text);
      for (const p of c.modelTurn?.parts || []) if (p.inlineData && /^audio/.test(p.inlineData.mimeType)) { this.attente = false; this.tourFini = false; this.sonGoogle(p.inlineData.data); }
    }
    if (c.turnComplete) { this.tourFini = true; finirNotes(); if (this.ignorer) this.ignorer = false; else if (this.parle) { this.finVoulue = true; this.pousser(); } else if (this.essai) this.finTour(); else if (this.attente) this.ecouter(); }
  },
  executer(appels) {
    const reponses = appels.map(a => {
      const x = a.args || {}; let r = 'fait';
      if (a.name === 'bouger' && x.mouvement === 'moonwalk' && !$('sol').checked) r = 'refusé : le moonwalk recule vraiment, il faut d’abord te poser au sol et cocher la case « Sesame est au sol »';
      else if (a.name === 'bouger' && Object.hasOwn(MOUVEMENTS, x.mouvement)) {
        this.auRobot('mvt ' + MOUVEMENTS[x.mouvement]);
        if (x.mouvement === 'danser') r = 'fait : tu vas écouter la musique quelques secondes puis danser tant qu’elle joue. Annonce-le en quelques mots, puis tais-toi.';
      }
      else if (a.name === 'marcher' && Object.hasOwn(DIRECTIONS, x.direction)) {
        if (!$('sol').checked) r = 'refusé : il faut d’abord te poser au sol et cocher la case « Sesame est au sol »';
        else this.auRobot('marche ' + DIRECTIONS[x.direction] + ' ' + Math.round(Math.min(3, Math.max(.5, +x.secondes || 1.5)) * 1000));
      }
      else if (a.name === 'emotion' && Object.hasOwn(EMOTIONS, x.emotion)) this.auRobot('tete ' + (this.parle ? 'talk_' : '') + EMOTIONS[x.emotion]);
      else if (a.name === 'arreter') this.auRobot('arret');
      else r = 'refusé : inconnu';
      return { id: a.id, name: a.name, response: { result: r } };
    });
    if (this.google && reponses.length) this.auGoogle({ toolResponse: { functionResponses: reponses } });
  },
};
prises.robot = { ouvert() { Natif.envoyer('robot', 'jeton ' + voix.jeton); }, texte: t => voix.motRobot(t), son: b => voix.sonMicro(b), ferme: () => voix.perdue() };
prises.google = {
  ouvert() { voix.auGoogle({ setup: { model: 'models/' + lire('modele', 'gemini-live-1'),
    generationConfig: { responseModalities: ['AUDIO'], speechConfig: { voiceConfig: { prebuiltVoiceConfig: { voiceName: voix.google.voix } } } },
    systemInstruction: { parts: [{ text: CARACTERE + timbre.consigne() }] }, ...(voix.essai ? {} : { tools: OUTILS }), inputAudioTranscription: {}, outputAudioTranscription: {} } }); },
  texte(t) { if (voix.google) voix.motGoogle(JSON.parse(t)); },
  ferme(code, raison) {
    if (!voix.google) return; const { pret, voix: v } = voix.google, essai = voix.essai; voix.finTour();
    // Refus pendant l'ouverture, sans rapport avec la clé : la voix n'est sans doute pas acceptée. On repart avec l'habituelle.
    if (!pret && v !== VOIX_HABITUELLE && /voice|invalid argument/i.test(raison) && !/key/i.test(raison)) {
      refusees.add(v); dire('Google n’accepte pas la voix ' + v + ' ici. Sesame garde sa voix habituelle.'); return voix.commencer(essai);
    }
    dire(!raison && (code === 0 || code === 1006) ? 'Pas de liaison avec Google. Vérifie la connexion à Internet.' : 'Google a coupé la liaison' + (raison ? ' : ' + raison : ' (code ' + code + ').'));
  },
};

// ---- Bulles de conversation ----
function noter(qui, t) {
  const j = $('journal'), d = j.lastElementChild; j.querySelector('.vide')?.remove();
  if (d && d.dataset.qui === qui && !d.dataset.fini) d.textContent += t;
  else { const p = document.createElement('p'); p.dataset.qui = p.className = qui; p.textContent = t; j.append(p); while (j.children.length > 60) j.firstElementChild.remove(); }
  j.scrollTop = j.scrollHeight;
}
function finirNotes() { const d = $('journal').lastElementChild; if (d) d.dataset.fini = 1; }
