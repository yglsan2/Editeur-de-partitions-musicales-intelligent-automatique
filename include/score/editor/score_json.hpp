#pragma once

#include "score/core/score.hpp"
#include <QJsonDocument>

namespace score {

QJsonDocument scoreToJson(const Score& s);
bool scoreFromJson(const QJsonDocument& doc, Score& s);

} // namespace score
