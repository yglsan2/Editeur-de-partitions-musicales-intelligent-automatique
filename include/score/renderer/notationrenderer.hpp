#pragma once

#include "score/core/score.hpp"
#include "score/renderer/notationlayout.hpp"
#include "score/renderer/notationpainter.hpp"
#include <QPainter>
#include <QRectF>
#include <QSize>

namespace score {

// Résultat d'un clic : soit une note/silence, soit un point d'insertion
struct HitResult {
  enum class Type { None, Note, Rest, Insert };
  Type type = Type::None;
  int staffIdx = -1;
  int measureIdx = -1;
  int noteIdx = -1;   // pour Note
  int restIdx = -1;   // pour Rest
  double insertOffset = 0;  // pour Insert
  int insertMidi = 60;       // pour Insert
};

// Sélection courante (indices, -1 = non sélectionné)
struct Selection {
  int staffIdx = -1;
  int measureIdx = -1;
  int noteIdx = -1;
  int restIdx = -1;
  bool hasSelection() const { return staffIdx >= 0 && (noteIdx >= 0 || restIdx >= 0); }
};

// Rendu complet d'une partition : calcule la taille et peint.
// Principe NtEd : un seul pipeline de dessin pour écran et export (PDF/SVG/PNG)
// afin que ce qui s'affiche soit strictement identique à ce qui est exporté (WYSIWYG).
class NotationRenderer {
public:
  NotationRenderer();

  void setScore(const Score* s) { score_ = s; }
  const Score* score() const { return score_; }
  void setSelection(const Selection& sel) { selection_ = sel; }

  LayoutConstants& layout() { return layout_; }
  const LayoutConstants& layout() const { return layout_; }

  QSizeF documentSize() const;
  /// Dessin unique : à utiliser pour le widget ET pour tout export (PDF, SVG, PNG).
  void paint(QPainter& painter, const QRectF& viewport, const QPointF& scrollOffset) const;

  // Clic en coordonnées document → élément sous le curseur ou point d'insertion
  HitResult hitTest(QPointF docPos) const;

  /// Position X en coordonnées document du curseur de lecture (positionMs en millisecondes depuis le début).
  /// Retourne -1 si hors partition ou pas de score.
  double playbackPositionToDocumentX(double positionMs) const;
  /// Bords verticalux du système (portées) en coordonnées document, pour tracer le curseur de lecture.
  void systemVerticalBounds(double& top, double& bottom) const;

private:
  double staffSystemHeight() const;

  const Score* score_ = nullptr;
  LayoutConstants layout_;
  NotationPainter painter_;
  Selection selection_;
};

} // namespace score
