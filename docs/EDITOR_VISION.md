# Vision : éditeur de partition

## Premier objectif

**Faire comme MuseScore, mais en plus simple à utiliser et beaucoup plus beau — comparable à LilyPond côté graphique.**

- **Comme MuseScore** : éditeur WYSIWYG complet (partition, portées, notes, silences, armure, chiffrage, dynamiques, articulations, export, etc.).
- **Plus simple** : interface épurée, moins de fenêtres et de palettes, raccourcis clairs (1-2-4-8, Suppr, glisser-déposer), pas besoin de tout configurer pour commencer.
- **Beaucoup plus beau** : rendu de niveau gravure (LilyPond) — clés et notes soignées, ligatures en pente, espacement lisible, antialiasing, fond type papier.

## Inspiration NtEd (pipeline de rendu unique)

[NtEd](https://vsr.informatik.tu-chemnitz.de/staff/jan/nted/nted.xhtml) est un éditeur de partition WYSIWYG léger pour Linux (successeur de NoteEdit). Son auteur s’appuie sur **Cairo** : *« Sans changer les instructions de dessin, on peut faire dessiner Cairo dans un widget, créer un PostScript, PDF, PNG ou SVG. Et si on compare le résultat : c’est toujours exactement la même image. Et c’est rapide. »* — ce qui est essentiel pour qu’un WYSIWYG réagisse en ~50 ms à la souris.

Dans ce projet on applique la **même idée** avec Qt : un **seul pipeline de dessin** (`NotationRenderer::paint(QPainter&, ...)`). L’affichage à l’écran et tout export futur (PDF, SVG, PNG) doivent appeler exactement cette même méthode avec un `QPainter` branché sur le widget ou sur un `QPdfWriter` / `QSvgGenerator` / `QImage`. Ainsi, **écran = export** (vrai WYSIWYG). Voir aussi [docs/NTED_REFERENCE.md](NTED_REFERENCE.md).

## Côté graphique : niveau LilyPond

- **Gravure soignée** : clés (sol, fa) en courbes propres, têtes de notes ovales, altérations et silences lisibles, antialiasing.
- **Règles de gravure** : direction des hampes (milieu de portée), ligatures en pente pour les groupes de croches, espacement cohérent.
- **Mise en page** : justification des lignes, alignement vertical entre portées ; à terme, polices type SMuFL/Bravura optionnelles pour un rendu encore plus proche de LilyPond.

## Côté usage : plus simple que MuseScore

- **Peu de clics** : clic = sélection ou ajout, glisser = déplacer, 1 / 2 / 4 / 8 = durée, Suppr = supprimer. Pas de mode « outil » à changer en permanence.
- **Menus courts** : Fichier, Édition (Annuler/Rétablir), Partition (armure, dynamique), Note (articulations), Affichage (zoom). Barre de statut avec rappel des raccourcis.
- **Complet quand même** : undo/redo, multi-portées (piano), export PDF (même rendu qu’à l’écran), à venir : MusicXML, playback, copier/coller.

## Checklist fonctionnelle (état actuel / cible)

| Fonctionnalité                    | État      | Source d’inspiration |
|----------------------------------|-----------|----------------------|
| Rendu clés / notes / silences     | ✅ Amélioré | LilyPond, TuxGuitar  |
| Ligatures (barres) en pente       | ✅ En cours | LilyPond             |
| Direction hampes (groupe)         | ✅ En cours | LilyPond             |
| Undo / Redo                       | ✅ En cours | Éditeurs modernes    |
| Barre de statut + raccourcis      | ✅ En cours | TuxGuitar, MuseScore |
| Clic / glisser / durée / Suppr    | ✅ Fait   | Éditeurs modernes    |
| Zoom, fond papier                 | ✅ Fait   | —                    |
| Export PDF / SVG / PNG (même pipeline) | ✅ Fait  | NtEd (Cairo)         |
| Export MusicXML                  | 🔲 Prévu  | —                    |
| Lecture (playback)                | 🔲 Prévu  | TuxGuitar            |
| Copier / coller (Ctrl+C / Ctrl+V) | ✅ Fait  | MuseScore            |
| Menu contextuel (clic droit)      | ✅ Fait   | MuseScore, NtEd      |
| Police Bravura optionnelle        | 🔲 Prévu  | LilyPond (SMuFL)     |

---

**En résumé** : même ambition qu’un MuseScore (éditeur complet), avec une interface plus simple et un rendu visuel de niveau LilyPond.
