#pragma once

#include "score/core/score.hpp"
#include "score/core/types.hpp"
#include <QRectF>
#include <QVector>

namespace score {

// Dimensions de mise en page (LilyPond / MuseScore / Gould)
// Convention : ligne du bas = ligne 4 (staffTop + 4*staffLineSpacing)
// linePos (midiToStaffLine) : 0 = ligne du bas, 0.5 = interligne, 4 = ligne du milieu (B4 sol)
struct LayoutConstants {
  double staffLineSpacing = 9.0;   // espace entre lignes (LilyPond : un peu plus aéré)
  double measureWidth = 128.0;     // mesure un peu plus large
  double minNoteSpacing = 22.0;
  double noteHeadWidth = 10.2;     // staffLineSpacing * 1.13
  double noteHeadHeight = 7.5;     // légèrement < 1 espace
  double stemLength = 30.0;        // ~3.3 espaces
  double stemWidth = 1.25;
  double clefWidth = 30.0;
  double keySigWidth = 14.0;
  double timeSigWidth = 22.0;
  double barLineWidth = 1.5;
  double staffPaddingTop = 12.0;
  double staffPaddingBottom = 12.0;
  double staffSpacing = 88.0;       // entre deux portées
  double scoreHeaderHeight = 44.0;  // espace pour titre + compositeur (LilyPond)
  double systemBraceWidth = 12.0;   // largeur accolade système (piano)
};

// linePos : 0 = ligne du bas (E4 sol), négatif = au-dessus. Lignes sol : 0, -1.5, -3.5, -5, -6.5
inline double midiToStaffLine(int midi, ClefType clef) {
  if (clef == ClefType::Treble)
    return (64 - midi) * 0.5;  // E4 (64) = ligne du bas
  if (clef == ClefType::Bass)
    return (43 - midi) * 0.5;  // G2 (43) = ligne du bas
  return (60 - midi) * 0.5;
}

// Centre Y de la tête (Gould / LilyPond) : 5 lignes espacées de h, bas = ligne 4 → staffTop+4h
// Entre deux lignes = 3 demi-tons → linePos 1.5. Donc centerY = staffTop + (4 + linePos/1.5)*h
inline double linePosToCenterY(double linePos, double staffTop, double staffLineSpacing) {
  return staffTop + (4.0 + linePos / 1.5) * staffLineSpacing;
}

} // namespace score
