#include "score/audio/synth_engine.hpp"
#if defined(HAVE_FLUIDSYNTH)
#include <fluidsynth.h>
#endif
#include <QFileInfo>

namespace score {

SynthEngine::SynthEngine() {
#if defined(HAVE_FLUIDSYNTH)
  settings_ = new_fluid_settings();
  if (settings_) {
    fluid_settings_setint(settings_, "synth.audio-channels", 1);
    synth_ = new_fluid_synth(settings_);
  }
#endif
}

SynthEngine::~SynthEngine() {
  stopAudioDriver();
  unloadSoundFont();
#if defined(HAVE_FLUIDSYNTH)
  if (synth_) {
    delete_fluid_synth(synth_);
    synth_ = nullptr;
  }
  if (settings_) {
    delete_fluid_settings(settings_);
    settings_ = nullptr;
  }
#endif
}

#if defined(HAVE_FLUIDSYNTH)
fluid_synth_t* SynthEngine::synth() const {
  return synth_;
}
#endif

bool SynthEngine::loadSoundFont(const QString& path) {
#if defined(HAVE_FLUIDSYNTH)
  if (!synth_ || path.isEmpty()) return false;
  unloadSoundFont();
  const QByteArray pathUtf8 = path.toUtf8();
  loadedId_ = fluid_synth_sfload(synth_, pathUtf8.constData(), 1);
  if (loadedId_ >= 0) {
    loadedPath_ = path;
    return true;
  }
#endif
  return false;
}

bool SynthEngine::startAudioDriver() {
#if defined(HAVE_FLUIDSYNTH)
  if (!synth_ || audioDriverActive_) return true;
  if (!settings_) return false;
  fluid_settings_setstr(settings_, "audio.driver", "pulseaudio");
  fluid_settings_setint(settings_, "audio.period-size", 256);
  fluid_settings_setint(settings_, "audio.periods", 2);
  audioDriver_ = new_fluid_audio_driver(settings_, synth_);
  audioDriverActive_ = (audioDriver_ != nullptr);
  if (!audioDriverActive_ && settings_) {
    fluid_settings_setstr(settings_, "audio.driver", "alsa");
    audioDriver_ = new_fluid_audio_driver(settings_, synth_);
    audioDriverActive_ = (audioDriver_ != nullptr);
  }
  return audioDriverActive_;
#else
  return false;
#endif
}

void SynthEngine::stopAudioDriver() {
#if defined(HAVE_FLUIDSYNTH)
  if (audioDriver_) {
    delete_fluid_audio_driver(audioDriver_);
    audioDriver_ = nullptr;
    audioDriverActive_ = false;
  }
#endif
}

void SynthEngine::unloadSoundFont() {
#if defined(HAVE_FLUIDSYNTH)
  if (synth_ && loadedId_ >= 0) {
    fluid_synth_sfunload(synth_, loadedId_, 1);
    loadedId_ = -1;
    loadedPath_.clear();
  }
#endif
}

} // namespace score
