#include "score/audio/playback_engine.hpp"
#if defined(HAVE_FLUIDSYNTH)
#include <fluidsynth.h>
#endif

namespace score {

PlaybackEngine::PlaybackEngine(SynthEngine* synth, QObject* parent)
  : QObject(parent), synth_(synth) {
  timer_.setInterval(kTimerIntervalMs);
  timer_.setSingleShot(false);
  connect(&timer_, &QTimer::timeout, this, &PlaybackEngine::onTimer);
}

PlaybackEngine::~PlaybackEngine() {
  stop();
}

void PlaybackEngine::setScore(const Score* score) {
  stop();
  score_ = score;
  events_.clear();
  totalDurationMs_ = 0;
  if (score_) {
    events_ = buildPlaybackEvents(*score_);
    totalDurationMs_ = totalPlaybackDurationMs(*score_);
  }
  nextEventIndex_ = 0;
  positionMs_ = 0;
}

void PlaybackEngine::start() {
  if (!synth_ || !score_) {
    emit playbackStopped();
    return;
  }
#if defined(HAVE_FLUIDSYNTH)
  fluid_synth_t* fs = synth_->synth();
  if (!fs) {
    emit playbackStopped();
    return;
  }
  if (!synth_->isAudioDriverActive() && !synth_->startAudioDriver()) {
    emit playbackStopped();
    return;
  }
  fluid_synth_all_sounds_off(fs, -1);
  for (int ch = 0; ch < score_->staffCount() && ch < 16; ++ch) {
    fluid_synth_program_change(fs, ch, 0);
    fluid_synth_pitch_bend(fs, ch, 8192);
  }
#endif
  nextEventIndex_ = 0;
  positionMs_ = 0;
  elapsedTimer_.start();
  playing_ = true;
  emit positionChanged(0);
  while (nextEventIndex_ < events_.size() && events_[nextEventIndex_].timeMs <= 0) {
#if defined(HAVE_FLUIDSYNTH)
    fluid_synth_t* fs = synth_->synth();
    if (fs) {
      const PlaybackEvent& ev = events_[nextEventIndex_];
      int ch = ev.channel % 16;
      if (ev.type == PlaybackEvent::Type::NoteOn)
        fluid_synth_noteon(fs, ch, ev.midiKey, ev.velocity);
      else if (ev.type == PlaybackEvent::Type::NoteOff)
        fluid_synth_noteoff(fs, ch, ev.midiKey);
      else if (ev.type == PlaybackEvent::Type::PitchBend)
        fluid_synth_pitch_bend(fs, ch, ev.pitchBendValue);
    }
#endif
    ++nextEventIndex_;
  }
  timer_.start();
  if (nextEventIndex_ >= events_.size() || (totalDurationMs_ > 0 && 0 >= totalDurationMs_))
    stop();
}

void PlaybackEngine::stop() {
  if (!playing_) return;
  playing_ = false;
  timer_.stop();
#if defined(HAVE_FLUIDSYNTH)
  fluid_synth_t* fs = synth_->synth();
  if (fs)
    fluid_synth_all_sounds_off(fs, -1);
#endif
  emit playbackStopped();
}

void PlaybackEngine::onTimer() {
  if (!playing_ || !synth_) return;
  positionMs_ = static_cast<double>(elapsedTimer_.nsecsElapsed()) / 1e6;

#if defined(HAVE_FLUIDSYNTH)
  fluid_synth_t* fs = synth_->synth();
  if (fs) {
    // Déclencher tous les événements dont le moment est atteint (timeMs <= positionMs_), sans décalage intentionnel
    while (nextEventIndex_ < events_.size() && events_[nextEventIndex_].timeMs <= positionMs_) {
      const PlaybackEvent& ev = events_[nextEventIndex_];
      int ch = ev.channel % 16;
      if (ev.type == PlaybackEvent::Type::NoteOn)
        fluid_synth_noteon(fs, ch, ev.midiKey, ev.velocity);
      else if (ev.type == PlaybackEvent::Type::NoteOff)
        fluid_synth_noteoff(fs, ch, ev.midiKey);
      else if (ev.type == PlaybackEvent::Type::PitchBend)
        fluid_synth_pitch_bend(fs, ch, ev.pitchBendValue);
      ++nextEventIndex_;
    }
  }
#endif

  emit positionChanged(positionMs_);
  if (nextEventIndex_ >= events_.size() || (totalDurationMs_ > 0 && positionMs_ >= totalDurationMs_)) {
    if (totalDurationMs_ > 0)
      emit positionChanged(totalDurationMs_);
    stop();
  }
}

} // namespace score
