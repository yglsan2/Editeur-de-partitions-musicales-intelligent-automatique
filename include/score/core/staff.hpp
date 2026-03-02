#pragma once

#include "measure.hpp"
#include "types.hpp"
#include <vector>

namespace score {

// Une portée : clé + armure + mode (majeur/mineur) + liste de mesures
struct Staff {
  ClefType clef = ClefType::Treble;
  KeySignature keySig = 0;  // 0 = ut, 1 = sol (1#), -1 = fa (1b), etc.
  KeyMode keyMode = KeyMode::Major;
  std::vector<Measure> measures;

  Measure& addMeasure(const TimeSignature& ts = TimeSignature{});
  void removeMeasure(int index);
  Measure* measureAt(int index);
  const Measure* measureAt(int index) const;
  int measureCount() const { return static_cast<int>(measures.size()); }
};

} // namespace score
