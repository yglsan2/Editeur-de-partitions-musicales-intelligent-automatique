#pragma once

#include <cstdint>

namespace score {

// Types de durée (dénominateur de la figure de note)
enum class DurationType : std::uint8_t {
  Whole = 1,   // ronde
  Half = 2,    // blanche
  Quarter = 4, // noire
  Eighth = 8,  // croche
  Sixteenth = 16,
  ThirtySecond = 32
};

// Clés
enum class ClefType : std::uint8_t {
  Treble,   // sol
  Bass,     // fa
  Alto,     // ut 3
  Tenor     // ut 4
};

// Armure : nombre de dièses (>0) ou bémols (<0), 0 = do
using KeySignature = int;

// Mode de la tonalité (comme MuseScore)
enum class KeyMode : std::uint8_t {
  Major = 0,
  Minor = 1
};

// Articulations sur une note (MuseScore / Gould)
enum class Articulation : std::uint8_t {
  None = 0,
  Staccato,
  Staccatissimo,
  Tenuto,
  Accent,
  Marcato,
  Portato  // tenuto + staccato
};

// Ornements (trille, mordant, etc.)
enum class Ornament : std::uint8_t {
  None = 0,
  Trill,
  Mordent,       // mordant inférieur
  InvertedMordent,
  Turn,          // gruppetto
  InvertedTurn
};

// Note de grâce (appoggiature, etc.)
enum class GraceType : std::uint8_t {
  None = 0,
  Appoggiatura,  // prend une partie du temps de la note principale
  Acciaccatura   // très courte, barrée
};

// Trémolo : nombre de barres (0 = aucun, 1–3 = un-note tremolo)
enum class TremoloType : std::uint8_t {
  None = 0,
  OneStroke = 1,
  TwoStrokes = 2,
  ThreeStrokes = 3
};

} // namespace score
