#pragma once

#include "score/core/score.hpp"
#include <QMainWindow>

class QUndoStack;
class QScrollArea;

namespace score {

class ScoreView;
class SynthEngine;
class PlaybackEngine;

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;

private:
  void setupMenu();
  void setupToolbar();
  void buildSampleScore();
  void onNewScore();
  void onLoadSampleScore();
  void onOpen();
  void onSave();
  void onExportPdf();
  void onExportSvg();
  void onExportPng();
  void onTempoDialog();
  void onOptions();
  void setKeyAllStaves(int keySig);
  void setKeyModeAllStaves(KeyMode mode);
  void onTransposeDialog();
  void onPlay();
  void onStop();
  void syncPlaybackScore();

  Score score_;
  QScrollArea* scrollArea_ = nullptr;
  ScoreView* scoreView_ = nullptr;
  QUndoStack* undoStack_ = nullptr;
  SynthEngine* synth_ = nullptr;
  PlaybackEngine* playback_ = nullptr;
};

} // namespace score
