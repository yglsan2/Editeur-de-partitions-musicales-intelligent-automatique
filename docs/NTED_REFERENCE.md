# Référence NtEd

[NtEd](https://vsr.informatik.tu-chemnitz.de/staff/jan/nted/nted.xhtml) (1.10.18) est un éditeur de partition **WYSIWYG** pour Linux, léger et bien fait, successeur de NoteEdit. Licence GPL v2.

## Ce qu’on reprend comme idées (sans recopier du code)

### 1. Un seul pipeline de dessin = vrai WYSIWYG

NtEd repose sur **Cairo** : les mêmes appels de dessin servent à la fois au widget, au PostScript, au PDF, au PNG et au SVG. Le rendu est **strictement identique** partout, et l’auteur souligne que c’est **rapide** (réponse souris ~50 ms).

Dans notre projet :
- **Un seul chemin de rendu** : `NotationRenderer::paint(QPainter& painter, const QRectF& viewport, const QPointF& scrollOffset)`.
- L’écran utilise déjà ce `paint()` via `ScoreView::paintEvent` (qui crée un `QPainter` sur le widget).
- Tout export futur (PDF, SVG, PNG) devra **réutiliser exactement** ce même `paint()` avec un `QPainter` attaché à `QPdfWriter`, `QSvgGenerator` ou `QImage` — sans dupliquer la logique de dessin.

### 2. Fonctionnalités “léger mais complet” (cible à long terme)

NtEd propose notamment :
- Répartition des symboles sur pages et systèmes, jusqu’à 4 voix par portée.
- N‑olets (2 à 13), reprises (avec alternatives), segno / coda.
- Paroles (plusieurs lignes), notes de percussion, notes d’agrément.
- Articulations (trille, staccato, tenuto, sforzando…), dynamiques et crescendo (gourdins).
- Export PostScript, PDF, PNG, SVG ; import MusicXML, MIDI.
- Espaces personnalisables (global et par mesure), ligatures / liaisons / hampes personnalisables.

On peut s’en inspirer pour la roadmap (export PDF/SVG, espacement par mesure, plusieurs voix, etc.) sans dépendre du code NtEd.

### 3. Réactivité

Viser une réponse rapide aux événements souris (comme le ~50 ms évoqué pour NtEd) : hit-test et redraw légers, pas de calcul lourd dans le chemin critique.

## Source NtEd

- **Code** : [nted-1.10.18.tar.gz](https://vsr.informatik.tu-chemnitz.de/staff/jan/nted/sources/nted-1.10.18.tar.gz) (environ 4 Mo).
- **Doc** : [documentation en ligne (EN)](https://vsr.informatik.tu-chemnitz.de/staff/jan/nted/doc/index.html), [FAQ](https://vsr.informatik.tu-chemnitz.de/staff/jan/nted/doc/apa.html).

NtEd est en C/Cairo/Gtk. Notre stack est C++/Qt : on s’inspire des **principes** (pipeline unique, WYSIWYG, fonctionnalités) ; l’implémentation reste en Qt/QPainter.
