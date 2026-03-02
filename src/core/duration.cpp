#include "score/core/duration.hpp"

namespace score {

double Duration::quarterLength() const {
  double base = 4.0 / static_cast<int>(type);
  // points : +50% par point (1 dot = 1.5x, 2 dots = 1.75x)
  double factor = 1.0;
  double add = 0.5;
  for (int d = 0; d < dots; ++d) {
    factor += add;
    add *= 0.5;
  }
  return base * factor;
}

} // namespace score
