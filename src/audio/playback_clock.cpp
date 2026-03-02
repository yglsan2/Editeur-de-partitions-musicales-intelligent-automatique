#include "score/audio/playback_clock.hpp"
#include "score/core/measure.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace score {

// --- Vélocité à partir du texte de nuance (MuseScore / standard) ---
static int dynamicToVelocity(const std::string& text) {
  if (text.empty()) return 80;
  // Normaliser (minuscules) pour comparaison
  std::string t = text;
  for (char& c : t) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  if (t == "ppp" || t == "pppp") return 25;
  if (t == "pp") return 40;
  if (t == "p") return 55;
  if (t == "mp") return 65;
  if (t == "mf") return 75;
  if (t == "f") return 95;
  if (t == "ff") return 110;
  if (t == "fff" || t == "ffff") return 120;
  if (t == "fp" || t == "sfp") return 95;  // attaque forte, puis décroît (géré par durée courte si besoin)
  if (t == "sf" || t == "sfz" || t == "sffz") return 110;
  // défaut
  return 80;
}

// --- Interpolation de vélocité dans un hairpin (crescendo / decrescendo) ---
// Retourne la vélocité au temps quarterTime dans [startQuarter, endQuarter].
// crescendo: velStart -> velEnd (monte), decrescendo: velStart -> velEnd (descend).
static double velocityInHairpin(double startQuarter, double endQuarter, double quarterTime,
                                int velStart, int velEnd, HairpinType type) {
  if (endQuarter <= startQuarter) return static_cast<double>(velStart);
  double t = (quarterTime - startQuarter) / (endQuarter - startQuarter);
  t = std::clamp(t, 0.0, 1.0);
  if (type == HairpinType::Decrescendo)
    return velStart + t * (velEnd - velStart);
  return velStart + t * (velEnd - velStart);  // Crescendo: idem, velEnd > velStart
}

// --- Vélocité effective au temps global (en quarters) pour une portée ---
// Prend en compte les dynamiques et les hairpins au moment exact (pas de décalage).
static int getVelocityAt(const Score& score, int staffIdx, double globalQuarter) {
  const Staff& staff = score.staves[static_cast<size_t>(staffIdx)];
  int vel = 80;
  double measureStartQuarter = 0.0;

  for (int m = 0; m < staff.measureCount(); ++m) {
    const Measure& meas = staff.measures[static_cast<size_t>(m)];
    const double measureQuarters = meas.quarterLength();
    const double measureEndQuarter = measureStartQuarter + measureQuarters;

    if (measureEndQuarter <= globalQuarter) {
      // Mise à jour par les dynamiques de cette mesure (après la mesure, on garde la dernière)
      for (const Dynamic& d : meas.dynamics)
        vel = dynamicToVelocity(d.text);
      measureStartQuarter = measureEndQuarter;
      continue;
    }

    // On est dans cette mesure : appliquer les dynamiques à l'instant globalQuarter (dynQuarter <= globalQuarter)
    for (const Dynamic& d : meas.dynamics) {
      double dynQuarter = measureStartQuarter + d.offset;
      if (dynQuarter <= globalQuarter)
        vel = dynamicToVelocity(d.text);
    }
    for (const Hairpin& hp : meas.hairpins) {
      double startQ = measureStartQuarter + hp.startOffset;
      double endQ = measureStartQuarter + hp.endOffset;
      if (globalQuarter < startQ || globalQuarter > endQ)
        continue;
      int vStart = vel;
      int vEnd = (hp.type == HairpinType::Crescendo) ? 110 : 50;
      for (const Dynamic& d : meas.dynamics) {
        if (d.offset <= hp.startOffset)
          vStart = dynamicToVelocity(d.text);
      }
      return static_cast<int>(velocityInHairpin(startQ, endQ, globalQuarter, vStart, vEnd, hp.type));
    }
    return vel;
  }
  return vel;
}

// --- Facteur de durée selon articulation (MuseScore : staccato = courte, etc.) ---
static double articulationDurationFactor(Articulation a) {
  switch (a) {
  case Articulation::Staccato:       return 0.5;
  case Articulation::Staccatissimo:  return 0.25;
  case Articulation::Marcato:        return 0.8;
  case Articulation::Portato:        return 1.0;
  default:                           return 1.0;
  }
}

// --- Facteur de vélocité selon articulation (accent = plus fort, etc.) ---
static double articulationVelocityFactor(Articulation a) {
  switch (a) {
  case Articulation::Accent:   return 1.25;
  case Articulation::Marcato:  return 1.35;
  case Articulation::Tenuto:   return 1.08;
  default:                     return 1.0;
  }
}

// --- Durée de la note de grâce en quarters (avant la note principale) ---
// Appoggiatura : prend une partie du temps de la note principale (ex. 1/2).
// Acciaccatura : très courte (ex. 1/16 de beat).
static double graceNoteDurationQuarter(const Note& mainNote, GraceType gt) {
  if (gt == GraceType::None) return 0;
  double mainQ = noteQuarterLength(mainNote);
  if (gt == GraceType::Appoggiatura)
    return mainQ * 0.5;  // moitié de la note principale
  // Acciaccatura : très courte (environ 1/8 de noire)
  return 0.125;
}

std::vector<PlaybackEvent> buildPlaybackEvents(const Score& score) {
  std::vector<PlaybackEvent> events;
  if (score.staves.empty() || score.tempoBpm <= 0)
    return events;

  const double msPerQuarter = 60.0 * 1000.0 / score.tempoBpm;

  for (int staffIdx = 0; staffIdx < score.staffCount(); ++staffIdx) {
    const Staff& staff = score.staves[static_cast<size_t>(staffIdx)];
    double measureStartQuarter = 0.0;

    for (int measIdx = 0; measIdx < staff.measureCount(); ++measIdx) {
      const Measure& meas = staff.measures[static_cast<size_t>(measIdx)];
      const double measureQuarters = meas.quarterLength();
      const auto& notes = meas.notes;

      std::vector<bool> isTieContinuation(notes.size(), false);
      std::vector<double> playbackEndOffset(notes.size(), -1.0);
      for (const Tie& tie : meas.ties) {
        if (tie.endNoteIdx != tie.startNoteIdx)
          isTieContinuation[tie.endNoteIdx] = true;
      }
      for (const Tie& tie : meas.ties) {
        if (tie.startNoteIdx >= notes.size() || tie.endNoteIdx >= notes.size())
          continue;
        size_t e = tie.endNoteIdx;
        while (e < notes.size()) {
          size_t next = static_cast<size_t>(-1);
          for (const Tie& t2 : meas.ties) {
            if (t2.startNoteIdx == e) { next = t2.endNoteIdx; break; }
          }
          if (next == static_cast<size_t>(-1)) break;
          e = next;
        }
        double endQuarter = notes[e].offset + noteQuarterLength(notes[e]);
        if (playbackEndOffset[tie.startNoteIdx] < 0 || endQuarter > playbackEndOffset[tie.startNoteIdx])
          playbackEndOffset[tie.startNoteIdx] = endQuarter;
      }

      // Slur (legato) : durée étendue jusqu'au début de la note suivante dans la liaison de phrasé
      std::vector<double> legatoEndQuarter(notes.size(), -1.0);
      for (const Slur& slur : meas.slurs) {
        if (slur.startNoteIdx >= notes.size() || slur.endNoteIdx >= notes.size()) continue;
        std::vector<std::pair<double, size_t>> slurNotes;
        for (size_t k = slur.startNoteIdx; k <= slur.endNoteIdx; ++k)
          slurNotes.emplace_back(notes[k].offset, k);
        std::sort(slurNotes.begin(), slurNotes.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (size_t k = 0; k + 1 < slurNotes.size(); ++k)
          legatoEndQuarter[slurNotes[k].second] = slurNotes[k + 1].first;
      }

      // Ordre par offset pour glissando (note suivante) et traitement cohérent
      std::vector<std::pair<double, size_t>> orderByOffset;
      for (size_t k = 0; k < notes.size(); ++k)
        orderByOffset.emplace_back(notes[k].offset, k);
      std::sort(orderByOffset.begin(), orderByOffset.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

      struct DeferredNoteOff { double endQuarter = -1; int midiKey = 0; };
      DeferredNoteOff deferredGlissando;  // réinitialisé par mesure (glissando ne lie pas entre mesures)

      for (size_t ko = 0; ko < orderByOffset.size(); ++ko) {
        size_t i = orderByOffset[ko].second;
        if (isTieContinuation[i])
          continue;
        const Note& n = notes[i];
        double startQuarter = measureStartQuarter + n.offset;
        double durationQuarter;
        if (playbackEndOffset[i] >= 0)
          durationQuarter = playbackEndOffset[i] - n.offset;
        else
          durationQuarter = noteQuarterLength(n);
        if (legatoEndQuarter[i] >= 0)
          durationQuarter = std::min(durationQuarter, legatoEndQuarter[i] - n.offset);

        if (durationQuarter <= 0)
          continue;

        // Glissando : si la note précédente avait un glissando, émettre pitch bend puis son NoteOff au début de cette note
        if (deferredGlissando.endQuarter >= 0) {
          double prevEndMs = deferredGlissando.endQuarter * msPerQuarter;
          double currStartMs = startQuarter * msPerQuarter;
          const Note& prevNote = notes[orderByOffset[ko - 1].second];
          int midiFrom = prevNote.pitch.midi;
          int midiTo = n.pitch.midi;
          int delta = midiTo - midiFrom;
          const double bendStepMs = 20.0;
          double t = prevEndMs;
          while (t < currStartMs - 0.01) {
            double frac = (t - prevEndMs) / (currStartMs - prevEndMs);
            frac = std::clamp(frac, 0.0, 1.0);
            int bendVal;
            if (std::abs(delta) <= 2) {
              bendVal = 8192 + static_cast<int>(std::round(delta * frac * 4096));
              bendVal = std::clamp(bendVal, 0, 16383);
            } else {
              int semi = midiFrom + static_cast<int>(std::round(delta * frac));
              semi = std::clamp(semi, 0, 127);
              bendVal = 8192 + (semi - midiFrom) * 4096;
              bendVal = std::clamp(bendVal, 0, 16383);
            }
            PlaybackEvent pb;
            pb.timeMs = t;
            pb.type = PlaybackEvent::Type::PitchBend;
            pb.channel = staffIdx;
            pb.pitchBendValue = bendVal;
            events.push_back(pb);
            t += bendStepMs;
          }
          PlaybackEvent pbEnd;
          pbEnd.timeMs = currStartMs;
          pbEnd.type = PlaybackEvent::Type::PitchBend;
          pbEnd.channel = staffIdx;
          pbEnd.pitchBendValue = 8192 + delta * 4096;
          pbEnd.pitchBendValue = std::clamp(pbEnd.pitchBendValue, 0, 16383);
          events.push_back(pbEnd);
          PlaybackEvent prevOff;
          prevOff.timeMs = currStartMs;
          prevOff.type = PlaybackEvent::Type::NoteOff;
          prevOff.channel = staffIdx;
          prevOff.midiKey = deferredGlissando.midiKey;
          events.push_back(prevOff);
          PlaybackEvent resetBend;
          resetBend.timeMs = currStartMs;
          resetBend.type = PlaybackEvent::Type::PitchBend;
          resetBend.channel = staffIdx;
          resetBend.pitchBendValue = 8192;
          events.push_back(resetBend);
          deferredGlissando.endQuarter = -1;
        }

        // Fermata : allonger la durée (x2 comme convention courante)
        double durationMultiplier = n.fermata ? 2.0 : 1.0;
        durationQuarter *= durationMultiplier;

        // Articulation : raccourcir la durée jouée (staccato, etc.)
        double articDurFactor = articulationDurationFactor(n.articulation);
        double playDurationQuarter = durationQuarter * articDurFactor;

        // Ottava (8va / 8vb) : décalage en demi-tons pour cette note si elle est dans une plage ottava
        int ottavaShift = 0;
        for (const Ottava& ot : meas.ottavas) {
          if (n.offset >= ot.startOffset && n.offset < ot.endOffset) {
            ottavaShift = ot.semitones;
            break;
          }
        }
        int midiKey = std::clamp(n.pitch.midi + ottavaShift, 0, 127);

        // Vélocité : nuance + hairpin + articulation
        int baseVel = getVelocityAt(score, staffIdx, startQuarter);
        double velFactor = articulationVelocityFactor(n.articulation);
        int velocity = static_cast<int>(std::clamp(std::round(baseVel * velFactor), 1.0, 127.0));

        // Note de grâce : jouer la grâce avant la note principale
        if (n.graceType != GraceType::None) {
          double graceQ = graceNoteDurationQuarter(n, n.graceType);
          double graceStartQuarter = startQuarter - graceQ;
          double graceTimeMs = graceStartQuarter * msPerQuarter;
          double graceEndMs = startQuarter * msPerQuarter;
          if (graceTimeMs < 0) graceTimeMs = 0;
          PlaybackEvent graceOn;
          graceOn.timeMs = graceTimeMs;
          graceOn.type = PlaybackEvent::Type::NoteOn;
          graceOn.channel = staffIdx;
          graceOn.midiKey = midiKey;
          graceOn.velocity = static_cast<int>(std::clamp(std::round(getVelocityAt(score, staffIdx, graceStartQuarter) * velFactor * 0.9), 1.0, 127.0));
          events.push_back(graceOn);
          PlaybackEvent graceOff;
          graceOff.timeMs = graceEndMs;
          graceOff.type = PlaybackEvent::Type::NoteOff;
          graceOff.channel = staffIdx;
          graceOff.midiKey = midiKey;
          events.push_back(graceOff);
          // Appoggiatura : raccourcir la note principale du temps de la grâce
          if (n.graceType == GraceType::Appoggiatura)
            playDurationQuarter = std::max(0.01, playDurationQuarter - graceQ);
        }

        // Breath mark : reprise de souffle à la fin d'une note → raccourcir légèrement la durée jouée
        for (const BreathMark& bm : meas.breathMarks) {
          double noteEnd = n.offset + durationQuarter;
          if (bm.offset >= n.offset && bm.offset <= noteEnd + 0.001) {
            playDurationQuarter = std::max(0.01, playDurationQuarter - std::min(0.05, durationQuarter * 0.15));
            break;
          }
        }

        double timeMs = startQuarter * msPerQuarter;
        double endMs = (startQuarter + playDurationQuarter) * msPerQuarter;

        // Trille : jouer alternance note principale / note supérieure (demi-ton au-dessus)
        if (n.ornament == Ornament::Trill && playDurationQuarter > 0.05) {
          const double trillNoteQuarter = 0.125;  // croche pour chaque alternance
          int upperMidi = std::min(127, midiKey + 2);  // ton au-dessus (2 demi-tons)
          double t = 0;
          bool mainNote = true;
          while (t < playDurationQuarter) {
            double noteEnd = std::min(t + trillNoteQuarter, playDurationQuarter);
            double onMs = (startQuarter + t) * msPerQuarter;
            double offMs = (startQuarter + noteEnd) * msPerQuarter;
            int key = mainNote ? midiKey : upperMidi;
            PlaybackEvent eOn;
            eOn.timeMs = onMs;
            eOn.type = PlaybackEvent::Type::NoteOn;
            eOn.channel = staffIdx;
            eOn.midiKey = key;
            eOn.velocity = velocity;
            events.push_back(eOn);
            PlaybackEvent eOff;
            eOff.timeMs = offMs;
            eOff.type = PlaybackEvent::Type::NoteOff;
            eOff.channel = staffIdx;
            eOff.midiKey = key;
            events.push_back(eOff);
            t = noteEnd;
            mainNote = !mainNote;
          }
        } else {
          PlaybackEvent on;
          on.timeMs = timeMs;
          on.type = PlaybackEvent::Type::NoteOn;
          on.channel = staffIdx;
          on.midiKey = midiKey;
          on.velocity = velocity;
          events.push_back(on);

          if (n.glissando && ko + 1 < orderByOffset.size()) {
            deferredGlissando.endQuarter = startQuarter + playDurationQuarter;
            deferredGlissando.midiKey = midiKey;
          } else {
            PlaybackEvent off;
            off.timeMs = endMs;
            off.type = PlaybackEvent::Type::NoteOff;
            off.channel = staffIdx;
            off.midiKey = midiKey;
            events.push_back(off);
          }
        }
      }

      measureStartQuarter += measureQuarters;
    }
  }

  // Tri : temps croissant ; à temps égal : NoteOff (1) puis PitchBend (2) puis NoteOn (0) pour glissando et legato corrects.
  auto eventOrder = [](PlaybackEvent::Type t) {
    if (t == PlaybackEvent::Type::NoteOff) return 0;
    if (t == PlaybackEvent::Type::PitchBend) return 1;
    return 2;  // NoteOn
  };
  std::sort(events.begin(), events.end(), [&eventOrder](const PlaybackEvent& a, const PlaybackEvent& b) {
    if (std::fabs(a.timeMs - b.timeMs) > 0.001)
      return a.timeMs < b.timeMs;
    return eventOrder(a.type) < eventOrder(b.type);
  });
  return events;
}

double totalPlaybackDurationMs(const Score& score) {
  if (score.staves.empty() || score.tempoBpm <= 0)
    return 0;
  const double msPerQuarter = 60.0 * 1000.0 / score.tempoBpm;
  double maxEndMs = 0;
  for (int staffIdx = 0; staffIdx < score.staffCount(); ++staffIdx) {
    const Staff& staff = score.staves[static_cast<size_t>(staffIdx)];
    double measureStartQuarter = 0.0;
    for (int m = 0; m < staff.measureCount(); ++m) {
      const Measure& meas = staff.measures[static_cast<size_t>(m)];
      for (size_t i = 0; i < meas.notes.size(); ++i) {
        const Note& n = meas.notes[i];
        double dur = noteQuarterLength(n);
        if (n.fermata) dur *= 2.0;
        double endMs = (measureStartQuarter + n.offset + dur) * msPerQuarter;
        if (endMs > maxEndMs) maxEndMs = endMs;
      }
      measureStartQuarter += meas.quarterLength();
    }
  }
  return maxEndMs;
}

} // namespace score
