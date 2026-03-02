#pragma once

#include "pitch.hpp"
#include "duration.hpp"
#include "types.hpp"
#include <string>

namespace score {

// Élément de partition : note ou silence
struct Note {
  Pitch pitch;
  Duration duration;
  double offset = 0.0; // position dans la mesure, en quarter length (0 = début de mesure)
  int voice = 0;       // pour plusieurs voix sur une portée
  Articulation articulation = Articulation::None;
  Ornament ornament = Ornament::None;
  GraceType graceType = GraceType::None;
  TremoloType tremolo = TremoloType::None;
  bool fermata = false;
  bool arpeggio = false;
  bool glissando = false;  // arpège sur l’accord (dessiné à partir de la première note)
  // Tuplet (triplet, duolet, etc.) : ratioNum:ratioDen = nombre de notes dans l'espace de ratioDen unités
  int tupletNum = 0;   // 0 = pas de tuplet ; 3 = triolet (3:2), 2 = duolet (2:3)
  int tupletDen = 0;   // 2 pour 3:2, 3 pour 2:3

  bool operator==(const Note& other) const = default;
};

struct Dynamic {
  double offset = 0.0;
  std::string text;  // "p", "f", "mf", "mp", "ff", "pp", etc.
};

struct Rest {
  Duration duration;
  double offset = 0.0;
  int voice = 0;
  bool fermata = false;

  bool operator==(const Rest& other) const = default;
};

} // namespace score
