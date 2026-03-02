#include "score/editor/undocommands.hpp"
#include "score/core/measure.hpp"
#include <QObject>
#include <cmath>
#include <algorithm>

namespace score {

namespace {
int findNoteIndex(Measure* m, double offset, int midi, DurationType type) {
  if (!m) return -1;
  for (size_t i = 0; i < m->notes.size(); ++i) {
    const Note& n = m->notes[i];
    if (std::abs(n.offset - offset) < 1e-6 && n.pitch.midi == midi && n.duration.type == type)
      return static_cast<int>(i);
  }
  return -1;
}
int findRestIndex(Measure* m, double offset, DurationType type) {
  if (!m) return -1;
  for (size_t i = 0; i < m->rests.size(); ++i) {
    const Rest& r = m->rests[i];
    if (std::abs(r.offset - offset) < 1e-6 && r.duration.type == type)
      return static_cast<int>(i);
  }
  return -1;
}
}

AddNoteCommand::AddNoteCommand(Score* s, int staffIdx, int measureIdx, const Note& note)
  : QUndoCommand(QObject::tr("Ajouter note"))
  , score_(s), staffIdx_(staffIdx), measureIdx_(measureIdx), note_(note) {}

void AddNoteCommand::redo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  meas->addNote(note_);
}

void AddNoteCommand::undo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  int idx = findNoteIndex(meas, note_.offset, note_.pitch.midi, note_.duration.type);
  if (idx >= 0 && idx < static_cast<int>(meas->notes.size())) {
    meas->notes.erase(meas->notes.begin() + idx);
  }
}

DeleteNoteCommand::DeleteNoteCommand(Score* s, int staffIdx, int measureIdx, int noteIdx)
  : QUndoCommand(QObject::tr("Supprimer note"))
  , score_(s), staffIdx_(staffIdx), measureIdx_(measureIdx), noteIdx_(noteIdx) {
  if (score_) {
    Staff* staff = score_->staffAt(staffIdx_);
    if (staff) {
      Measure* meas = staff->measureAt(measureIdx_);
      if (meas && noteIdx >= 0 && noteIdx < static_cast<int>(meas->notes.size())) {
        savedNote_ = meas->notes[static_cast<size_t>(noteIdx)];
      }
    }
  }
}

void DeleteNoteCommand::redo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  int idx = findNoteIndex(meas, savedNote_.offset, savedNote_.pitch.midi, savedNote_.duration.type);
  if (idx >= 0)
    meas->notes.erase(meas->notes.begin() + idx);
}

void DeleteNoteCommand::undo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  meas->addNote(savedNote_);
}

AddRestCommand::AddRestCommand(Score* s, int staffIdx, int measureIdx, const Rest& rest)
  : QUndoCommand(QObject::tr("Ajouter silence"))
  , score_(s), staffIdx_(staffIdx), measureIdx_(measureIdx), rest_(rest) {}

void AddRestCommand::redo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  meas->addRest(rest_);
}

void AddRestCommand::undo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  int idx = findRestIndex(meas, rest_.offset, rest_.duration.type);
  if (idx >= 0 && idx < static_cast<int>(meas->rests.size())) {
    meas->rests.erase(meas->rests.begin() + idx);
  }
}

DeleteRestCommand::DeleteRestCommand(Score* s, int staffIdx, int measureIdx, int restIdx)
  : QUndoCommand(QObject::tr("Supprimer silence"))
  , score_(s), staffIdx_(staffIdx), measureIdx_(measureIdx), restIdx_(restIdx) {
  if (score_) {
    Staff* staff = score_->staffAt(staffIdx_);
    if (staff) {
      Measure* meas = staff->measureAt(measureIdx_);
      if (meas && restIdx_ >= 0 && restIdx_ < static_cast<int>(meas->rests.size())) {
        savedRest_ = meas->rests[static_cast<size_t>(restIdx_)];
      }
    }
  }
}

void DeleteRestCommand::redo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  int idx = findRestIndex(meas, savedRest_.offset, savedRest_.duration.type);
  if (idx >= 0)
    meas->rests.erase(meas->rests.begin() + idx);
}

void DeleteRestCommand::undo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  meas->addRest(savedRest_);
}

DragNoteCommand::DragNoteCommand(Score* s, int staffIdx, int measureIdx, double oldOffset, int oldMidi, double newOffset, int newMidi, DurationType durationType)
  : QUndoCommand(QObject::tr("Déplacer note"))
  , score_(s), staffIdx_(staffIdx), measureIdx_(measureIdx)
  , oldOffset_(oldOffset), newOffset_(newOffset), oldMidi_(oldMidi), newMidi_(newMidi), durationType_(durationType) {}

void DragNoteCommand::redo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  int idx = findNoteIndex(meas, oldOffset_, oldMidi_, durationType_);
  if (idx < 0) return;
  meas->notes[static_cast<size_t>(idx)].offset = newOffset_;
  meas->notes[static_cast<size_t>(idx)].pitch.midi = static_cast<std::int8_t>(std::clamp(newMidi_, 0, 127));
  meas->sortElements();
}

void DragNoteCommand::undo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas) return;
  int idx = findNoteIndex(meas, newOffset_, newMidi_, durationType_);
  if (idx < 0) return;
  meas->notes[static_cast<size_t>(idx)].offset = oldOffset_;
  meas->notes[static_cast<size_t>(idx)].pitch.midi = static_cast<std::int8_t>(std::clamp(oldMidi_, 0, 127));
  meas->sortElements();
}

SetNoteDurationCommand::SetNoteDurationCommand(Score* s, int staffIdx, int measureIdx, int noteIdx, DurationType newType)
  : QUndoCommand(QObject::tr("Changer durée"))
  , score_(s), staffIdx_(staffIdx), measureIdx_(measureIdx), noteIdx_(noteIdx), newType_(newType) {
  if (score_) {
    Staff* staff = score_->staffAt(staffIdx);
    if (staff) {
      Measure* meas = staff->measureAt(measureIdx);
      if (meas && noteIdx >= 0 && noteIdx < static_cast<int>(meas->notes.size())) {
        oldType_ = meas->notes[static_cast<size_t>(noteIdx)].duration.type;
      }
    }
  }
}

void SetNoteDurationCommand::redo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas || noteIdx_ < 0 || noteIdx_ >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(noteIdx_)].duration.type = newType_;
  meas->notes[static_cast<size_t>(noteIdx_)].duration.dots = 0;
}

void SetNoteDurationCommand::undo() {
  if (!score_) return;
  Staff* staff = score_->staffAt(staffIdx_);
  if (!staff) return;
  Measure* meas = staff->measureAt(measureIdx_);
  if (!meas || noteIdx_ < 0 || noteIdx_ >= static_cast<int>(meas->notes.size())) return;
  meas->notes[static_cast<size_t>(noteIdx_)].duration.type = oldType_;
  meas->notes[static_cast<size_t>(noteIdx_)].duration.dots = 0;
}

} // namespace score
