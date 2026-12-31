// Sans l'appli (dans un navigateur), un robot imaginaire répond : sert à essayer l'interface.
if (!window.Natif) (() => {
  const secrets = { code: 1, cle: 1 }; let cmd = '', fin = 0, visage = 'idle';
  const plus = (n, ...a) => setTimeout(() => window.natif[n](...a), 60);
  const repondre = {
    '/api/status': () => { if (cmd && Date.now() > fin) { cmd = ''; visage = 'idle'; }
      return JSON.stringify({ currentCommand: cmd, currentFace: visage, batterie: 72 }); },
    '/cmd': q => { const p = new URLSearchParams(q); if (p.has('stop')) { cmd = ''; visage = 'idle'; }
      else { cmd = p.get('go') || p.get('pose'); fin = Date.now() + (p.has('go') ? 1500 : 3200); visage = p.has('go') ? 'walk' : cmd; } return 'OK'; },
    '/api/command': (q, c) => { visage = JSON.parse(c).face; cmd = ''; return '{}'; }, '/api/jeton': () => 'demo', '/api/batterie/pleine': () => 'OK' };
  let suite = [];
  window.DEMO = true;
  window.Natif = {
    chercher() { plus('trouve', 'sesame-robot.local'); }, secretConnu: n => !!secrets[n], garderSecret(n, v) { secrets[n] = v; return true; },
    demander(id, methode, chemin, corps) { const [c, q] = chemin.split('?'); plus('reponse', id, repondre[c] ? 200 : 404, repondre[c] ? repondre[c](q, corps) : ''); },
    ouvrir(nom) { plus('ouvert', nom); },
    envoyer(nom, t) {
      if (nom === 'robot') { if (t.startsWith('jeton')) plus('texte', 'robot', 'pret 72'); if (t === 'ecoute') plus('texte', 'robot', 'etat 1'); if (t === 'coupe' || t === 'stop') plus('texte', 'robot', 'etat 0'); return; }
      if (JSON.parse(t).setup) { plus('texte', 'google', '{"setupComplete":{}}');
        suite.forEach(clearTimeout); const d = (ms, o) => suite.push(setTimeout(() => window.natif.texte('google', JSON.stringify(o)), ms));
        d(1600, { serverContent: { inputTranscription: { text: 'Salut Sesame, tu me fais coucou ?' } } });
        d(2600, { toolCall: { functionCalls: [{ id: '1', name: 'bouger', args: { mouvement: 'saluer' } }] } });
        d(2700, { serverContent: { outputTranscription: { text: 'Coucou ! J’ai quatre pattes, alors je peux saluer sans tomber. Enfin, presque.' } } });
        d(2800, { serverContent: { turnComplete: true } }); }
    },
    envoyerSon() {}, fermer(nom) { suite.forEach(clearTimeout); }, vibrer() {}, page() {}, couleur() {}
  };
})();
