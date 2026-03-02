#include "score/renderer/notationpainter.hpp"
#include <QtCore/QPointF>
#include <QtCore/QRectF>
#include <QtCore/QVector>
#include <QtGui/QPolygonF>
#include <QtGui/QColor>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <algorithm>
#include <cmath>

namespace score {

NotationPainter::NotationPainter(const LayoutConstants& layout) : layout_(layout) {}

double NotationPainter::lineY(int lineIndex, int staffIndex) const {
  double staffTop = layout_.staffPaddingTop + staffIndex * layout_.staffSpacing;
  return staffTop + (4 - lineIndex) * layout_.staffLineSpacing; // line 0 = bottom
}

void NotationPainter::paintStaff(QPainter& p, const QPointF& origin, double width, int staffIndex) const {
  double staffTop = origin.y();
  p.setPen(QPen(Qt::black, 1.0));
  for (int i = 0; i < 5; ++i) {
    double y = staffTop + i * layout_.staffLineSpacing;
    p.drawLine(QPointF(origin.x(), y), QPointF(origin.x() + width, y));
  }
}

void NotationPainter::paintBarLine(QPainter& p, const QPointF& origin, double x, int staffIndex, bool doubleBar) const {
  double staffTop = origin.y();
  double y1 = staffTop;
  double y2 = staffTop + 4 * layout_.staffLineSpacing;
  double xx = origin.x() + x;
  p.setPen(QPen(Qt::black, layout_.barLineWidth));
  p.drawLine(QPointF(xx, y1), QPointF(xx, y2));
  if (doubleBar) {
    p.drawLine(QPointF(xx + 4, y1), QPointF(xx + 4, y2));
  }
}

void NotationPainter::paintKeySignature(QPainter& p, const QPointF& origin, KeySignature keySig, int staffIndex, ClefType clef) const {
  if (keySig == 0) return;
  double staffTop = origin.y();
  double h = layout_.staffLineSpacing;
  double x = origin.x() + 4;
  p.setPen(QPen(Qt::black, 1.2));
  if (keySig > 0) {
    for (int i = 0; i < keySig && i < 7; ++i) {
      static const double sharpY[7] = { 2.0, 0.0, 3.0, 1.0, 2.5, 0.5, 3.5 };
      double y = staffTop + (4 - sharpY[i % 7]) * h * 0.5;
      p.drawLine(QPointF(x, y - 4), QPointF(x, y + 4));
      p.drawLine(QPointF(x - 1.5, y), QPointF(x + 1.5, y));
      p.drawLine(QPointF(x - 1, y + 4), QPointF(x + 1, y + 4));
      x += layout_.keySigWidth;
    }
  } else {
    for (int i = 0; i < -keySig && i < 7; ++i) {
      static const double flatY[7] = { 2.0, 0.0, 3.0, 1.0, 2.5, 0.5, 3.5 };
      double y = staffTop + (4 - flatY[i % 7]) * h * 0.5;
      p.drawEllipse(QRectF(x - 3, y - 2, 5, 4));
      x += layout_.keySigWidth;
    }
  }
}

// Clé de sol (G clef) — gravure complète (LilyPond / Bravura) : jambe, spirale, boucle haute
void NotationPainter::drawTrebleClef(QPainter& p, const QPointF& origin, int staffIndex) const {
  double y0 = origin.y();
  double h = layout_.staffLineSpacing;
  double x0 = origin.x() + 1.5;
  double u = h * 0.24;  // unité pour largeur clé ~28 px
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setRenderHint(QPainter::SmoothPixmapTransform, true);
  p.setPen(QPen(QColor(0, 0, 0), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  p.setBrush(Qt::NoBrush);
  QPainterPath path;
  // Point de départ : bas de la jambe droite
  path.moveTo(x0 + 14*u, y0 + 4.2*h);
  // Jambe droite montante
  path.lineTo(x0 + 14*u, y0 + 2.2*h);
  // Entrée dans la spirale (autour de G = 2e ligne = y0+2h)
  path.cubicTo(x0 + 14*u, y0 + 1.6*h, x0 + 12.5*u, y0 + 1.0*h, x0 + 10.8*u, y0 + 1.2*h);
  path.cubicTo(x0 + 9.2*u, y0 + 1.4*h, x0 + 8.2*u, y0 + 2.2*h, x0 + 8.2*u, y0 + 2.8*h);
  path.cubicTo(x0 + 8.2*u, y0 + 3.6*h, x0 + 9.4*u, y0 + 4.2*h, x0 + 10.8*u, y0 + 4.0*h);
  path.cubicTo(x0 + 11.8*u, y0 + 3.8*h, x0 + 12.4*u, y0 + 3.2*h, x0 + 12.2*u, y0 + 2.6*h);
  path.cubicTo(x0 + 12.0*u, y0 + 2.0*h, x0 + 11.2*u, y0 + 1.8*h, x0 + 10.6*u, y0 + 2.1*h);
  path.cubicTo(x0 + 9.8*u, y0 + 2.5*h, x0 + 9.6*u, y0 + 3.0*h, x0 + 10.2*u, y0 + 3.2*h);
  path.cubicTo(x0 + 10.6*u, y0 + 3.4*h, x0 + 11.2*u, y0 + 3.3*h, x0 + 11.4*u, y0 + 2.9*h);
  // Trait vers la boucle haute
  path.lineTo(x0 + 8.0*u, y0 - 0.2*h);
  // Boucle haute (tête du G)
  path.cubicTo(x0 + 8.0*u, y0 - 0.8*h, x0 + 10.0*u, y0 - 1.4*h, x0 + 12.8*u, y0 - 0.6*h);
  path.cubicTo(x0 + 15.2*u, y0 + 0.1*h, x0 + 15.6*u, y0 + 0.9*h, x0 + 14.2*u, y0 + 1.2*h);
  path.cubicTo(x0 + 12.6*u, y0 + 1.5*h, x0 + 10.4*u, y0 + 0.8*h, x0 + 8.0*u, y0 + 0.2*h);
  p.drawPath(path);
}

// Clé de fa (F clef) — style gravure
void NotationPainter::drawBassClef(QPainter& p, const QPointF& origin, int staffIndex) const {
  double y0 = origin.y();
  double h = layout_.staffLineSpacing;
  double x0 = origin.x() + 2.0;
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setRenderHint(QPainter::SmoothPixmapTransform, true);
  p.setPen(Qt::NoPen);
  p.setBrush(Qt::black);
  QPainterPath lobe;
  lobe.moveTo(x0 + 10, y0 + 0.6*h);
  lobe.cubicTo(x0 + 4, y0 + 1.8*h, x0 + 4, y0 + 3.2*h, x0 + 10, y0 + 3.6*h);
  lobe.cubicTo(x0 + 16, y0 + 3.0*h, x0 + 16, y0 + 1.2*h, x0 + 10, y0 + 0.6*h);
  p.drawPath(lobe);
  double r = 2.2;
  p.drawEllipse(QPointF(x0 + 4.5, y0 + 1.4*h), r, r);
  p.drawEllipse(QPointF(x0 + 4.5, y0 + 2.8*h), r, r);
}

void NotationPainter::paintClef(QPainter& p, const QPointF& origin, ClefType clef, int staffIndex) const {
  if (clef == ClefType::Treble)
    drawTrebleClef(p, origin, staffIndex);
  else if (clef == ClefType::Bass)
    drawBassClef(p, origin, staffIndex);
  else {
    // Alto/Tenor : dessin simplifié (symbole C)
    double y0 = origin.y();
    p.setPen(QPen(Qt::black, 1.5));
    p.drawArc(QRectF(origin.x() + 4, y0 + layout_.staffLineSpacing, 16, 24), 90 * 16, 180 * 16);
  }
}

void NotationPainter::paintTimeSignature(QPainter& p, const QPointF& origin, int num, int denom, int staffIndex) const {
  double y0 = origin.y();
  QFont f = p.font();
  f.setPixelSize(14);
  f.setBold(true);
  p.setFont(f);
  p.setPen(Qt::black);
  p.drawText(QRectF(origin.x(), y0, layout_.timeSigWidth, layout_.staffLineSpacing * 2),
             Qt::AlignCenter, QString("%1").arg(num));
  p.drawText(QRectF(origin.x(), y0 + layout_.staffLineSpacing * 2, layout_.timeSigWidth, layout_.staffLineSpacing * 2),
             Qt::AlignCenter, QString("%1").arg(denom));
}

QRectF NotationPainter::noteHeadRect(int midi, double x, ClefType clef, int staffIndex) const {
  double linePos = midiToStaffLine(midi, clef);
  double staffTop = layout_.staffPaddingTop + staffIndex * layout_.staffSpacing;
  double centerY = linePosToCenterY(linePos, staffTop, layout_.staffLineSpacing);
  return QRectF(x - layout_.noteHeadWidth / 2, centerY - layout_.noteHeadHeight / 2,
                layout_.noteHeadWidth, layout_.noteHeadHeight);
}

QRectF NotationPainter::noteHeadRectDoc(const QPointF& staffOrigin, int midi, double x, ClefType clef) const {
  double linePos = midiToStaffLine(midi, clef);
  double staffTop = staffOrigin.y();
  double centerY = linePosToCenterY(linePos, staffTop, layout_.staffLineSpacing);
  return QRectF(staffOrigin.x() + x - layout_.noteHeadWidth / 2,
                centerY - layout_.noteHeadHeight / 2,
                layout_.noteHeadWidth, layout_.noteHeadHeight);
}

QRectF NotationPainter::restRectDoc(const QPointF& staffOrigin, const Duration& dur, double x) const {
  double staffTop = staffOrigin.y();
  double h = layout_.staffLineSpacing;
  double centerY;
  switch (dur.type) {
  case DurationType::Whole:  centerY = staffTop + 3.5 * h; break;
  case DurationType::Half:   centerY = staffTop + 2.0 * h; break;
  default:                  centerY = staffTop + 2.0 * h; break;
  }
  double w = 14, rh = 12;
  if (dur.type == DurationType::Eighth || dur.type == DurationType::Sixteenth || dur.type == DurationType::ThirtySecond)
    rh = 20;
  return QRectF(staffOrigin.x() + x - w/2, centerY - rh/2, w, rh);
}

// Altérations — à gauche de la tête, alignées sur la hauteur de la note
void NotationPainter::paintAccidental(QPainter& p, const QPointF& origin, int alter, double x, int staffIndex, int midi, ClefType clef) const {
  if (alter == 0) return;
  double staffTop = origin.y();
  double linePos = midiToStaffLine(midi, clef);
  double centerY = linePosToCenterY(linePos, staffTop, layout_.staffLineSpacing);
  double ax = origin.x() + x - layout_.noteHeadWidth / 2 - 10;
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(QPen(Qt::black, 1.3, Qt::SolidLine, Qt::FlatCap));
  if (alter == 1) {
    double v = layout_.staffLineSpacing * 0.5;
    p.drawLine(QPointF(ax + 1, centerY - 2.5*v), QPointF(ax + 3, centerY + 2.5*v));
    p.drawLine(QPointF(ax + 3, centerY - 2.5*v), QPointF(ax + 5, centerY + 2.5*v));
    p.drawLine(QPointF(ax + 2.5, centerY - 3*v), QPointF(ax + 2.5, centerY + 3*v));
    p.drawLine(QPointF(ax + 4.5, centerY - 3*v), QPointF(ax + 4.5, centerY + 3*v));
  } else if (alter == -1) {
    double v = layout_.staffLineSpacing * 0.5;
    p.drawLine(QPointF(ax + 5, centerY - 2.8*v), QPointF(ax + 9, centerY + 2.8*v));
    p.setBrush(Qt::black);
    p.setPen(Qt::NoPen);
    QRectF oval(ax + 6.5, centerY + 0.8*v, 3.2, 2.6);
    p.drawEllipse(oval);
  }
}

// Ligature en pente type LilyPond : quadrilatère reliant les extrémités des hampes
void NotationPainter::paintBeam(QPainter& p, const QPointF& staffOrigin, double x1, double y1Staff, double x2, double y2Staff, bool stemUp) const {
  const double beamH = 2.8;
  double baseY = staffOrigin.y();
  double y1 = baseY + y1Staff;
  double y2 = baseY + y2Staff;
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(Qt::NoPen);
  p.setBrush(Qt::black);
  QPolygonF quad;
  if (stemUp) {
    quad << QPointF(staffOrigin.x() + x1, y1 - beamH)
         << QPointF(staffOrigin.x() + x2, y2 - beamH)
         << QPointF(staffOrigin.x() + x2, y2 + beamH)
         << QPointF(staffOrigin.x() + x1, y1 + beamH);
  } else {
    quad << QPointF(staffOrigin.x() + x1, y1)
         << QPointF(staffOrigin.x() + x2, y2)
         << QPointF(staffOrigin.x() + x2, y2 + beamH * 2)
         << QPointF(staffOrigin.x() + x1, y1 + beamH * 2);
  }
  p.drawPolygon(quad);
}

void NotationPainter::paintScoreHeader(QPainter& p, const QPointF& origin, const std::string& title, const std::string& composer, double width, double tempoBpm) const {
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(Qt::black);
  p.setBrush(Qt::NoBrush);
  if (!title.empty()) {
    QFont f = p.font();
    f.setPointSizeF(14);
    f.setBold(true);
    p.setFont(f);
    p.drawText(QRectF(origin.x(), origin.y(), width, 22), Qt::AlignCenter, QString::fromStdString(title));
  }
  if (!composer.empty()) {
    QFont f = p.font();
    f.setPointSizeF(10);
    f.setBold(false);
    p.setFont(f);
    p.drawText(QRectF(origin.x(), origin.y() + 22, width, 18), Qt::AlignCenter, QString::fromStdString(composer));
  }
  if (tempoBpm > 0) {
    QFont f = p.font();
    f.setPointSizeF(9);
    p.setFont(f);
    p.drawText(QRectF(origin.x(), origin.y() + 40, width * 0.3, 14), Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromUtf8("♩ = %1").arg(static_cast<int>(tempoBpm)));
  }
}

void NotationPainter::paintSystemBrace(QPainter& p, double left, double systemTop, double systemBottom) const {
  double w = layout_.systemBraceWidth;
  double midY = (systemTop + systemBottom) * 0.5;
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(QPen(Qt::black, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  p.setBrush(Qt::NoBrush);
  QPainterPath path;
  path.moveTo(left + w, systemTop);
  path.cubicTo(left, systemTop, left, midY - 8, left + 3, midY);
  path.cubicTo(left, midY + 8, left, systemBottom, left + w, systemBottom);
  p.drawPath(path);
}

void NotationPainter::paintBarLineFull(QPainter& p, double x, double systemTop, double systemBottom, bool doubleBar) const {
  p.setPen(QPen(Qt::black, layout_.barLineWidth));
  p.drawLine(QPointF(x, systemTop), QPointF(x, systemBottom));
  if (doubleBar) {
    p.drawLine(QPointF(x + 4, systemTop), QPointF(x + 4, systemBottom));
  }
}

void NotationPainter::paintTupletNumber(QPainter& p, const QPointF& staffOrigin, double xCenter, double yStaff, int number, bool stemUp) const {
  double y = staffOrigin.y() + yStaff + (stemUp ? layout_.stemLength * 0.4 : -layout_.stemLength * 0.3);
  QFont f = p.font();
  f.setPointSize(10);
  f.setItalic(true);
  p.setFont(f);
  p.setPen(Qt::black);
  p.setBrush(Qt::NoBrush);
  p.drawText(QRectF(staffOrigin.x() + xCenter - 10, y - 8, 20, 14), Qt::AlignCenter, QString::number(number));
}

void NotationPainter::paintTie(QPainter& p, const QPointF& staffOrigin, double x1, double y1, double x2, double y2, bool above) const {
  double cx = (x1 + x2) * 0.5;
  double cy = above ? (y1 + y2) * 0.5 - 12 : (y1 + y2) * 0.5 + 12;
  double dist = std::sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
  double ctrl = std::max(8.0, dist * 0.5);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(QPen(Qt::black, 1.2, Qt::SolidLine, Qt::RoundCap));
  p.setBrush(Qt::NoBrush);
  QPainterPath path;
  path.moveTo(staffOrigin.x() + x1, staffOrigin.y() + y1);
  if (above)
    path.cubicTo(staffOrigin.x() + cx + ctrl, staffOrigin.y() + cy - ctrl, staffOrigin.x() + cx + ctrl, staffOrigin.y() + cy + ctrl, staffOrigin.x() + x2, staffOrigin.y() + y2);
  else
    path.cubicTo(staffOrigin.x() + cx - ctrl, staffOrigin.y() + cy + ctrl, staffOrigin.x() + cx - ctrl, staffOrigin.y() + cy - ctrl, staffOrigin.x() + x2, staffOrigin.y() + y2);
  p.drawPath(path);
}

void NotationPainter::paintHairpin(QPainter& p, const QPointF& staffOrigin, double x1, double x2, double yCenter, bool crescendo) const {
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(QPen(Qt::black, 1.5, Qt::SolidLine, Qt::RoundCap));
  p.setBrush(Qt::NoBrush);
  const double ox = staffOrigin.x();
  const double oy = staffOrigin.y();
  const double h = 8;
  if (crescendo) {
    p.drawLine(QPointF(ox + x1, oy + yCenter), QPointF(ox + x2, oy + yCenter - h));
    p.drawLine(QPointF(ox + x1, oy + yCenter), QPointF(ox + x2, oy + yCenter + h));
  } else {
    p.drawLine(QPointF(ox + x1, oy + yCenter - h), QPointF(ox + x2, oy + yCenter));
    p.drawLine(QPointF(ox + x1, oy + yCenter + h), QPointF(ox + x2, oy + yCenter));
  }
}

void NotationPainter::paintGlissando(QPainter& p, const QPointF& staffOrigin, double x1, double y1, double x2, double y2) const {
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(QPen(Qt::black, 1.0, Qt::SolidLine, Qt::RoundCap));
  p.setBrush(Qt::NoBrush);
  p.drawLine(QPointF(staffOrigin.x() + x1, staffOrigin.y() + y1), QPointF(staffOrigin.x() + x2, staffOrigin.y() + y2));
  QFont f = p.font();
  f.setPixelSize(10);
  f.setItalic(true);
  p.setFont(f);
  double mx = (x1 + x2) * 0.5;
  double my = (y1 + y2) * 0.5 - 6;
  p.drawText(QRectF(staffOrigin.x() + mx - 18, my - 6, 36, 12), Qt::AlignCenter, QStringLiteral("gliss."));
}

void NotationPainter::paintOttava(QPainter& p, const QPointF& staffOrigin, double x1, double x2, int semitones, bool above) const {
  QFont f = p.font();
  f.setPixelSize(12);
  f.setItalic(true);
  p.setFont(f);
  p.setPen(Qt::black);
  const double y = staffOrigin.y() + (above ? -20 : 4 * layout_.staffLineSpacing + 18);
  QString text = (semitones == 12) ? QStringLiteral("8va") : (semitones == -12) ? QStringLiteral("8vb") : QStringLiteral("8va");
  if (semitones == 24) text = QStringLiteral("15ma");
  else if (semitones == -24) text = QStringLiteral("15mb");
  p.drawText(QRectF(staffOrigin.x() + x1, y - 8, 28, 14), Qt::AlignLeft, text);
  p.drawLine(QPointF(staffOrigin.x() + x1 + 24, y), QPointF(staffOrigin.x() + x2, y));
}

void NotationPainter::paintBreathMark(QPainter& p, const QPointF& staffOrigin, double x, bool above) const {
  const double y = staffOrigin.y() + (above ? -16 : 4 * layout_.staffLineSpacing + 14);
  p.setPen(QPen(Qt::black, 1.2));
  p.setBrush(Qt::NoBrush);
  QFont f = p.font();
  f.setPixelSize(14);
  p.setFont(f);
  p.drawText(QRectF(staffOrigin.x() + x - 4, y - 10, 12, 14), Qt::AlignCenter, QStringLiteral(","));
}

// Note : logique type LilyPond / MuseScore / Gould
void NotationPainter::paintNote(QPainter& p, const QPointF& origin, int midi, const Duration& dur, double x, int staffIndex, ClefType clef, bool selected, int alter, const NoteStyle& style) const {
  double staffTop = origin.y();
  double linePos = midiToStaffLine(midi, clef);
  double centerY = linePosToCenterY(linePos, staffTop, layout_.staffLineSpacing);
  const bool isGrace = (style.graceType != GraceType::None);
  const double scale = isGrace ? 0.65 : 1.0;
  const double headW = layout_.noteHeadWidth * scale;
  const double headH = layout_.noteHeadHeight * scale;
  const double stemLen = layout_.stemLength * scale;

  if (alter != 0)
    paintAccidental(p, origin, alter, x, staffIndex, midi, clef);

  QRectF headRect(origin.x() + x - headW / 2, centerY - headH / 2, headW, headH);

  if (selected) {
    p.setPen(QPen(QColor(50, 120, 200), 2));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(headRect.adjusted(-2, -2, 2, 2), 3, 3);
  }
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(Qt::NoPen);
  p.setBrush(Qt::black);
  QPainterPath oval;
  oval.addEllipse(headRect);
  p.drawPath(oval);

  bool stemUp = (linePos > -3.5);
  double stemX = stemUp ? headRect.right() : headRect.left();
  double stemEndY = stemUp ? (centerY - stemLen) : (centerY + stemLen);
  p.setPen(QPen(Qt::black, layout_.stemWidth, Qt::SolidLine, Qt::FlatCap));
  p.drawLine(QPointF(stemX, centerY), QPointF(stemX, stemEndY));

  if (style.graceType == GraceType::Acciaccatura) {
    p.setPen(QPen(Qt::black, 1.2));
    p.drawLine(QPointF(stemX - 2, stemEndY), QPointF(stemX + 2, stemUp ? stemEndY + 14 : stemEndY - 14));
  }

  double articY = stemUp ? (stemEndY - 4) : (stemEndY + 4);
  switch (style.articulation) {
  case Articulation::Staccato:
    p.setBrush(Qt::black);
    p.drawEllipse(QRectF(origin.x() + x - 2, articY - 2, 4, 4));
    break;
  case Articulation::Staccatissimo:
    p.setPen(QPen(Qt::black, 1.5));
    p.setBrush(Qt::NoBrush);
    p.drawLine(QPointF(origin.x() + x - 2, articY + 4), QPointF(origin.x() + x + 2, articY - 4));
    break;
  case Articulation::Accent: {
    double accY = stemUp ? (centerY - stemLen - 6) : (centerY + stemLen + 6);
    p.setPen(QPen(Qt::black, 1.5));
    p.drawLine(QPointF(origin.x() + x - 8, accY + 4), QPointF(origin.x() + x, accY - 2));
    p.drawLine(QPointF(origin.x() + x, accY - 2), QPointF(origin.x() + x + 8, accY + 4));
    break;
  }
  case Articulation::Marcato: {
    double accY = stemUp ? (centerY - stemLen - 8) : (centerY + stemLen + 8);
    p.setPen(QPen(Qt::black, 1.8));
    p.drawLine(QPointF(origin.x() + x, accY + 6), QPointF(origin.x() + x - 5, accY - 6));
    p.drawLine(QPointF(origin.x() + x, accY + 6), QPointF(origin.x() + x + 5, accY - 6));
    break;
  }
  case Articulation::Tenuto:
    p.setPen(QPen(Qt::black, 2));
    p.drawLine(QPointF(origin.x() + x - 6, articY), QPointF(origin.x() + x + 6, articY));
    break;
  case Articulation::Portato:
    p.setBrush(Qt::black);
    p.drawEllipse(QRectF(origin.x() + x - 2, articY - 2, 4, 4));
    p.setPen(QPen(Qt::black, 1.5));
    p.drawLine(QPointF(origin.x() + x - 5, articY + 6), QPointF(origin.x() + x + 5, articY + 6));
    break;
  default:
    break;
  }

  if (style.tremolo != TremoloType::None) {
    double tTop = std::min(centerY, stemEndY);
    double tBottom = std::max(centerY, stemEndY);
    paintTremoloStrokes(p, origin, stemX, tTop, tBottom, static_cast<int>(style.tremolo));
  }
  if (style.ornament != Ornament::None)
    paintOrnament(p, origin, x, centerY, style.ornament, stemUp);
  if (style.fermata)
    paintFermata(p, origin, x, centerY, stemUp);
}

void NotationPainter::paintChord(QPainter& p, const QPointF& origin, const std::vector<std::pair<int,int>>& midiAlterList, const Duration& dur, double x, int staffIndex, ClefType clef, int selectedNoteIdx, bool arpeggio) const {
  if (midiAlterList.empty()) return;
  double staffTop = origin.y();
  std::vector<std::pair<int,int>> sorted(midiAlterList);
  std::sort(sorted.begin(), sorted.end(), [](const std::pair<int,int>& a, const std::pair<int,int>& b) { return a.first < b.first; });
  std::vector<double> centerYs;
  centerYs.reserve(sorted.size());
  for (const auto& ma : sorted) {
    double linePos = midiToStaffLine(ma.first, clef);
    centerYs.push_back(linePosToCenterY(linePos, staffTop, layout_.staffLineSpacing));
  }
  double avgLinePos = 0;
  for (const auto& ma : sorted)
    avgLinePos += midiToStaffLine(ma.first, clef);
  avgLinePos /= static_cast<double>(sorted.size());
  bool stemUp = avgLinePos > -3.5;
  double topY = *std::min_element(centerYs.begin(), centerYs.end());
  double bottomY = *std::max_element(centerYs.begin(), centerYs.end());
  for (size_t i = 0; i < sorted.size(); ++i) {
    if (sorted[i].second != 0)
      paintAccidental(p, origin, sorted[i].second, x, staffIndex, sorted[i].first, clef);
  }
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(Qt::NoPen);
  p.setBrush(Qt::black);
  double stemX = 0;
  for (size_t i = 0; i < sorted.size(); ++i) {
    double cy = centerYs[i];
    QRectF headRect(origin.x() + x - layout_.noteHeadWidth / 2, cy - layout_.noteHeadHeight / 2, layout_.noteHeadWidth, layout_.noteHeadHeight);
    if (selectedNoteIdx >= 0 && static_cast<size_t>(selectedNoteIdx) == i) {
      p.setPen(QPen(QColor(50, 120, 200), 2));
      p.setBrush(Qt::NoBrush);
      p.drawRoundedRect(headRect.adjusted(-2, -2, 2, 2), 3, 3);
      p.setPen(Qt::NoPen);
      p.setBrush(Qt::black);
    }
    QPainterPath oval;
    oval.addEllipse(headRect);
    p.drawPath(oval);
    if (stemUp) stemX = std::max(stemX, headRect.right());
    else stemX = (i == 0) ? headRect.left() : std::min(stemX, headRect.left());
  }
  if (!stemUp && sorted.size() > 1) {
    double leftX = origin.x() + x + layout_.noteHeadWidth / 2;
    for (size_t i = 0; i < sorted.size(); ++i) {
      double cy = centerYs[i];
      QRectF hr(origin.x() + x - layout_.noteHeadWidth / 2, cy - layout_.noteHeadHeight / 2, layout_.noteHeadWidth, layout_.noteHeadHeight);
      leftX = std::min(leftX, hr.left());
    }
    stemX = leftX;
  }
  double stemStartY = stemUp ? bottomY : topY;
  double stemEndY = stemUp ? (topY - layout_.stemLength) : (bottomY + layout_.stemLength);
  p.setPen(QPen(Qt::black, layout_.stemWidth, Qt::SolidLine, Qt::FlatCap));
  p.drawLine(QPointF(stemX, stemStartY), QPointF(stemX, stemEndY));
  if (arpeggio) {
    const double arpX = stemUp ? stemX + 6 : stemX - 6;
    const double y1 = stemUp ? stemEndY : stemStartY;
    const double y2 = stemUp ? stemStartY : stemEndY;
    const int segments = 8;
    p.setPen(QPen(Qt::black, 1.0));
    for (int i = 0; i < segments; ++i) {
      double ya = y1 + (y2 - y1) * i / segments;
      double yb = y1 + (y2 - y1) * (i + 1) / segments;
      p.drawLine(QPointF(arpX, ya), QPointF(arpX + 4, (ya + yb) * 0.5));
      p.drawLine(QPointF(arpX + 4, (ya + yb) * 0.5), QPointF(arpX, yb));
    }
  }
}

void NotationPainter::paintDynamic(QPainter& p, const QPointF& origin, const std::string& text, double x, int staffIndex) const {
  double staffTop = origin.y();
  double belowStaff = staffTop + 4 * layout_.staffLineSpacing + 12;
  QFont f = p.font();
  f.setPixelSize(12);
  f.setItalic(true);
  p.setFont(f);
  p.setPen(Qt::black);
  p.setBrush(Qt::NoBrush);
  QString qtext = QString::fromStdString(text);
  QRectF r(origin.x() + x - 10, belowStaff - 8, 20, 14);
  p.drawText(r, Qt::AlignCenter, qtext);
}

void NotationPainter::paintFermata(QPainter& p, const QPointF& origin, double x, double centerY, bool above) const {
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(Qt::NoPen);
  p.setBrush(Qt::black);
  const double dy = above ? -18 : 18;
  const double cx = origin.x() + x;
  QPainterPath path;
  if (above) {
    path.moveTo(cx, centerY + dy);
    path.cubicTo(cx - 12, centerY + dy, cx - 12, centerY + dy + 14, cx, centerY + dy + 14);
    path.cubicTo(cx + 12, centerY + dy + 14, cx + 12, centerY + dy, cx, centerY + dy);
  } else {
    path.moveTo(cx, centerY + dy);
    path.cubicTo(cx + 12, centerY + dy, cx + 12, centerY + dy - 14, cx, centerY + dy - 14);
    path.cubicTo(cx - 12, centerY + dy - 14, cx - 12, centerY + dy, cx, centerY + dy);
  }
  path.closeSubpath();
  p.drawPath(path);
  p.setPen(QPen(Qt::black, 1.5));
  p.setBrush(Qt::NoBrush);
  p.drawEllipse(QRectF(cx - 4, centerY + dy - 2, 8, 4));
}

void NotationPainter::paintOrnament(QPainter& p, const QPointF& origin, double x, double centerY, Ornament ornament, bool stemUp) const {
  const double y = centerY + (stemUp ? -22 : 22);
  const double cx = origin.x() + x;
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(QPen(Qt::black, 1.2));
  p.setBrush(Qt::NoBrush);
  switch (ornament) {
  case Ornament::Trill:
    p.drawLine(QPointF(cx - 6, y - 4), QPointF(cx + 6, y + 4));
    p.drawLine(QPointF(cx - 6, y + 4), QPointF(cx + 6, y - 4));
    break;
  case Ornament::Mordent:
    p.drawLine(QPointF(cx - 8, y), QPointF(cx, y - 6));
    p.drawLine(QPointF(cx, y - 6), QPointF(cx + 8, y));
    break;
  case Ornament::InvertedMordent:
    p.drawLine(QPointF(cx - 8, y), QPointF(cx, y + 6));
    p.drawLine(QPointF(cx, y + 6), QPointF(cx + 8, y));
    break;
  case Ornament::Turn:
    p.drawLine(QPointF(cx - 6, y - 4), QPointF(cx, y));
    p.drawLine(QPointF(cx, y), QPointF(cx + 6, y - 4));
    p.drawLine(QPointF(cx, y), QPointF(cx - 4, y + 4));
    p.drawLine(QPointF(cx, y), QPointF(cx + 4, y + 4));
    break;
  case Ornament::InvertedTurn:
    p.drawLine(QPointF(cx - 6, y + 4), QPointF(cx, y));
    p.drawLine(QPointF(cx, y), QPointF(cx + 6, y + 4));
    p.drawLine(QPointF(cx, y), QPointF(cx - 4, y - 4));
    p.drawLine(QPointF(cx, y), QPointF(cx + 4, y - 4));
    break;
  default:
    break;
  }
}

void NotationPainter::paintTremoloStrokes(QPainter& p, const QPointF& origin, double stemX, double stemTopY, double stemBottomY, int strokeCount) const {
  if (strokeCount <= 0) return;
  const double strokeLen = 6;
  const double gap = (stemBottomY - stemTopY) / (strokeCount + 1);
  p.setPen(QPen(Qt::black, 1.2));
  for (int i = 0; i < strokeCount; ++i) {
    double y = stemTopY + gap * (i + 1);
    p.drawLine(QPointF(stemX - strokeLen, y), QPointF(stemX + strokeLen, y));
  }
}

// Silences — placement standard (Gould / LilyPond) : whole sous ligne 4, half sur ligne 3, quarter au centre
void NotationPainter::paintRest(QPainter& p, const QPointF& origin, const Duration& dur, double x, int staffIndex, bool selected, bool fermata) const {
  double staffTop = origin.y();
  double h = layout_.staffLineSpacing;
  double cx = origin.x() + x;
  double centerY;
  switch (dur.type) {
  case DurationType::Whole:  centerY = staffTop + 3.5 * h; break;  // sous la 4e ligne
  case DurationType::Half:   centerY = staffTop + 2.0 * h; break;  // sur la 3e ligne
  default:                   centerY = staffTop + 2.0 * h; break;  // quarter, eighth : autour du centre
  }
  QRectF restRect(cx - 7, centerY - 6, 14, 12);
  if (dur.type == DurationType::Eighth || dur.type == DurationType::Sixteenth || dur.type == DurationType::ThirtySecond)
    restRect = QRectF(cx - 4, centerY - 10, 8, 20);

  if (selected) {
    p.setPen(QPen(QColor(50, 120, 200), 2));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(restRect.adjusted(-2, -2, 2, 2), 2, 2);
  }
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(Qt::NoPen);
  p.setBrush(Qt::black);

  switch (dur.type) {
  case DurationType::Whole: {
    QRectF r(cx - 6, centerY - 2.8, 12, 5.6);
    p.drawEllipse(r);
    break;
  }
  case DurationType::Half: {
    QRectF r(cx - 5, centerY - 2, 10, 4);
    p.drawRect(r);
    break;
  }
  case DurationType::Quarter: {
    QPainterPath path;
    path.moveTo(cx - 3.5, centerY);
    path.quadTo(cx + 2, centerY - 4, cx + 3.5, centerY);
    path.quadTo(cx + 2, centerY + 4, cx - 3.5, centerY);
    p.drawPath(path);
    break;
  }
  case DurationType::Eighth:
  case DurationType::Sixteenth:
  case DurationType::ThirtySecond: {
    p.drawRoundedRect(QRectF(cx - 2.5, centerY - 8, 5, 16), 1.2, 1.2);
    break;
  }
  }
  if (fermata)
    paintFermata(p, origin, x, centerY, true);
}

} // namespace score
