#include "score/editor/shortcuts.hpp"
#include <QtGui/QKeySequence>
#include <QtGui/QKeyEvent>

namespace score {

QKeySequence shortcutKey(ShortcutId id) {
  switch (id) {
  case ShortcutId::Undo:           return QKeySequence::Undo;
  case ShortcutId::Redo:          return QKeySequence::Redo;
  case ShortcutId::Copy:          return QKeySequence::Copy;
  case ShortcutId::Paste:         return QKeySequence::Paste;
  case ShortcutId::Delete:        return QKeySequence::Delete;
  case ShortcutId::DurationWhole: return QKeySequence(Qt::Key_1);
  case ShortcutId::DurationHalf:  return QKeySequence(Qt::Key_2);
  case ShortcutId::DurationQuarter:   return QKeySequence(Qt::Key_4);
  case ShortcutId::DurationEighth:   return QKeySequence(Qt::Key_8);
  case ShortcutId::DurationSixteenth: return QKeySequence(Qt::Key_6);
  case ShortcutId::DurationThirtySecond: return QKeySequence(Qt::Key_3);
  }
  return QKeySequence();
}

bool matchesShortcut(const QKeyEvent* event, ShortcutId id) {
  QKeySequence seq(static_cast<int>(event->key()) | (event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier | Qt::MetaModifier)));
  return seq == shortcutKey(id);
}
}
