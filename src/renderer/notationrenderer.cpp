#include "score/renderer/notationrenderer.hpp"
#include <QtCore/QPointF>
#include <QtCore/QSize>
#include <QtGui/QPainter>
#include <algorithm>
#include <cmath>
#include <vector>

namespace score {

NotationRenderer::NotationRenderer() : painter_(layout_) {}

QSizeF NotationRenderer::documentSize() const {
  const double minWidth = 520.0;
  const double minHeight = 320.0;
  if (!score_ || score_->measureCount() == 0)
    return QSizeF(minWidth, minHeight);

  int maxKeyAcc = 0;
  for (const Staff& s : score_->staves)
    if (std::abs(s.keySig) > maxKeyAcc) maxKeyAcc = std::abs(s.keySig);
  double contentWidth = layout_.clefWidth + maxKeyAcc * layout_.keySigWidth + layout_.timeSigWidth;
  contentWidth += score_->measureCount() * layout_.measureWidth;
  double braceW = (score_->staffCount() >= 2) ? layout_.systemBraceWidth : 0;
  double width = braceW + contentWidth;
  double height = layout_.scoreHeaderHeight + layout_.staffPaddingTop + layout_.staffPaddingBottom;
  height += score_->staffCount() * (layout_.staffSpacing + 4 * layout_.staffLineSpacing);

  if (width < minWidth) width = minWidth;
  if (height < minHeight) height = minHeight;
  return QSizeF(width, height);
}

double NotationRenderer::staffSystemHeight() const {
  if (!score_) return 0;
  return layout_.scoreHeaderHeight + layout_.staffPaddingTop + layout_.staffPaddingBottom
      + score_->staffCount() * (layout_.staffSpacing + 4 * layout_.staffLineSpacing);
}

void NotationRenderer::paint(QPainter& painter, const QRectF& viewport, const QPointF& scrollOffset) const {
  if (!score_) return;

  painter.save();
  painter.translate(-scrollOffset);
  QRectF docRect(0, 0, documentSize().width(), documentSize().height());
  painter.setClipRect(docRect.intersected(QRectF(viewport.translated(scrollOffset))));

  const double braceW = (score_->staffCount() >= 2) ? layout_.systemBraceWidth : 0;
  const double systemTop = layout_.scoreHeaderHeight + layout_.staffPaddingTop;
  const double systemBottom = systemTop + score_->staffCount() * (layout_.staffSpacing + 4 * layout_.staffLineSpacing) - layout_.staffSpacing + 4 * layout_.staffLineSpacing;
  const double docW = documentSize().width();

  painter_.paintScoreHeader(painter, QPointF(0, 4), score_->title, score_->composer, docW, score_->tempoBpm);

  if (score_->staffCount() >= 2)
    painter_.paintSystemBrace(painter, braceW * 0.5, systemTop, systemBottom);

  int maxKeyAcc = 0;
  for (const Staff& s : score_->staves)
    if (std::abs(s.keySig) > maxKeyAcc) maxKeyAcc = std::abs(s.keySig);
  const double firstBarX = braceW + layout_.clefWidth + maxKeyAcc * layout_.keySigWidth + layout_.timeSigWidth;
  for (int m = 0; m <= score_->measureCount(); ++m) {
    double x = firstBarX + m * layout_.measureWidth;
    painter_.paintBarLineFull(painter, x, systemTop, systemBottom, (m == score_->measureCount()));
  }

  for (int staffIdx = 0; staffIdx < score_->staffCount(); ++staffIdx) {
    const Staff& staff = score_->staves[static_cast<size_t>(staffIdx)];
    double staffTop = systemTop + staffIdx * (layout_.staffSpacing + 4 * layout_.staffLineSpacing);
    double staffLeft = braceW;

    painter_.paintClef(painter, QPointF(staffLeft, staffTop), staff.clef, 0);
    staffLeft += layout_.clefWidth;
    painter_.paintKeySignature(painter, QPointF(staffLeft, staffTop), staff.keySig, 0, staff.clef);
    if (staff.keySig != 0)
      staffLeft += std::abs(staff.keySig) * layout_.keySigWidth;

    for (int m = 0; m < staff.measureCount(); ++m) {
      const Measure* meas = staff.measureAt(m);
      if (m == 0) {
        painter_.paintTimeSignature(painter, QPointF(staffLeft, staffTop),
                                    meas->timeSig.numerator, meas->timeSig.denominator, 0);
        staffLeft += layout_.timeSigWidth;
      }

      double measureStart = staffLeft;
      QPointF staffOrigin(braceW, staffTop);
      const auto& notes = meas->notes;
      auto isBeamable = [](const Note& n) {
        return n.duration.type == DurationType::Eighth || n.duration.type == DurationType::Sixteenth || n.duration.type == DurationType::ThirtySecond;
      };
      for (size_t i = 0; i < notes.size(); ) {
        if (isBeamable(notes[i])) {
          size_t j = i;
          while (j < notes.size() && isBeamable(notes[j]) && (j == i || notes[j].offset - notes[j-1].offset <= 0.6))
            ++j;
          if (j - i >= 2) {
            double x1 = measureStart + notes[i].offset * layout_.measureWidth / meas->quarterLength();
            double x2 = measureStart + notes[j-1].offset * layout_.measureWidth / meas->quarterLength();
            double linePosFirst = midiToStaffLine(notes[i].pitch.midi, staff.clef);
            double linePosLast = midiToStaffLine(notes[j-1].pitch.midi, staff.clef);
            double avgLinePos = linePosFirst;
            if (j - i > 1) {
              double sum = linePosFirst;
              for (size_t k = i + 1; k < j; ++k) sum += midiToStaffLine(notes[k].pitch.midi, staff.clef);
              avgLinePos = sum / static_cast<double>(j - i);
            }
            bool stemUp = avgLinePos > -3.5;
            double headY1 = linePosToCenterY(linePosFirst, 0, layout_.staffLineSpacing);
            double headY2 = linePosToCenterY(linePosLast, 0, layout_.staffLineSpacing);
            double stemEndY1 = headY1 + (stemUp ? -layout_.stemLength : layout_.stemLength);
            double stemEndY2 = headY2 + (stemUp ? -layout_.stemLength : layout_.stemLength);
            painter_.paintBeam(painter, staffOrigin, x1, stemEndY1, x2, stemEndY2, stemUp);
            if (notes[i].tupletNum > 0) {
              double xCenter = (x1 + x2) * 0.5;
              painter_.paintTupletNumber(painter, staffOrigin, xCenter, stemUp ? stemEndY1 : stemEndY2, notes[i].tupletNum, stemUp);
            }
          }
          i = j;
          continue;
        }
        ++i;
      }
      {
        const double offsetTol = 1e-6;
        std::vector<std::pair<double, size_t>> offIdx;
        for (size_t ni = 0; ni < notes.size(); ++ni)
          offIdx.emplace_back(notes[ni].offset, ni);
        std::sort(offIdx.begin(), offIdx.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (size_t k = 0; k < offIdx.size(); ) {
          double x = measureStart + offIdx[k].first * layout_.measureWidth / meas->quarterLength();
          std::vector<std::pair<int,int>> midiAlterList;
          std::vector<size_t> chordNoteIndices;
          size_t j = k;
          while (j < offIdx.size() && std::abs(offIdx[j].first - offIdx[k].first) < offsetTol) {
            const Note& note = notes[offIdx[j].second];
            midiAlterList.emplace_back(note.pitch.midi, note.pitch.alter());
            chordNoteIndices.push_back(offIdx[j].second);
            ++j;
          }
          int selectedNoteIdx = -1;
          if (selection_.staffIdx == staffIdx && selection_.measureIdx == m && selection_.noteIdx >= 0) {
            for (size_t c = 0; c < chordNoteIndices.size(); ++c)
              if (chordNoteIndices[c] == static_cast<size_t>(selection_.noteIdx)) { selectedNoteIdx = static_cast<int>(c); break; }
          }
          if (midiAlterList.size() == 1) {
            const Note& note = notes[offIdx[k].second];
            bool sel = (selection_.staffIdx == staffIdx && selection_.measureIdx == m && selection_.noteIdx == static_cast<int>(offIdx[k].second));
            NotationPainter::NoteStyle style;
            style.articulation = note.articulation;
            style.ornament = note.ornament;
            style.graceType = note.graceType;
            style.tremolo = note.tremolo;
            style.fermata = note.fermata;
            painter_.paintNote(painter, staffOrigin, note.pitch.midi, note.duration, x, 0, staff.clef, sel, note.pitch.alter(), style);
          } else {
            bool arp = false;
            for (size_t i = 0; i < chordNoteIndices.size(); ++i)
              if (notes[offIdx[k + i].second].arpeggio) { arp = true; break; }
            painter_.paintChord(painter, staffOrigin, midiAlterList, notes[offIdx[k].second].duration, x, 0, staff.clef, selectedNoteIdx, arp);
          }
          k = j;
        }
      }
      for (size_t ri = 0; ri < meas->rests.size(); ++ri) {
        const Rest& rest = meas->rests[ri];
        double x = measureStart + rest.offset * layout_.measureWidth / meas->quarterLength();
        bool sel = (selection_.staffIdx == staffIdx && selection_.measureIdx == m && selection_.restIdx == static_cast<int>(ri));
        painter_.paintRest(painter, staffOrigin, rest.duration, x, 0, sel, rest.fermata);
      }
      for (const Dynamic& dyn : meas->dynamics) {
        double x = measureStart + dyn.offset * layout_.measureWidth / meas->quarterLength();
        painter_.paintDynamic(painter, staffOrigin, dyn.text, x, 0);
      }
      for (const Tie& tie : meas->ties) {
        if (tie.startNoteIdx >= notes.size() || tie.endNoteIdx >= notes.size()) continue;
        const Note& n1 = notes[tie.startNoteIdx];
        const Note& n2 = notes[tie.endNoteIdx];
        double x1 = measureStart + n1.offset * layout_.measureWidth / meas->quarterLength();
        double x2 = measureStart + n2.offset * layout_.measureWidth / meas->quarterLength();
        double linePos1 = midiToStaffLine(n1.pitch.midi, staff.clef);
        double linePos2 = midiToStaffLine(n2.pitch.midi, staff.clef);
        double y1 = linePosToCenterY(linePos1, 0, layout_.staffLineSpacing);
        double y2 = linePosToCenterY(linePos2, 0, layout_.staffLineSpacing);
        bool above = (linePos1 + linePos2) * 0.5 > -3.5;
        painter_.paintTie(painter, staffOrigin, x1, y1, x2, y2, above);
      }
      for (const Slur& slur : meas->slurs) {
        if (slur.startNoteIdx >= notes.size() || slur.endNoteIdx >= notes.size()) continue;
        const Note& n1 = notes[slur.startNoteIdx];
        const Note& n2 = notes[slur.endNoteIdx];
        double x1 = measureStart + n1.offset * layout_.measureWidth / meas->quarterLength();
        double x2 = measureStart + n2.offset * layout_.measureWidth / meas->quarterLength();
        double linePos1 = midiToStaffLine(n1.pitch.midi, staff.clef);
        double linePos2 = midiToStaffLine(n2.pitch.midi, staff.clef);
        double y1 = linePosToCenterY(linePos1, 0, layout_.staffLineSpacing);
        double y2 = linePosToCenterY(linePos2, 0, layout_.staffLineSpacing);
        painter_.paintTie(painter, staffOrigin, x1, y1, x2, y2, slur.above);
      }
      for (const Hairpin& hp : meas->hairpins) {
        double x1 = measureStart + hp.startOffset * layout_.measureWidth / meas->quarterLength();
        double x2 = measureStart + hp.endOffset * layout_.measureWidth / meas->quarterLength();
        double yCenter = 4 * layout_.staffLineSpacing + 14;
        painter_.paintHairpin(painter, staffOrigin, x1, x2, yCenter, hp.type == HairpinType::Crescendo);
      }
      {
        std::vector<std::pair<double, size_t>> noteOrder;
        for (size_t ni = 0; ni < notes.size(); ++ni)
          noteOrder.emplace_back(notes[ni].offset, ni);
        std::sort(noteOrder.begin(), noteOrder.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (size_t k = 0; k + 1 < noteOrder.size(); ++k) {
          size_t i = noteOrder[k].second;
          if (!notes[i].glissando) continue;
          size_t j = noteOrder[k + 1].second;
          const Note& n1 = notes[i];
          const Note& n2 = notes[j];
          double x1 = measureStart + n1.offset * layout_.measureWidth / meas->quarterLength();
          double x2 = measureStart + n2.offset * layout_.measureWidth / meas->quarterLength();
          double linePos1 = midiToStaffLine(n1.pitch.midi, staff.clef);
          double linePos2 = midiToStaffLine(n2.pitch.midi, staff.clef);
          double y1 = linePosToCenterY(linePos1, 0, layout_.staffLineSpacing);
          double y2 = linePosToCenterY(linePos2, 0, layout_.staffLineSpacing);
          painter_.paintGlissando(painter, staffOrigin, x1, y1, x2, y2);
        }
      }
      for (const Ottava& ot : meas->ottavas) {
        double x1 = measureStart + ot.startOffset * layout_.measureWidth / meas->quarterLength();
        double x2 = measureStart + ot.endOffset * layout_.measureWidth / meas->quarterLength();
        painter_.paintOttava(painter, staffOrigin, x1, x2, ot.semitones, true);
      }
      for (const BreathMark& bm : meas->breathMarks) {
        double x = measureStart + bm.offset * layout_.measureWidth / meas->quarterLength();
        painter_.paintBreathMark(painter, staffOrigin, x, true);
      }

      staffLeft += layout_.measureWidth;
    }

    double staffWidth = staffLeft - braceW;
    painter_.paintStaff(painter, QPointF(braceW, staffTop), staffWidth, 0);
  }

  painter.restore();
}

HitResult NotationRenderer::hitTest(QPointF docPos) const {
  HitResult out;
  if (!score_ || score_->staffCount() == 0) return out;

  const double braceW = (score_->staffCount() >= 2) ? layout_.systemBraceWidth : 0;
  const double systemTop = layout_.scoreHeaderHeight + layout_.staffPaddingTop;
  double staffLeft = braceW;
  for (int staffIdx = 0; staffIdx < score_->staffCount(); ++staffIdx) {
    const Staff& staff = score_->staves[static_cast<size_t>(staffIdx)];
    double staffTop = systemTop + staffIdx * (layout_.staffSpacing + 4 * layout_.staffLineSpacing);
    double staffBottom = staffTop + 4 * layout_.staffLineSpacing;

    double firstMeasureStart = braceW + layout_.clefWidth + std::abs(staff.keySig) * layout_.keySigWidth + layout_.timeSigWidth;
    for (int m = 0; m < staff.measureCount(); ++m) {
      const Measure* meas = staff.measureAt(m);
      double measureStart = (m == 0) ? firstMeasureStart : staffLeft;
      double measureEnd = measureStart + layout_.measureWidth;
      QPointF staffOrigin(braceW, staffTop);

      for (size_t ni = 0; ni < meas->notes.size(); ++ni) {
        const Note& note = meas->notes[ni];
        double x = measureStart + note.offset * layout_.measureWidth / meas->quarterLength();
        QRectF r = painter_.noteHeadRectDoc(staffOrigin, note.pitch.midi, x, staff.clef);
        if (r.contains(docPos)) {
          out.type = HitResult::Type::Note;
          out.staffIdx = staffIdx;
          out.measureIdx = m;
          out.noteIdx = static_cast<int>(ni);
          return out;
        }
      }
      for (size_t ri = 0; ri < meas->rests.size(); ++ri) {
        const Rest& rest = meas->rests[ri];
        double x = measureStart + rest.offset * layout_.measureWidth / meas->quarterLength();
        QRectF r = painter_.restRectDoc(staffOrigin, rest.duration, x);
        if (r.contains(docPos)) {
          out.type = HitResult::Type::Rest;
          out.staffIdx = staffIdx;
          out.measureIdx = m;
          out.restIdx = static_cast<int>(ri);
          return out;
        }
      }

      if (docPos.x() >= measureStart && docPos.x() <= measureEnd && docPos.y() >= staffTop && docPos.y() <= staffBottom) {
        double offset = (docPos.x() - measureStart) / layout_.measureWidth * meas->quarterLength();
        double linePos = ((docPos.y() - staffTop) / layout_.staffLineSpacing - 4.0) * 1.5;
        int midi = 64 - static_cast<int>(linePos * 2);
        if (staff.clef == ClefType::Bass) midi = 43 - static_cast<int>(linePos * 2);
        if (midi < 0) midi = 0;
        if (midi > 127) midi = 127;
        out.type = HitResult::Type::Insert;
        out.staffIdx = staffIdx;
        out.measureIdx = m;
        out.insertOffset = offset;
        out.insertMidi = midi;
        return out;
      }

      staffLeft = measureStart + layout_.measureWidth;
    }
  }
  return out;
}

double NotationRenderer::playbackPositionToDocumentX(double positionMs) const {
  if (!score_ || score_->staves.empty() || score_->tempoBpm <= 0)
    return -1;
  const double positionQuarter = positionMs * score_->tempoBpm / 60000.0;
  const Staff& staff0 = score_->staves[0];
  double accQuarters = 0;
  int measureIdx = 0;
  for (; measureIdx < staff0.measureCount(); ++measureIdx) {
    double len = staff0.measures[static_cast<size_t>(measureIdx)].quarterLength();
    if (accQuarters + len > positionQuarter)
      break;
    accQuarters += len;
  }
  if (measureIdx >= staff0.measureCount())
    return documentSize().width();
  const Measure& meas = staff0.measures[static_cast<size_t>(measureIdx)];
  const double offsetInMeasure = positionQuarter - accQuarters;
  const double measureQuarters = meas.quarterLength();
  int maxKeyAcc = 0;
  for (const Staff& s : score_->staves)
    if (std::abs(s.keySig) > maxKeyAcc) maxKeyAcc = std::abs(s.keySig);
  const double braceW = (score_->staffCount() >= 2) ? layout_.systemBraceWidth : 0;
  const double firstBarX = braceW + layout_.clefWidth + maxKeyAcc * layout_.keySigWidth + layout_.timeSigWidth;
  return firstBarX + measureIdx * layout_.measureWidth
      + (offsetInMeasure / measureQuarters) * layout_.measureWidth;
}

void NotationRenderer::systemVerticalBounds(double& top, double& bottom) const {
  top = layout_.scoreHeaderHeight + layout_.staffPaddingTop;
  bottom = top + staffSystemHeight() - layout_.staffPaddingTop - layout_.staffPaddingBottom;
  if (score_ && score_->staffCount() > 0)
    bottom = top + score_->staffCount() * (layout_.staffSpacing + 4 * layout_.staffLineSpacing) - layout_.staffSpacing + 4 * layout_.staffLineSpacing;
}

} // namespace score
