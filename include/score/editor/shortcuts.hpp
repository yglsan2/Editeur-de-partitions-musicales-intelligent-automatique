#pragma once

#include <QKeySequence>

class QKeyEvent;

namespace score {

enum class ShortcutId {
  Undo,
  Redo,
  Copy,
  Paste,
  Delete,
  DurationWhole,
  DurationHalf,
  DurationQuarter,
  DurationEighth,
  DurationSixteenth,
  DurationThirtySecond
};

QKeySequence shortcutKey(ShortcutId id);
bool matchesShortcut(const QKeyEvent* event, ShortcutId id);

}
