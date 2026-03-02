#pragma once

#include "score/core/score.hpp"
#include "score/audio/playback_clock.hpp"
#include "score/audio/synth_engine.hpp"
#include <QObject>
#include <QTimer>
#include <QElapsedTimer>
#include <vector>

namespace score {

class PlaybackEngine : public QObject {
  Q_OBJECT
public:
  explicit PlaybackEngine(SynthEngine* synth, QObject* parent = nullptr);
  ~PlaybackEngine() override;

  void setScore(const Score* score);
  const Score* score() const { return score_; }

  bool isPlaying() const { return playing_; }
  double positionMs() const { return positionMs_; }

  void start();
  void stop();

signals:
  void positionChanged(double positionMs);
  void playbackStopped();

private:
  void onTimer();

  SynthEngine* synth_ = nullptr;
  const Score* score_ = nullptr;
  std::vector<PlaybackEvent> events_;
  size_t nextEventIndex_ = 0;
  QTimer timer_;
  QElapsedTimer elapsedTimer_;
  double positionMs_ = 0;
  double totalDurationMs_ = 0;
  bool playing_ = false;
  static const int kTimerIntervalMs = 2;  // 2 ms pour synchronisation précise des signes (dynamiques, articulations, etc.)
};

} // namespace score
