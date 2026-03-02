#pragma once

#include "note.hpp"
#include "types.hpp"
#include <vector>

namespace score {

struct TimeSignature {
  int numerator = 4;   // numérateur (4 dans 4/4)
  int denominator = 4; // dénominateur (4 dans 4/4)

  double measureQuarterLength() const {
    return 4.0 * numerator / denominator;
  }
};

struct Tie {
  size_t startNoteIdx = 0;  // index dans notes (liaison de tenue : même hauteur)
  size_t endNoteIdx = 0;
  int voice = 0;
};

// Liaison de phrasé (courbe au-dessus/sous plusieurs notes, legato)
struct Slur {
  size_t startNoteIdx = 0;
  size_t endNoteIdx = 0;
  int voice = 0;
  bool above = true;  // true = au-dessus des notes
};

// Nuance en ligne (crescendo / decrescendo)
enum class HairpinType : std::uint8_t { Crescendo, Decrescendo };
struct Hairpin {
  double startOffset = 0.0;
  double endOffset = 0.0;
  HairpinType type = HairpinType::Crescendo;
};

// Ottava (8va = jouer une octave au-dessus, 8vb = en dessous) sur une plage de la mesure
struct Ottava {
  double startOffset = 0.0;
  double endOffset = 0.0;
  int semitones = 0;  // 12 = 8va, -12 = 8vb, 24 = 15ma, -24 = 15mb
};

// Reprise de souffle (césure courte avant la note à cet offset)
struct BreathMark {
  double offset = 0.0;
};

struct Measure {
  TimeSignature timeSig;
  std::vector<Note> notes;
  std::vector<Rest> rests;
  std::vector<Dynamic> dynamics;
  std::vector<Tie> ties;
  std::vector<Slur> slurs;
  std::vector<Hairpin> hairpins;
  std::vector<Ottava> ottavas;
  std::vector<BreathMark> breathMarks;

  void addNote(Note n);
  void addRest(Rest r);
  void sortElements();
  double quarterLength() const { return timeSig.measureQuarterLength(); }
};

} // namespace score
