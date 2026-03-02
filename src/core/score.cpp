#include "score/core/score.hpp"
#include <algorithm>

namespace score {

Staff& Score::addStaff(ClefType clef) {
  Staff s;
  s.clef = clef;
  staves.push_back(std::move(s));
  return staves.back();
}

Staff* Score::staffAt(int index) {
  if (index < 0 || index >= staffCount()) return nullptr;
  return &staves[static_cast<size_t>(index)];
}

const Staff* Score::staffAt(int index) const {
  if (index < 0 || index >= staffCount()) return nullptr;
  return &staves[static_cast<size_t>(index)];
}

int Score::measureCount() const {
  int n = 0;
  for (const auto& s : staves)
    n = std::max(n, s.measureCount());
  return n;
}

void Score::appendMeasure(const TimeSignature& ts) {
  for (auto& s : staves)
    s.addMeasure(ts);
}

void Score::removeMeasureAt(int index) {
  for (auto& s : staves)
    s.removeMeasure(index);
}

void Score::transpose(int semitones) {
  if (semitones == 0) return;
  semitones = std::clamp(semitones, -12, 12);
  for (auto& staff : staves) {
    for (auto& meas : staff.measures) {
      for (auto& n : meas.notes) {
        int m = n.pitch.midi + semitones;
        n.pitch.midi = static_cast<std::int8_t>(std::clamp(m, 0, 127));
      }
    }
  }
}

} // namespace score
