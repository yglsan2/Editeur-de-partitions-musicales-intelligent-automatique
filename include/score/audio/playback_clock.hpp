#pragma once

#include "score/core/score.hpp"
#include "score/core/measure.hpp"
#include "score/core/note.hpp"
#include "score/core/duration.hpp"
#include "score/core/types.hpp"
#include <vector>
#include <cstdint>

namespace score {

// Événement MIDI pour la lecture (temps en millisecondes depuis le début).
struct PlaybackEvent {
  double timeMs = 0;
  enum class Type { NoteOn, NoteOff, PitchBend };
  Type type = Type::NoteOn;
  int channel = 0;   // portée = canal (0-based)
  int midiKey = 60;
  int velocity = 80;  // pour NoteOn
  int pitchBendValue = 8192;  // pour PitchBend : 0-16383, 8192 = pas de bend (centre)
};

// Calcule la durée effective d'une note en "quarters" (prise en compte des tuplets).
// Référence MuseScore : tempo en BPM (noire = tempoBpm), temps = quarters * 60/BPM.
// Cadence : chaque mesure a timeSig ; longueur = 4*num/den quarters (ex. 4/4 → 4, 6/8 → 3).
inline double noteQuarterLength(const Note& n) {
  double q = n.duration.quarterLength();
  if (n.tupletNum > 0 && n.tupletDen > 0)
    q *= static_cast<double>(n.tupletDen) / static_cast<double>(n.tupletNum);
  return q;
}

// Construit la liste d'événements de lecture pour la partition, avec le bon rythme,
// la bonne vitesse (tempo) et la bonne cadence (time signature par mesure).
// - timeMs = position en secondes * 1000 (quarters * 60/tempoBpm * 1000).
// - Gère les liaisons (ties) : une seule note tenue du début à la fin du groupe.
std::vector<PlaybackEvent> buildPlaybackEvents(const Score& score);

// Durée totale de la partition en millisecondes (pour arrêt propre du playback).
double totalPlaybackDurationMs(const Score& score);

} // namespace score
