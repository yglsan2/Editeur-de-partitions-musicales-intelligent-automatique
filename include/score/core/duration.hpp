#pragma once

#include "types.hpp"

namespace score {

// Durée d'une note/silence (type + nombre de points d'augmentation)
struct Duration {
  DurationType type = DurationType::Quarter;
  int dots = 0; // 0, 1 ou 2

  // Longueur en "quarts de ronde" (1 = noire, 0.5 = croche, 4 = ronde)
  double quarterLength() const;

  bool operator==(const Duration& other) const = default;
};

} // namespace score
