#pragma once

#include <cstdint>

namespace score {

// Hauteur : numéro MIDI (60 = Do4, 69 = La4)
struct Pitch {
  std::int8_t midi = 60;

  static constexpr int middleC = 60;

  int octave() const;
  int step() const;  // 0=Do, 1=Ré, ..., 6=Si
  int alter() const; // -1 bémol, 0, +1 dièse (simplifié)

  bool operator==(const Pitch& other) const = default;
};

} // namespace score
