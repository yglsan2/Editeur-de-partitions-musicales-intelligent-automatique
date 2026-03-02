#include "score/core/staff.hpp"

namespace score {

Measure& Staff::addMeasure(const TimeSignature& ts) {
  Measure m;
  m.timeSig = ts;
  measures.push_back(std::move(m));
  return measures.back();
}

void Staff::removeMeasure(int index) {
  if (index < 0 || index >= measureCount()) return;
  measures.erase(measures.begin() + index);
}

Measure* Staff::measureAt(int index) {
  if (index < 0 || index >= measureCount()) return nullptr;
  return &measures[static_cast<size_t>(index)];
}

const Measure* Staff::measureAt(int index) const {
  if (index < 0 || index >= measureCount()) return nullptr;
  return &measures[static_cast<size_t>(index)];
}

} // namespace score
