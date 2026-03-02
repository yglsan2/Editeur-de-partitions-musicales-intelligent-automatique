#pragma once

#include "score/renderer/notationrenderer.hpp"
#include <QWidget>
#include <QElapsedTimer>
#include <QTimer>

class QUndoStack;
class QContextMenuEvent;
class QPaintEvent;
class QResizeEvent;
class QMouseEvent;
class QKeyEvent;
class QWheelEvent;

namespace score {

class ScoreView : public QWidget {
  Q_OBJECT
public:
  explicit ScoreView(QWidget* parent = nullptr);

  void setScore(Score* s);
  Score* score() { return score_; }
  const Score* score() const { return score_; }

  NotationRenderer& renderer() { return renderer_; }
  const NotationRenderer& renderer() const { return renderer_; }

  const Selection& selection() const { return selection_; }
  bool hasSelection() const { return selection_.hasSelection(); }

  void deleteSelected();
  void insertNoteAt(int staffIdx, int measureIdx, double offset, int midi);
  void insertRestAt(int staffIdx, int measureIdx, double offset, DurationType dur);
  void setSelectedNoteArticulation(Articulation a);
  void setSelectedNoteTuplet(int tupletNum, int tupletDen);
  bool copySelection();
  bool pasteFromClipboard();
  void setStaffKeySignature(int staffIdx, KeySignature keySig);
  void setStaffKeyMode(int staffIdx, KeyMode mode);
  void addDynamic(int staffIdx, int measureIdx, double offset, const std::string& text);
  void setSelectedNoteOrnament(Ornament o);
  void setSelectedNoteGraceType(GraceType g);
  void setSelectedNoteTremolo(TremoloType t);
  void setSelectedNoteFermata(bool on);
  void setSelectedNoteArpeggio(bool on);
  void setSelectedNoteGlissando(bool on);
  void setSelectedRestFermata(bool on);
  void addHairpin(int staffIdx, int measureIdx, double startOffset, double endOffset, bool crescendo);
  void addOttava(int staffIdx, int measureIdx, double startOffset, double endOffset, int semitones);
  void addBreathMark(int staffIdx, int measureIdx, double offset);

  void setZoom(double z);
  double zoom() const { return zoom_; }
  void zoomIn() { setZoom(zoom_ + 0.25); }
  void zoomOut() { setZoom(zoom_ - 0.25); }
  void zoomReset() { setZoom(1.0); }

  void setPlaybackPositionMs(double positionMs);
  void clearPlaybackPosition();
  double currentPlaybackPositionMs() const { return playbackPositionMs_; }
  bool isPlaybackCursorVisible() const { return playbackPositionMs_ >= 0; }

  void setUndoStack(QUndoStack* stack) { undoStack_ = stack; }
  QSize sizeHint() const override;

protected:
  void paintEvent(QPaintEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;
  void mouseDoubleClickEvent(QMouseEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;
  void wheelEvent(QWheelEvent* event) override;
  void contextMenuEvent(QContextMenuEvent* event) override;

private slots:
  void onPlaybackPaintTimeout();

private:
  QPointF widgetToDoc(QPointF wp) const;
  void updateSizeFromScore();
  bool docPosToNotePosition(int staffIdx, int measureIdx, QPointF docPos, double& outOffset, int& outMidi) const;
  void setSelectedNoteDuration(DurationType type);

  Score* score_ = nullptr;
  NotationRenderer renderer_;
  QPointF scrollOffset_;
  Selection selection_;
  double zoom_ = 1.0;
  double playbackPositionMs_ = -1;
  QElapsedTimer playbackInterpolateTimer_;
  QTimer playbackPaintTimer_;
  bool draggingNote_ = false;
  QPointF dragStartDocPos_;
  double dragStartOffset_ = 0;
  int dragStartMidi_ = 60;
  QUndoStack* undoStack_ = nullptr;
};

} // namespace score
