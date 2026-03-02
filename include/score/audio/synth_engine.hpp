#pragma once

#include <QString>

#if defined(HAVE_FLUIDSYNTH)
#include <fluidsynth.h>
#endif

namespace score {

// Moteur de synthèse SF2 via FluidSynth (chargement de banques sonores).
// Permet de charger un fichier .sf2 ; la lecture (noteon/noteoff) sera
// branchée lors de l'ajout du playback.
class SynthEngine {
public:
  SynthEngine();
  ~SynthEngine();

  // Charge un SoundFont .sf2. Retourne true en cas de succès.
  bool loadSoundFont(const QString& path);

  // Décharge le SoundFont actuellement chargé.
  void unloadSoundFont();

  // Retourne true si un SoundFont est chargé.
  bool isLoaded() const { return loadedId_ >= 0; }

  // Chemin du SoundFont chargé (vide si aucun).
  QString loadedPath() const { return loadedPath_; }

  // Accès au synth FluidSynth (pour noteon/noteoff futurs). nullptr si non disponible.
#if defined(HAVE_FLUIDSYNTH)
  fluid_synth_t* synth() const;
#else
  void* synth() const { return nullptr; }
#endif

  // Pilote audio temps réel (pour la lecture). À appeler avant lecture.
  bool startAudioDriver();
  void stopAudioDriver();
  bool isAudioDriverActive() const { return audioDriverActive_; }

private:
#if defined(HAVE_FLUIDSYNTH)
  fluid_settings_t* settings_ = nullptr;
  fluid_synth_t* synth_ = nullptr;
#else
  void* settings_ = nullptr;
  void* synth_ = nullptr;
#endif
  int loadedId_ = -1;
  QString loadedPath_;
  bool audioDriverActive_ = false;
#if defined(HAVE_FLUIDSYNTH)
  fluid_audio_driver_t* audioDriver_ = nullptr;
#endif
};

} // namespace score
