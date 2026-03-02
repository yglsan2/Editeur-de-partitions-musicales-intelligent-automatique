#include "score/editor/scoreview.hpp"
#include "score/editor/undocommands.hpp"
#include "score/editor/shortcuts.hpp"
#include "score/core/types.hpp"
#include <QtGui/QUndoStack>
#include <QtCore/QSize>
#include <QtGui/QPainter>
#include <QtGui/QPaintEvent>
#include <QtGui/QResizeEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QWheelEvent>
#include <QtGui/QContextMenuEvent>
#include <QtWidgets/QMenu>
#include <QtWidgets/QApplication>
#include <QtGui/QClipboard>
#include "score/renderer/notationlayout.hpp"
#include <QtWidgets/QScrollArea>
#include <QtCore/Qt>
#include <QtGui/QPolygonF>
#include <QtGui/QLinearGradient>
#include <algorithm>
#include <cmath>
#include <QStringList>

namespace score {

ScoreView::ScoreView(QWidget* parent) : QWidget(parent) {
  setFocusPolicy(Qt::StrongFocus);
  playbackPaintTimer_.setInterval(16);
  playbackPaintTimer_.setSingleShot(true);
  connect(&playbackPaintTimer_, &QTimer::timeout, this, &ScoreView::onPlaybackPaintTimeout);
}

QPointF ScoreView::widgetToDoc(QPointF wp) const {
  if (zoom_ <= 0) return wp;
  return QPointF(wp.x() / zoom_, wp.y() / zoom_);
}

void ScoreView::setZoom(double z) {
  zoom_ = std::clamp(z, 0.5, 4.0);
  updateSizeFromScore();
  update();
}

void ScoreView::updateSizeFromScore() {
  if (!score_) {
    setMinimumSize(400, 200);
    resize(400, 200);
    return;
  }
  QSizeF doc = renderer_.documentSize();
  const int maxDim = 16384;
  int w = static_cast<int>(doc.width() * zoom_);
  int h = static_cast<int>(doc.height() * zoom_);
  if (w <= 0 || h <= 0) { w = 400; h = 200; }
  if (w > maxDim) w = maxDim;
  if (h > maxDim) h = maxDim;
  QSize sz(w, h);
  setMinimumSize(sz);
  resize(sz);
  updateGeometry();
}

void ScoreView::setScore(Score* s) {
  score_ = s;
  renderer_.setScore(s);
  selection_ = Selection();
  renderer_.setSelection(selection_);
  updateSizeFromScore();
  update();
}

QSize ScoreView::sizeHint() const {
  if (!score_)
    return QSize(800, 400);
  QSizeF doc = renderer_.documentSize();
  return QSize(static_cast<int>(doc.width() * zoom_), static_cast<int>(doc.height() * zoom_));
}

void ScoreView::setPlaybackPositionMs(double positionMs) {
  if (std::fabs(playbackPositionMs_ - positionMs) < 0.05)
    return;
  playbackPositionMs_ = positionMs;
  playbackInterpolateTimer_.restart();
  if (!playbackPaintTimer_.isActive())
    playbackPaintTimer_.start();
  update();
}

void ScoreView::onPlaybackPaintTimeout() {
  if (playbackPositionMs_ < 0) return;
  update();
  if (playbackInterpolateTimer_.isValid() && playbackInterpolateTimer_.elapsed() < 100)
    playbackPaintTimer_.start();
}

void ScoreView::clearPlaybackPosition() {
  if (playbackPositionMs_ < 0)
    return;
  playbackPositionMs_ = -1;
  playbackPaintTimer_.stop();
  update();
}

void ScoreView::paintEvent(QPaintEvent* event) {
  Q_UNUSED(event);
  QPainter p(this);
  p.fillRect(rect(), QColor(253, 251, 245));  // papier légèrement ivoire (LilyPond)
  if (!score_) return;
  p.save();
  p.scale(zoom_, zoom_);
  renderer_.paint(p, QRectF(0, 0, width() / zoom_, height() / zoom_), scrollOffset_);
  if (playbackPositionMs_ >= 0) {
    double drawMs = playbackPositionMs_;
    if (playbackInterpolateTimer_.isValid() && playbackInterpolateTimer_.elapsed() < 50)
      drawMs += static_cast<double>(playbackInterpolateTimer_.elapsed());
    const double cursorX = renderer_.playbackPositionToDocumentX(drawMs);
    if (cursorX >= 0) {
      double sysTop = 0, sysBottom = 0;
      renderer_.systemVerticalBounds(sysTop, sysBottom);
      p.setRenderHint(QPainter::Antialiasing, true);
      const double lineW = 2.5;
      const double headH = 14.0;
      const QColor fillColor(30, 120, 220);
      const QColor shadowColor(0, 0, 0, 60);
      const double x = cursorX;
      QPolygonF head;
      head << QPointF(x, sysTop) << QPointF(x - 8, sysTop + headH) << QPointF(x + 8, sysTop + headH);
      p.setPen(Qt::NoPen);
      p.setBrush(shadowColor);
      p.translate(1, 1);
      p.drawPolygon(head);
      p.translate(-1, -1);
      QLinearGradient grad(x, sysTop, x, sysTop + headH);
      grad.setColorAt(0, fillColor);
      grad.setColorAt(1, fillColor.darker(115));
      p.setBrush(grad);
      p.drawPolygon(head);
      p.setPen(QPen(fillColor, lineW));
      p.setBrush(Qt::NoBrush);
      p.drawLine(QPointF(x, sysTop + headH), QPointF(x, sysBottom));
      p.setPen(QPen(shadowColor, lineW));
      p.translate(1, 0);
      p.drawLine(QPointF(x, sysTop + headH), QPointF(x, sysBottom));
      p.translate(-1, 0);
      p.setRenderHint(QPainter::Antialiasing, false);
    }
  }
  p.restore();
}

void ScoreView::resizeEvent(QResizeEvent* event) {
  QWidget::resizeEvent(event);
  update();
}

void ScoreView::mousePressEvent(QMouseEvent* event) {
  if (!score_) return;
  setFocus(Qt::MouseFocusReason);
  if (event->button() != Qt::LeftButton) return;
  draggingNote_ = false;
  dragStartDocPos_ = widgetToDoc(event->position());
  QPointF docPos = dragStartDocPos_;
  HitResult hit = renderer_.hitTest(docPos);
  if (hit.type == HitResult::Type::Note) {
    selection_.staffIdx = hit.staffIdx;
    selection_.measureIdx = hit.measureIdx;
    selection_.noteIdx = hit.noteIdx;
    selection_.restIdx = -1;
    renderer_.setSelection(selection_);
    update();
  } else if (hit.type == HitResult::Type::Rest) {
    selection_.staffIdx = hit.staffIdx;
    selection_.measureIdx = hit.measureIdx;
    selection_.noteIdx = -1;
    selection_.restIdx = hit.restIdx;
    renderer_.setSelection(selection_);
    update();
  } else if (hit.type == HitResult::Type::Insert) {
    insertNoteAt(hit.staffIdx, hit.measureIdx, hit.insertOffset, hit.insertMidi);
  } else {
    selection_ = Selection();
    renderer_.setSelection(selection_);
    update();
  }
}

void ScoreView::mouseMoveEvent(QMouseEvent* event) {
  if (!score_ || selection_.noteIdx < 0) {
    QWidget::mouseMoveEvent(event);
    return;
  }
  QPointF docPos = widgetToDoc(event->position());
  if (!draggingNote_) {
    if ((docPos - dragStartDocPos_).manhattanLength() < 6)
      return;
    draggingNote_ = true;
    Staff* s = score_->staffAt(selection_.staffIdx);
    Measure* m = s ? s->measureAt(selection_.measureIdx) : nullptr;
    if (m && selection_.noteIdx >= 0 && selection_.noteIdx < static_cast<int>(m->notes.size())) {
      dragStartOffset_ = m->notes[static_cast<size_t>(selection_.noteIdx)].offset;
      dragStartMidi_ = m->notes[static_cast<size_t>(selection_.noteIdx)].pitch.midi;
    }
  }
  double newOffset = 0;
  int newMidi = 60;
  if (!docPosToNotePosition(selection_.staffIdx, selection_.measureIdx, docPos, newOffset, newMidi))
    return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  Measure* meas = staff ? staff->measureAt(selection_.measureIdx) : nullptr;
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  DurationType savedDur = meas->notes[static_cast<size_t>(selection_.noteIdx)].duration.type;
  int newMidiClamped = std::clamp(newMidi, 0, 127);
  Note& n = meas->notes[static_cast<size_t>(selection_.noteIdx)];
  n.offset = newOffset;
  n.pitch.midi = static_cast<std::int8_t>(newMidiClamped);
  meas->sortElements();
  for (size_t i = 0; i < meas->notes.size(); ++i)
    if (std::abs(meas->notes[i].offset - newOffset) < 1e-6 && meas->notes[i].pitch.midi == newMidiClamped && meas->notes[i].duration.type == savedDur) {
      selection_.noteIdx = static_cast<int>(i);
      break;
    }
  renderer_.setSelection(selection_);
  update();
}

void ScoreView::mouseReleaseEvent(QMouseEvent* event) {
  if (event->button() == Qt::LeftButton && draggingNote_ && score_ && selection_.noteIdx >= 0 && undoStack_) {
    Staff* staff = score_->staffAt(selection_.staffIdx);
    Measure* meas = staff ? staff->measureAt(selection_.measureIdx) : nullptr;
    if (meas && selection_.noteIdx < static_cast<int>(meas->notes.size())) {
      const Note& n = meas->notes[static_cast<size_t>(selection_.noteIdx)];
      double no = n.offset;
      int nm = n.pitch.midi;
      if (std::abs(no - dragStartOffset_) > 1e-6 || nm != dragStartMidi_)
        undoStack_->push(new DragNoteCommand(score_, selection_.staffIdx, selection_.measureIdx, dragStartOffset_, dragStartMidi_, no, nm, n.duration.type));
    }
    draggingNote_ = false;
  } else if (event->button() == Qt::LeftButton) {
    draggingNote_ = false;
  }
  QWidget::mouseReleaseEvent(event);
}

void ScoreView::mouseDoubleClickEvent(QMouseEvent* event) {
  if (!score_) return;
  QPointF docPos = widgetToDoc(event->position());
  HitResult hit = renderer_.hitTest(docPos);
  if (hit.type == HitResult::Type::Insert) {
    insertNoteAt(hit.staffIdx, hit.measureIdx, hit.insertOffset, hit.insertMidi);
  }
}

void ScoreView::keyPressEvent(QKeyEvent* event) {
  if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
    deleteSelected();
    event->accept();
    return;
  }
  if (event->modifiers() & Qt::ControlModifier) {
    if (event->key() == Qt::Key_C) {
      if (copySelection()) { event->accept(); return; }
    } else if (event->key() == Qt::Key_V) {
      if (pasteFromClipboard()) { event->accept(); return; }
    }
  }
  if (selection_.noteIdx >= 0) {
    if (matchesShortcut(event, ShortcutId::DurationWhole)) { setSelectedNoteDuration(DurationType::Whole); event->accept(); return; }
    if (matchesShortcut(event, ShortcutId::DurationHalf)) { setSelectedNoteDuration(DurationType::Half); event->accept(); return; }
    if (matchesShortcut(event, ShortcutId::DurationQuarter)) { setSelectedNoteDuration(DurationType::Quarter); event->accept(); return; }
    if (matchesShortcut(event, ShortcutId::DurationEighth)) { setSelectedNoteDuration(DurationType::Eighth); event->accept(); return; }
    if (matchesShortcut(event, ShortcutId::DurationSixteenth)) { setSelectedNoteDuration(DurationType::Sixteenth); event->accept(); return; }
    if (matchesShortcut(event, ShortcutId::DurationThirtySecond)) { setSelectedNoteDuration(DurationType::ThirtySecond); event->accept(); return; }
  }
  QWidget::keyPressEvent(event);
}

void ScoreView::wheelEvent(QWheelEvent* event) {
  if (event->modifiers() & Qt::ControlModifier) {
    double delta = event->angleDelta().y() > 0 ? 0.1 : -0.1;
    setZoom(zoom_ + delta);
    event->accept();
  } else {
    QWidget::wheelEvent(event);
  }
}

void ScoreView::deleteSelected() {
  if (!score_ || !selection_.hasSelection()) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas) return;
  if (selection_.noteIdx >= 0 && selection_.noteIdx < static_cast<int>(meas->notes.size())) {
    if (undoStack_)
      undoStack_->push(new DeleteNoteCommand(score_, selection_.staffIdx, selection_.measureIdx, selection_.noteIdx));
    else
      meas->notes.erase(meas->notes.begin() + selection_.noteIdx);
    selection_.noteIdx = -1;
  } else if (selection_.restIdx >= 0 && selection_.restIdx < static_cast<int>(meas->rests.size())) {
    if (undoStack_)
      undoStack_->push(new DeleteRestCommand(score_, selection_.staffIdx, selection_.measureIdx, selection_.restIdx));
    else
      meas->rests.erase(meas->rests.begin() + selection_.restIdx);
    selection_.restIdx = -1;
  }
  selection_.staffIdx = selection_.measureIdx = -1;
  renderer_.setSelection(selection_);
  update();
}

void ScoreView::insertNoteAt(int staffIdx, int measureIdx, double offset, int midi) {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx);
  if (!meas) return;
  Note n;
  n.pitch.midi = static_cast<std::int8_t>(std::clamp(midi, 0, 127));
  n.duration = Duration{DurationType::Quarter, 0};
  n.offset = offset;
  n.voice = 0;
  if (undoStack_) {
    undoStack_->push(new AddNoteCommand(score_, staffIdx, measureIdx, n));
    selection_.staffIdx = staffIdx;
    selection_.measureIdx = measureIdx;
    selection_.noteIdx = static_cast<int>(meas->notes.size()) - 1;
  } else {
    meas->addNote(n);
    selection_.staffIdx = staffIdx;
    selection_.measureIdx = measureIdx;
    selection_.noteIdx = static_cast<int>(meas->notes.size()) - 1;
  }
  selection_.restIdx = -1;
  renderer_.setSelection(selection_);
  update();
}

void ScoreView::insertRestAt(int staffIdx, int measureIdx, double offset, DurationType dur) {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx);
  if (!meas) return;
  Rest r;
  r.duration = Duration{ dur, 0 };
  r.offset = offset;
  r.voice = 0;
  if (undoStack_)
    undoStack_->push(new AddRestCommand(score_, staffIdx, measureIdx, r));
  else
    meas->addRest(r);
  selection_.staffIdx = staffIdx;
  selection_.measureIdx = measureIdx;
  selection_.noteIdx = -1;
  selection_.restIdx = static_cast<int>(meas->rests.size()) - 1;
  renderer_.setSelection(selection_);
  update();
}

static char durationToChar(DurationType t) {
  switch (t) {
  case DurationType::Whole: return 'w';
  case DurationType::Half: return 'h';
  case DurationType::Quarter: return 'q';
  case DurationType::Eighth: return 'e';
  case DurationType::Sixteenth: return 'x';
  case DurationType::ThirtySecond: return 't';
  }
  return 'q';
}
static DurationType charToDuration(char c) {
  switch (c) {
  case 'w': return DurationType::Whole;
  case 'h': return DurationType::Half;
  case 'q': return DurationType::Quarter;
  case 'e': return DurationType::Eighth;
  case 'x': return DurationType::Sixteenth;
  case 't': return DurationType::ThirtySecond;
  }
  return DurationType::Quarter;
}

bool ScoreView::copySelection() {
  if (!score_ || !selection_.hasSelection()) return false;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return false;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas) return false;
  QString text;
  if (selection_.noteIdx >= 0 && selection_.noteIdx < static_cast<int>(meas->notes.size())) {
    const Note& n = meas->notes[static_cast<size_t>(selection_.noteIdx)];
    text = QString("score/note\t%1\t%2\t%3\t%4\t%5\t%6\t%7\t%8\t%9")
      .arg(n.pitch.midi).arg(durationToChar(n.duration.type))
      .arg(static_cast<int>(n.articulation)).arg(static_cast<int>(n.ornament))
      .arg(static_cast<int>(n.graceType)).arg(static_cast<int>(n.tremolo))
      .arg(n.fermata ? 1 : 0).arg(n.arpeggio ? 1 : 0).arg(n.glissando ? 1 : 0);
  } else if (selection_.restIdx >= 0 && selection_.restIdx < static_cast<int>(meas->rests.size())) {
    const Rest& r = meas->rests[static_cast<size_t>(selection_.restIdx)];
    text = QString("score/rest\t%1\t%2").arg(durationToChar(r.duration.type)).arg(r.fermata ? 1 : 0);
  } else return false;
  QApplication::clipboard()->setText(text);
  return true;
}

bool ScoreView::pasteFromClipboard() {
  if (!score_) return false;
  QString text = QApplication::clipboard()->text();
  if (text.isEmpty()) return false;
  QStringList parts = text.split('\t');
  int staffIdx = selection_.staffIdx >= 0 ? selection_.staffIdx : 0;
  int measureIdx = selection_.measureIdx >= 0 ? selection_.measureIdx : 0;
  double offset = 0.0;
  if (parts.size() >= 1 && parts[0] == "score/note" && parts.size() >= 4) {
    int midi = parts[1].toInt();
    DurationType dur = charToDuration(parts[2].isEmpty() ? 'q' : parts[2][0].toLatin1());
    int artic = parts[3].toInt();
    Note n;
    n.pitch.midi = static_cast<std::int8_t>(std::clamp(midi, 0, 127));
    n.duration = Duration{ dur, 0 };
    n.offset = offset;
    n.voice = 0;
    n.articulation = (artic >= 0 && artic <= 6) ? static_cast<Articulation>(artic) : Articulation::None;
    if (parts.size() >= 5) n.ornament = static_cast<Ornament>(std::clamp(parts[4].toInt(), 0, 5));
    if (parts.size() >= 6) n.graceType = static_cast<GraceType>(std::clamp(parts[5].toInt(), 0, 2));
    if (parts.size() >= 7) n.tremolo = static_cast<TremoloType>(std::clamp(parts[6].toInt(), 0, 3));
    if (parts.size() >= 8) n.fermata = (parts[7].toInt() != 0);
    if (parts.size() >= 9) n.arpeggio = (parts[8].toInt() != 0);
    if (parts.size() >= 10) n.glissando = (parts[9].toInt() != 0);
    Staff* staff = score_->staffAt(staffIdx);
    if (!staff) return false;
    Measure* meas = staff->measureAt(measureIdx);
    if (!meas) return false;
    if (undoStack_)
      undoStack_->push(new AddNoteCommand(score_, staffIdx, measureIdx, n));
    else
      meas->addNote(n);
    selection_.staffIdx = staffIdx;
    selection_.measureIdx = measureIdx;
    selection_.noteIdx = static_cast<int>(meas->notes.size()) - 1;
    selection_.restIdx = -1;
    renderer_.setSelection(selection_);
    update();
    return true;
  }
  if (parts.size() >= 1 && parts[0] == "score/rest" && parts.size() >= 2) {
    DurationType dur = charToDuration(parts[1].isEmpty() ? 'q' : parts[1][0].toLatin1());
    Rest r;
    r.duration = Duration{ dur, 0 };
    r.offset = offset;
    r.voice = 0;
    r.fermata = (parts.size() >= 3 && parts[2].toInt() != 0);
    Staff* staff = score_->staffAt(staffIdx);
    if (!staff) return false;
    Measure* meas = staff->measureAt(measureIdx);
    if (!meas) return false;
    if (undoStack_)
      undoStack_->push(new AddRestCommand(score_, staffIdx, measureIdx, r));
    else
      meas->addRest(r);
    meas->sortElements();
    selection_.staffIdx = staffIdx;
    selection_.measureIdx = measureIdx;
    selection_.noteIdx = -1;
    selection_.restIdx = static_cast<int>(meas->rests.size()) - 1;
    renderer_.setSelection(selection_);
    update();
    return true;
  }
  return false;
}

void ScoreView::contextMenuEvent(QContextMenuEvent* event) {
  if (!score_) { QWidget::contextMenuEvent(event); return; }
  QPointF docPos = widgetToDoc(event->pos());
  HitResult hit = renderer_.hitTest(docPos);
  QMenu menu(this);
  if (hit.type == HitResult::Type::Note) {
    menu.addAction(tr("Supprimer"), this, [this]() { deleteSelected(); });
    QMenu* durMenu = menu.addMenu(tr("Durée"));
    durMenu->addAction(tr("Ronde (1)"), this, [this]() { setSelectedNoteDuration(DurationType::Whole); });
    durMenu->addAction(tr("Blanche (2)"), this, [this]() { setSelectedNoteDuration(DurationType::Half); });
    durMenu->addAction(tr("Noire (4)"), this, [this]() { setSelectedNoteDuration(DurationType::Quarter); });
    durMenu->addAction(tr("Croche (8)"), this, [this]() { setSelectedNoteDuration(DurationType::Eighth); });
    durMenu->addAction(tr("Double croche (16)"), this, [this]() { setSelectedNoteDuration(DurationType::Sixteenth); });
    durMenu->addAction(tr("Triple croche (32)"), this, [this]() { setSelectedNoteDuration(DurationType::ThirtySecond); });
    QMenu* articMenu = menu.addMenu(tr("Articulation"));
    articMenu->addAction(tr("Aucune"), this, [this]() { setSelectedNoteArticulation(Articulation::None); });
    articMenu->addAction(tr("Staccato"), this, [this]() { setSelectedNoteArticulation(Articulation::Staccato); });
    articMenu->addAction(tr("Staccatissimo"), this, [this]() { setSelectedNoteArticulation(Articulation::Staccatissimo); });
    articMenu->addAction(tr("Tenuto"), this, [this]() { setSelectedNoteArticulation(Articulation::Tenuto); });
    articMenu->addAction(tr("Accent"), this, [this]() { setSelectedNoteArticulation(Articulation::Accent); });
    articMenu->addAction(tr("Marcato"), this, [this]() { setSelectedNoteArticulation(Articulation::Marcato); });
    articMenu->addAction(tr("Portato"), this, [this]() { setSelectedNoteArticulation(Articulation::Portato); });
    QMenu* ornMenu = menu.addMenu(tr("Ornement"));
    ornMenu->addAction(tr("Aucun"), this, [this]() { setSelectedNoteOrnament(Ornament::None); });
    ornMenu->addAction(tr("Trille"), this, [this]() { setSelectedNoteOrnament(Ornament::Trill); });
    ornMenu->addAction(tr("Mordant"), this, [this]() { setSelectedNoteOrnament(Ornament::Mordent); });
    ornMenu->addAction(tr("Mordant renversé"), this, [this]() { setSelectedNoteOrnament(Ornament::InvertedMordent); });
    ornMenu->addAction(tr("Gruppetto (turn)"), this, [this]() { setSelectedNoteOrnament(Ornament::Turn); });
    ornMenu->addAction(tr("Gruppetto renversé"), this, [this]() { setSelectedNoteOrnament(Ornament::InvertedTurn); });
    QMenu* graceMenu = menu.addMenu(tr("Note de grâce"));
    graceMenu->addAction(tr("Aucune"), this, [this]() { setSelectedNoteGraceType(GraceType::None); });
    graceMenu->addAction(tr("Appoggiature"), this, [this]() { setSelectedNoteGraceType(GraceType::Appoggiatura); });
    graceMenu->addAction(tr("Acciaccature"), this, [this]() { setSelectedNoteGraceType(GraceType::Acciaccatura); });
    QMenu* tremoloMenu = menu.addMenu(tr("Trémolo"));
    tremoloMenu->addAction(tr("Aucun"), this, [this]() { setSelectedNoteTremolo(TremoloType::None); });
    tremoloMenu->addAction(tr("1 trait"), this, [this]() { setSelectedNoteTremolo(TremoloType::OneStroke); });
    tremoloMenu->addAction(tr("2 traits"), this, [this]() { setSelectedNoteTremolo(TremoloType::TwoStrokes); });
    tremoloMenu->addAction(tr("3 traits"), this, [this]() { setSelectedNoteTremolo(TremoloType::ThreeStrokes); });
    menu.addAction(tr("Fermata"), this, [this]() { setSelectedNoteFermata(true); });
    menu.addAction(tr("Pas de fermata"), this, [this]() { setSelectedNoteFermata(false); });
    menu.addAction(tr("Arpège"), this, [this]() { setSelectedNoteArpeggio(true); });
    menu.addAction(tr("Pas d'arpège"), this, [this]() { setSelectedNoteArpeggio(false); });
    menu.addAction(tr("Glissando"), this, [this]() { setSelectedNoteGlissando(true); });
    menu.addAction(tr("Pas de glissando"), this, [this]() { setSelectedNoteGlissando(false); });
    QMenu* tupletMenu = menu.addMenu(tr("Tuplet"));
    tupletMenu->addAction(tr("Aucun"), this, [this]() { setSelectedNoteTuplet(0, 0); });
    tupletMenu->addAction(tr("Triolet (3:2)"), this, [this]() { setSelectedNoteTuplet(3, 2); });
    tupletMenu->addAction(tr("Duolet (2:3)"), this, [this]() { setSelectedNoteTuplet(2, 3); });
    selection_.staffIdx = hit.staffIdx;
    selection_.measureIdx = hit.measureIdx;
    selection_.noteIdx = hit.noteIdx;
    selection_.restIdx = -1;
    renderer_.setSelection(selection_);
    update();
  } else if (hit.type == HitResult::Type::Rest) {
    menu.addAction(tr("Supprimer"), this, [this]() { deleteSelected(); });
    menu.addAction(tr("Fermata"), this, [this]() { setSelectedRestFermata(true); });
    menu.addAction(tr("Pas de fermata"), this, [this]() { setSelectedRestFermata(false); });
    selection_.staffIdx = hit.staffIdx;
    selection_.measureIdx = hit.measureIdx;
    selection_.noteIdx = -1;
    selection_.restIdx = hit.restIdx;
    renderer_.setSelection(selection_);
    update();
  } else if (hit.type == HitResult::Type::Insert) {
    menu.addAction(tr("Ajouter noire"), this, [this, hit]() {
      insertNoteAt(hit.staffIdx, hit.measureIdx, hit.insertOffset, hit.insertMidi);
    });
  }
  if (!menu.actions().isEmpty())
    menu.exec(event->globalPos());
  else
    QWidget::contextMenuEvent(event);
}

void ScoreView::setSelectedNoteArticulation(Articulation a) {
  if (!score_ || selection_.noteIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(selection_.noteIdx)].articulation = a;
  update();
}

void ScoreView::setSelectedNoteTuplet(int tupletNum, int tupletDen) {
  if (!score_ || selection_.noteIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(selection_.noteIdx)].tupletNum = tupletNum;
  meas->notes[static_cast<size_t>(selection_.noteIdx)].tupletDen = tupletDen;
  update();
}

void ScoreView::setStaffKeySignature(int staffIdx, KeySignature keySig) {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx);
  if (!staff) return;
  staff->keySig = keySig;
  update();
}

void ScoreView::setStaffKeyMode(int staffIdx, KeyMode mode) {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx);
  if (!staff) return;
  staff->keyMode = mode;
  update();
}

void ScoreView::setSelectedNoteOrnament(Ornament o) {
  if (!score_ || selection_.noteIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(selection_.noteIdx)].ornament = o;
  update();
}

void ScoreView::setSelectedNoteGraceType(GraceType g) {
  if (!score_ || selection_.noteIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(selection_.noteIdx)].graceType = g;
  update();
}

void ScoreView::setSelectedNoteTremolo(TremoloType t) {
  if (!score_ || selection_.noteIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(selection_.noteIdx)].tremolo = t;
  update();
}

void ScoreView::setSelectedNoteFermata(bool on) {
  if (!score_ || selection_.noteIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(selection_.noteIdx)].fermata = on;
  update();
}

void ScoreView::setSelectedNoteArpeggio(bool on) {
  if (!score_ || selection_.noteIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(selection_.noteIdx)].arpeggio = on;
  update();
}

void ScoreView::setSelectedNoteGlissando(bool on) {
  if (!score_ || selection_.noteIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(selection_.noteIdx)].glissando = on;
  update();
}

void ScoreView::addHairpin(int staffIdx, int measureIdx, double startOffset, double endOffset, bool crescendo) {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx);
  if (!meas) return;
  Hairpin hp;
  hp.startOffset = startOffset;
  hp.endOffset = endOffset;
  hp.type = crescendo ? HairpinType::Crescendo : HairpinType::Decrescendo;
  meas->hairpins.push_back(hp);
  update();
}

void ScoreView::addOttava(int staffIdx, int measureIdx, double startOffset, double endOffset, int semitones) {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx);
  if (!meas) return;
  Ottava ot;
  ot.startOffset = startOffset;
  ot.endOffset = endOffset;
  ot.semitones = semitones;
  meas->ottavas.push_back(ot);
  update();
}

void ScoreView::addBreathMark(int staffIdx, int measureIdx, double offset) {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx);
  if (!meas) return;
  BreathMark bm;
  bm.offset = offset;
  meas->breathMarks.push_back(bm);
  update();
}

void ScoreView::setSelectedRestFermata(bool on) {
  if (!score_ || selection_.restIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.restIdx >= static_cast<int>(meas->rests.size())) return;
  meas->rests[static_cast<size_t>(selection_.restIdx)].fermata = on;
  update();
}

void ScoreView::addDynamic(int staffIdx, int measureIdx, double offset, const std::string& text) {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx);
  if (!meas) return;
  meas->dynamics.push_back(Dynamic{ offset, text });
  update();
}

bool ScoreView::docPosToNotePosition(int staffIdx, int measureIdx, QPointF docPos, double& outOffset, int& outMidi) const {
  if (!score_) return false;
  Staff* staff = score_->staffAt(staffIdx);
  Measure* meas = staff ? staff->measureAt(measureIdx) : nullptr;
  if (!staff || !meas) return false;
  const LayoutConstants& layout = renderer_.layout();
  double braceW = (score_->staffCount() >= 2) ? layout.systemBraceWidth : 0;
  double firstMeasureStart = braceW + layout.clefWidth + std::abs(staff->keySig) * layout.keySigWidth + layout.timeSigWidth;
  double measureStart = firstMeasureStart + measureIdx * layout.measureWidth;
  double measureEnd = measureStart + layout.measureWidth;
  double staffTop = layout.scoreHeaderHeight + layout.staffPaddingTop + staffIdx * (layout.staffSpacing + 4 * layout.staffLineSpacing);
  double staffBottom = staffTop + 4 * layout.staffLineSpacing;
  if (docPos.x() < measureStart || docPos.x() > measureEnd || docPos.y() < staffTop || docPos.y() > staffBottom)
    return false;
  double qLen = meas->quarterLength();
  outOffset = (docPos.x() - measureStart) / layout.measureWidth * qLen;
  if (outOffset < 0) outOffset = 0;
  if (outOffset > qLen) outOffset = qLen;
  double linePos = ((docPos.y() - staffTop) / layout.staffLineSpacing - 4.0) * 1.5;
  outMidi = (staff->clef == ClefType::Bass) ? (43 - static_cast<int>(linePos * 2)) : (64 - static_cast<int>(linePos * 2));
  if (outMidi < 0) outMidi = 0;
  if (outMidi > 127) outMidi = 127;
  return true;
}

void ScoreView::setSelectedNoteDuration(DurationType type) {
  if (!score_ || selection_.noteIdx < 0) return;
  Staff* staff = score_->staffAt(selection_.staffIdx);
  if (!staff) return;
  Measure* meas = staff->measureAt(selection_.measureIdx);
  if (!meas || selection_.noteIdx >= static_cast<int>(meas->notes.size())) return;
  if (undoStack_)
    undoStack_->push(new SetNoteDurationCommand(score_, selection_.staffIdx, selection_.measureIdx, selection_.noteIdx, type));
  else {
    meas->notes[static_cast<size_t>(selection_.noteIdx)].duration.type = type;
    meas->notes[static_cast<size_t>(selection_.noteIdx)].duration.dots = 0;
  }
  update();
}

} // namespace score
