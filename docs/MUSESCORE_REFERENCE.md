# Référence MuseScore — logique réutilisée

Notre éditeur s’inspire de la logique de [MuseScore](https://github.com/musescore/MuseScore) (modèle, rendu, raccourcis) sans recopier le code. Ce document décrit les équivalences.

## 1. Modèle de données (d’après MuseScore)

**MuseScore :** `Score` → liste de **Measure**, liste de **Staff**. Chaque mesure contient des **Segment** ; un segment = un instant (tick, 480 par noire). Chaque segment contient des éléments par piste (staff/voice) : **Chord** ou **Rest**. Un **Chord** = une ou plusieurs **Note** au même tick, même durée. Une note seule est donc un chord à une note.

**Chez nous (équivalent) :**
- `Score` → `staves[]`, chaque `Staff` → `measures[]`. Pas de liste de mesures globale : chaque portée a sa liste (comme MuseScore où les mesures sont aussi liées aux systèmes).
- Pas de type **Segment** explicite : l’instant est représenté par l’**offset** (en quarter length) des notes/silences dans la mesure. Un groupe de notes avec le même `offset` = équivalent d’un **Segment** à un tick + un **Chord**.
- **Chord** : ensemble de notes de même `offset` dans une mesure. En rendu, on regroupe par `offset` et on dessine une hampe commune (voir ci‑dessous).
- **Note** : `pitch` (midi), `duration`, `offset`, `voice`, `articulation` — équivalent de MuseScore (pitch, duration, line dérivée de la clé, accidental, etc.).
- **Rest** : comme MuseScore, même niveau que les chords (pas à l’intérieur d’un chord).

Résumé : même idée Score / Measure / éléments par instant ; nous utilisons `offset` (double) au lieu de ticks (entier) et des listes plates par mesure au lieu de segments explicites.

## 2. Moteur de rendu des notes (logique MuseScore)

**MuseScore :**
- **Note** a `layout()` puis `draw()`. La tête utilise un glyphe (SymId) selon headType (whole, half, quarter).
- **Chord** possède la hampe ; les notes du chord partagent cette hampe. Direction de la hampe : selon la position moyenne des têtes par rapport à la ligne du milieu (Gould).
- Points d’attache : `stemDownNW()`, `stemUpSE()` (coin de la tête où la hampe s’attache).

**Chez nous :**
- On regroupe les notes par `offset` dans une mesure. S’il y a plusieurs notes au même offset → **accord** : une seule hampe, têtes empilées.
- Direction de la hampe : comme MuseScore/Gould — note(s) sous la ligne du milieu → hampe en haut ; au‑dessus ou sur la ligne → hampe en bas. Pour un accord, on utilise la position moyenne (ou la note la plus éloignée du milieu).
- Tête : ovale (whole/half = blanches, quarter/eighth = noires). Attache hampe : droite de la tête (hampe haut), gauche (hampe bas).
- Ligatures (beams) : même logique que MuseScore, entre extrémités des hampes avec pente.

## 3. Raccourcis clavier (logique MuseScore)

**MuseScore :** une table centralisée de raccourcis (Edit → Preferences → Shortcuts). Chaque action a un identifiant et une séquence par défaut ; l’utilisateur peut les modifier.

**Chez nous :** on introduit un **registre central** des raccourcis (par ex. `Shortcuts` ou `KeyBindings`) : une seule source de vérité (identifiant → `QKeySequence`). Les menus et la vue (note, suppression, durée) lisent cette table. Plus tard on pourra ajouter une préférence « Raccourcis » sans tout éparpiller dans le code.

---

Référence : [MuseScore internal score representation](https://musescore.org/en/developers-handbook/references/musescore-internal-score-representation), `libmscore/note.h`, `libmscore/chord.h`, `libmscore/segment.h`.
