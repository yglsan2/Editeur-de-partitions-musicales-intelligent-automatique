# Score Editor

Éditeur de partition musicale WYSIWYG (C++) : **comme MuseScore en plus simple à utiliser, et beaucoup plus beau — comparable à LilyPond côté graphique.**  
Voir [docs/EDITOR_VISION.md](docs/EDITOR_VISION.md) pour la vision détaillée.

## Prérequis

- CMake ≥ 3.16
- Qt 6 (Core, Gui, Widgets)
- Compilateur C++20 (GCC 10+, Clang 10+)

## Compilation

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j4
./score_editor
```

## Structure

- **`include/score/core/`** — Modèle de partition : `Score`, `Staff`, `Measure`, `Note`, `Rest`, `Pitch`, `Duration`, clés, armures.
- **`include/score/renderer/`** — Mise en page et dessin : `NotationRenderer`, `NotationPainter`, constantes de layout (espacement portées, largeur de mesure, etc.).
- **`include/score/editor/`** — Interface Qt : `MainWindow`, `ScoreView` (vue scrollable avec fond type papier).

## Fonctionnalités actuelles

- **WYSIWYG** : édition directe, rendu type gravure (inspiré LilyPond / TuxGuitar). Voir [docs/EDITOR_VISION.md](docs/EDITOR_VISION.md) pour la vision produit.
- Affichage à plusieurs portées (ex. piano : clé de sol + clé de fa), clés et notes soignées (ovales, ligatures en pente).
- **Édition** : clic = sélection ou ajout, glisser = déplacer une note (hauteur + temps), **1 / 2 / 4 / 8** = durée (ronde, blanche, noire, croche), **Suppr** = supprimer. **Ctrl+Z / Ctrl+Y** = annuler / rétablir.
- Menus Fichier (Nouvelle partition, Ouvrir, Enregistrer JSON), Édition (Annuler, Rétablir), Partition (armure, dynamique), Note (articulations), Affichage (zoom). Barre de statut avec rappel des raccourcis.
- **Zoom** : Ctrl + molette ou menu Affichage.
- **Export** : Fichier > Exporter en PDF / SVG / PNG (même rendu qu’à l’écran, principe [NtEd](https://vsr.informatik.tu-chemnitz.de/staff/jan/nted/nted.xhtml)).
- **Copier / Coller** : Ctrl+C sur une note ou un silence, Ctrl+V pour coller dans la mesure courante (Édition > Copier / Coller).
- **Menu contextuel** : clic droit sur une note (Supprimer, Durée, Articulation) ou sur un silence (Supprimer), ou sur un emplacement vide (Ajouter noire).

## Suite du projet

- **Partie Python** : transcription audio (MP3/WAV/OGG) → notes + rythme + tempo, puis export vers ce moteur (MIDI/JSON).
- **Éditeur** : déplacement de notes, export PDF/MusicXML (à venir).
