#pragma once

#include "staff.hpp"
#include <string>
#include <vector>

namespace score {

// Partition : métadonnées + liste de portées (ex. 2 pour piano)
struct Score {
  std::string title;
  std::string composer;
  double tempoBpm = 120.0; // noire = 120
  std::vector<Staff> staves;

  Staff& addStaff(ClefType clef = ClefType::Treble);
  Staff* staffAt(int index);
  const Staff* staffAt(int index) const;
  int staffCount() const { return static_cast<int>(staves.size()); }
  int measureCount() const;
  void appendMeasure(const TimeSignature& ts = TimeSignature{});
  void removeMeasureAt(int index);
  /// Transpose toutes les notes de la partition de semitones demi-tons (-12 à +12).
  void transpose(int semitones);
};

} // namespace score
