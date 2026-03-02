#include "score/core/pitch.hpp"

namespace score {

int Pitch::octave() const {
  return midi / 12 - 1;
}

int Pitch::step() const {
  static const int steps[] = { 0, 1, 2, 3, 4, 5, 6, 0, 1, 2, 3, 4 }; // C C# D ...
  return steps[midi % 12];
}

int Pitch::alter() const {
  static const int alters[] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 }; // C=0, C#=1, D=0, ...
  return alters[midi % 12] ? 1 : 0;
}

} // namespace score
