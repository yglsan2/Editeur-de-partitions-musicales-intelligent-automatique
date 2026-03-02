#include "score/core/measure.hpp"
#include <algorithm>

namespace score {

void Measure::addNote(Note n) {
  notes.push_back(std::move(n));
  sortElements();
}

void Measure::addRest(Rest r) {
  rests.push_back(std::move(r));
  sortElements();
}

void Measure::sortElements() {
  auto byOffset = [](const auto& a, const auto& b) { return a.offset < b.offset; };
  std::ranges::sort(notes, byOffset);
  std::ranges::sort(rests, byOffset);
}

} // namespace score
