# Feuille de route — Éditeur de partition complet (type MuseScore)

Objectif : un vrai éditeur de texte musical avec toutes les options, styles de mesure, armures, playback, banques sonores, liaisons, etc.

---

## Priorité 1 — Rendu et bases

| Élément | Statut | Détail |
|--------|--------|--------|
| Clé de sol gravure complète | Fait | Path Bézier gravure (jambe, spirale G, boucle haute) |
| Clé de fa propre | Prévu | Idem |
| Partition complète visuellement | En cours | Barres de mesure, accolades système, titres |
| Ajouter des mesures | Fait | Partition → Ajouter une mesure ; Chiffrage → 2/4, 3/4, 4/4, 6/8, etc. |
| Supprimer des mesures | Fait | Partition → Supprimer la dernière mesure |
| Toutes les armures | Fait | Partition → Armure : 0, 1#…7#, 1b…7b (toutes tonalités) |
| Changer le tempo | Fait | Partition → Tempo… (BPM 60–300) |

---

## Priorité 2 — Rythmes et chiffrages

| Élément | Statut | Détail |
|--------|--------|--------|
| Styles de mesure (binaire / ternaire) | Prévu | Binaire à subdivision binaire (2/4, 4/4), binaire à subdivision ternaire (6/8, 12/8), ternaire à sub. binaire (3/4), ternaire à sub. ternaire (9/8) |
| Triolets | Fait | Note.tupletNum/tupletDen (3:2) ; affichage « 3 » sous la ligature |
| Duolets | Prévu | 2:3 dans le même modèle |
| Tuplets génériques | Prévu | 5:4, 7:8, etc. |
| Chiffrage affiché | Prévu | Numérateur/dénominateur + option « coup par beat » (2 ou 3) |

---

## Priorité 3 — Lecture et son

| Élément | Statut | Détail |
|--------|--------|--------|
| Lecture (playback) | Fait | Bouton Lecture/Stop, rythme et tempo corrects (MuseScore-style : quarters → temps, BPM, cadence par mesure) |
| Sortie MIDI / moteur audio | Fait | FluidSynth (SF2/SF3), pilote audio temps réel (PulseAudio/ALSA), tuplets et liaisons pris en compte |
| Banques sonores (SoundFonts) | Fait | SF2, SFZ, SF3, VST, Cubase (sélection/import) ; lecture SF2/SF3 via FluidSynth |
| Compatibilité banques MuseScore | Fait | Même .sf2 que MuseScore via FluidSynth |
| Banques de base incluses | Fait | FluidR3 GM, Sonuscore Free Orchestra, Sonuscore Sustained Chords (résolution Téléchargements + ordre de préférence) |
| Préférence par instrument | Fait | Violon → Sustained Chords, Orchestre → Free Orchestra, Piano/autre → FluidR3 ; overrides et liste ordonnée dans Options |

---

## Priorité 4 — Notation avancée

| Élément | Statut | Détail |
|--------|--------|--------|
| Liaisons (ties) | Fait | Measure.ties (startNoteIdx, endNoteIdx) ; courbe Bézier (LilyPond) |
| Phrasés (slurs) | Prévu | Courbe au-dessus/sous un groupe de notes |
| Legato / tenuto | Prévu | Déjà articulation partielle ; renforcer si besoin |
| Amélioration placement notes | En cours | Grille logique, aimantation, déplacement plus fluide |

---

## Priorité 5 — Options et polish

| Élément | Statut | Détail |
|--------|--------|--------|
| Fenêtre / menu Options | Fait | Affichage → Options : tempo par défaut (QSettings) |
| Export | Fait | PDF, SVG, PNG ; à venir : MusicXML, MIDI |
| Polices SMuFL/Bravura | Prévu | Option pour glyphes gravure (clés, notes, symboles) |

---

## Références

- **MuseScore** : logique métier, playback, SoundFonts, styles de mesure.
- **LilyPond** : rendu gravure, clés, espacement.
- **FluidSynth** : lecture SoundFont (.sf2) pour compatibilité banques MuseScore.
