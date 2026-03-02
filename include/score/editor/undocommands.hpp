#pragma once

#include "score/core/score.hpp"
#include <QUndoCommand>

namespace score {

class AddNoteCommand : public QUndoCommand {
public:
  AddNoteCommand(Score* s, int staffIdx, int measureIdx, const Note& note);
  void undo() override;
  void redo() override;

private:
  Score* score_ = nullptr;
  int staffIdx_ = 0, measureIdx_ = 0;
  Note note_;
};

class DeleteNoteCommand : public QUndoCommand {
public:
  DeleteNoteCommand(Score* s, int staffIdx, int measureIdx, int noteIdx);
  void undo() override;
  void redo() override;

private:
  Score* score_ = nullptr;
  int staffIdx_ = 0, measureIdx_ = 0;
  int noteIdx_ = -1;
  Note savedNote_;
};

class AddRestCommand : public QUndoCommand {
public:
  AddRestCommand(Score* s, int staffIdx, int measureIdx, const Rest& rest);
  void undo() override;
  void redo() override;

private:
  Score* score_ = nullptr;
  int staffIdx_ = 0, measureIdx_ = 0;
  Rest rest_;
};

class DeleteRestCommand : public QUndoCommand {
public:
  DeleteRestCommand(Score* s, int staffIdx, int measureIdx, int restIdx);
  void undo() override;
  void redo() override;

private:
  Score* score_ = nullptr;
  int staffIdx_ = 0, measureIdx_ = 0;
  int restIdx_ = -1;
  Rest savedRest_;
};

class DragNoteCommand : public QUndoCommand {
public:
  DragNoteCommand(Score* s, int staffIdx, int measureIdx, double oldOffset, int oldMidi, double newOffset, int newMidi, DurationType durationType);
  void undo() override;
  void redo() override;

private:
  Score* score_ = nullptr;
  int staffIdx_ = 0, measureIdx_ = 0;
  double oldOffset_ = 0, newOffset_ = 0;
  int oldMidi_ = 60, newMidi_ = 60;
  DurationType durationType_ = DurationType::Quarter;
};

class SetNoteDurationCommand : public QUndoCommand {
public:
  SetNoteDurationCommand(Score* s, int staffIdx, int measureIdx, int noteIdx, DurationType newType);
  void undo() override;
  void redo() override;

private:
  Score* score_ = nullptr;
  int staffIdx_ = 0, measureIdx_ = 0, noteIdx_ = -1;
  DurationType oldType_ = DurationType::Quarter, newType_ = DurationType::Quarter;
};

} // namespace score
