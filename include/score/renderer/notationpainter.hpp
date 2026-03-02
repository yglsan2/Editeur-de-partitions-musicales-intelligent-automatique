#pragma once

#include "score/core/score.hpp"
#include "score/renderer/notationlayout.hpp"
#include <QPainter>
#include <QRectF>
#include <vector>

namespace score {

// Dessine les éléments de notation sur un QPainter
class NotationPainter {
public:
  explicit NotationPainter(const LayoutConstants& layout);

  void paintStaff(QPainter& p, const QPointF& origin, double width, int staffIndex) const;
  void paintBarLine(QPainter& p, const QPointF& origin, double x, int staffIndex, bool doubleBar = false) const;
  void paintKeySignature(QPainter& p, const QPointF& origin, KeySignature keySig, int staffIndex, ClefType clef) const;
  void paintClef(QPainter& p, const QPointF& origin, ClefType clef, int staffIndex) const;
  void paintTimeSignature(QPainter& p, const QPointF& origin, int num, int denom, int staffIndex) const;
  struct NoteStyle {
    Articulation articulation = Articulation::None;
    Ornament ornament = Ornament::None;
    GraceType graceType = GraceType::None;
    TremoloType tremolo = TremoloType::None;
    bool fermata = false;
    bool arpeggio = false;
  };
  void paintNote(QPainter& p, const QPointF& origin, int midi, const Duration& dur, double x, int staffIndex, ClefType clef, bool selected, int alter, const NoteStyle& style) const;
  void paintChord(QPainter& p, const QPointF& origin, const std::vector<std::pair<int,int>>& midiAlterList, const Duration& dur, double x, int staffIndex, ClefType clef, int selectedNoteIdx, bool arpeggio = false) const;
  void paintRest(QPainter& p, const QPointF& origin, const Duration& dur, double x, int staffIndex, bool selected = false, bool fermata = false) const;
  void paintFermata(QPainter& p, const QPointF& origin, double x, double centerY, bool above) const;
  void paintOrnament(QPainter& p, const QPointF& origin, double x, double centerY, Ornament ornament, bool stemUp) const;
  void paintTremoloStrokes(QPainter& p, const QPointF& origin, double stemX, double stemTopY, double stemBottomY, int strokeCount) const;
  void paintDynamic(QPainter& p, const QPointF& origin, const std::string& text, double x, int staffIndex) const;
  void paintAccidental(QPainter& p, const QPointF& origin, int alter, double x, int staffIndex, int midi, ClefType clef) const;
  // Ligature en pente (LilyPond) : y1Staff et y2Staff = extrémité des hampes par rapport au haut de la portée
  void paintBeam(QPainter& p, const QPointF& staffOrigin, double x1, double y1Staff, double x2, double y2Staff, bool stemUp) const;
  void paintScoreHeader(QPainter& p, const QPointF& origin, const std::string& title, const std::string& composer, double width, double tempoBpm = 0) const;
  void paintSystemBrace(QPainter& p, double left, double systemTop, double systemBottom) const;
  void paintBarLineFull(QPainter& p, double x, double systemTop, double systemBottom, bool doubleBar = false) const;
  void paintTupletNumber(QPainter& p, const QPointF& staffOrigin, double xCenter, double yStaff, int number, bool stemUp) const;
  void paintTie(QPainter& p, const QPointF& staffOrigin, double x1, double y1, double x2, double y2, bool above) const;
  void paintHairpin(QPainter& p, const QPointF& staffOrigin, double x1, double x2, double yCenter, bool crescendo) const;
  void paintGlissando(QPainter& p, const QPointF& staffOrigin, double x1, double y1, double x2, double y2) const;
  void paintOttava(QPainter& p, const QPointF& staffOrigin, double x1, double x2, int semitones, bool above) const;
  void paintBreathMark(QPainter& p, const QPointF& staffOrigin, double x, bool above) const;

  // Rectangle de la tête de note en coords document (pour hit-test)
  QRectF noteHeadRectDoc(const QPointF& staffOrigin, int midi, double x, ClefType clef) const;
  QRectF restRectDoc(const QPointF& staffOrigin, const Duration& dur, double x) const;

private:
  QRectF noteHeadRect(int midi, double x, ClefType clef, int staffIndex) const;
  double lineY(int lineIndex, int staffIndex) const;
  void drawTrebleClef(QPainter& p, const QPointF& origin, int staffIndex) const;
  void drawBassClef(QPainter& p, const QPointF& origin, int staffIndex) const;

  LayoutConstants layout_;
};

} // namespace score
