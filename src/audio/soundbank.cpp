#include "score/audio/soundbank.hpp"
#include <QFileInfo>
#include <QStandardPaths>
#include <QDir>
#include <QSettings>

namespace score {

QString bankFormatExtension(BankFormat f) {
  switch (f) {
  case BankFormat::SF2: return QStringLiteral("sf2");
  case BankFormat::SFZ: return QStringLiteral("sfz");
  case BankFormat::SF3: return QStringLiteral("sf3");
  case BankFormat::VST: return QStringLiteral("vst3");
  case BankFormat::Cubase: return QStringLiteral("");
  }
  return QStringLiteral("sf2");
}

QString bankFormatDisplayName(BankFormat f) {
  switch (f) {
  case BankFormat::SF2: return QStringLiteral("SoundFont 2");
  case BankFormat::SFZ: return QStringLiteral("SFZ");
  case BankFormat::SF3: return QStringLiteral("SoundFont 3");
  case BankFormat::VST: return QStringLiteral("VST");
  case BankFormat::Cubase: return QStringLiteral("Cubase");
  }
  return QStringLiteral("SF2");
}

static QString findFluidR3Path() {
  QStringList candidates = {
    QStringLiteral("/usr/share/soundfonts/FluidR3_GM.sf2"),
    QStringLiteral("/usr/share/sounds/sf2/FluidR3_GM.sf2"),
    QStringLiteral("/usr/share/soundfonts/fluidr3_gm.sf2"),
    QStringLiteral("/usr/share/sounds/sf2/fluidr3_gm.sf2"),
  };
  const QByteArray envPath = qgetenv("FLUIDR3_GM_SF2");
  if (!envPath.isEmpty())
    candidates.prepend(QString::fromUtf8(envPath));
  for (const QString& p : candidates) {
    if (QFileInfo::exists(p))
      return p;
  }
  return {};
}

// Cherche un dossier ou fichier contenant "name" dans baseDir (récursif limité).
static QString findInDir(const QString& baseDir, const QString& name, int maxDepth) {
  QDir dir(baseDir);
  if (!dir.exists()) return {};
  if (maxDepth <= 0) return {};
  const QFileInfoList entries = dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot);
  for (const QFileInfo& e : entries) {
    if (e.fileName().contains(name, Qt::CaseInsensitive)) {
      if (e.isDir()) return e.absoluteFilePath();
      return e.absoluteFilePath();
    }
  }
  for (const QFileInfo& e : entries) {
    if (e.isDir()) {
      QString sub = findInDir(e.absoluteFilePath(), name, maxDepth - 1);
      if (!sub.isEmpty()) return sub;
    }
  }
  return {};
}

static QString findSonuscoreFreeOrchestraPath() {
  QStringList bases = {
    QStandardPaths::writableLocation(QStandardPaths::DownloadLocation),
    QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
    QDir::homePath(),
  };
  const QByteArray envPath = qgetenv("SONUSCORE_ORCHESTRA_PATH");
  if (!envPath.isEmpty())
    bases.prepend(QString::fromUtf8(envPath));
  for (const QString& base : bases) {
    if (base.isEmpty()) continue;
    QString found = findInDir(base, QStringLiteral("Sonuscore"), 2);
    if (!found.isEmpty()) {
      QDir d(found);
      // Sous-dossier "Free Orchestra" ou fichier .sfz/.nki contenant "orchestra"
      for (const QFileInfo& e : d.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot)) {
        if (e.fileName().contains(QStringLiteral("Free"), Qt::CaseInsensitive) &&
            e.fileName().contains(QStringLiteral("Orchestra"), Qt::CaseInsensitive))
          return e.absoluteFilePath();
        if (e.isDir() && e.fileName().contains(QStringLiteral("Orchestra"), Qt::CaseInsensitive))
          return e.absoluteFilePath();
      }
      return found;
    }
    found = findInDir(base, QStringLiteral("Free Orchestra"), 1);
    if (!found.isEmpty()) return found;
  }
  return {};
}

static QString findSonuscoreSustainedChordsPath() {
  QStringList bases = {
    QStandardPaths::writableLocation(QStandardPaths::DownloadLocation),
    QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
    QDir::homePath(),
  };
  const QByteArray envPath = qgetenv("SONUSCORE_SUSTAINED_CHORDS_PATH");
  if (!envPath.isEmpty())
    bases.prepend(QString::fromUtf8(envPath));
  for (const QString& base : bases) {
    if (base.isEmpty()) continue;
    QString found = findInDir(base, QStringLiteral("Sustained Chords"), 2);
    if (!found.isEmpty()) return found;
    found = findInDir(base, QStringLiteral("Sonuscore"), 2);
    if (!found.isEmpty()) {
      QDir d(found);
      for (const QFileInfo& e : d.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot)) {
        if (e.fileName().contains(QStringLiteral("Sustained"), Qt::CaseInsensitive))
          return e.absoluteFilePath();
      }
    }
  }
  return {};
}

QList<SoundBankEntry> getDefaultSoundBanks() {
  QList<SoundBankEntry> list;
  const QString fluidR3Path = findFluidR3Path();
  const QString sonuscoreOrchestraPath = findSonuscoreFreeOrchestraPath();
  const QString sonuscoreSustainedPath = findSonuscoreSustainedChordsPath();

  list.append({
    QStringLiteral("sonuscore_orchestra"),
    QStringLiteral("Sonuscore Free Orchestra"),
    sonuscoreOrchestraPath,
    BankFormat::SFZ,
    InstrumentFamily::Orchestral,
  });
  list.append({
    QStringLiteral("sonuscore_sustained_chords"),
    QStringLiteral("Sonuscore Sustained Chords"),
    sonuscoreSustainedPath,
    BankFormat::SFZ,
    InstrumentFamily::Violin,
  });
  list.append({
    QStringLiteral("fluidr3_gm"),
    QStringLiteral("FluidR3 GM (General MIDI)"),
    fluidR3Path,
    BankFormat::SF2,
    InstrumentFamily::Piano,
  });
  list.append({
    QStringLiteral("custom"),
    QStringLiteral("Fichier personnalisé..."),
    {},
    BankFormat::SF2,
    InstrumentFamily::Other,
  });
  return list;
}

QString resolveSoundBankPath(const QString& id) {
  if (id.startsWith(QStringLiteral("custom:")))
    return id.mid(7).trimmed();
  if (id == QStringLiteral("fluidr3_gm"))
    return findFluidR3Path();
  if (id == QStringLiteral("sonuscore_orchestra"))
    return findSonuscoreFreeOrchestraPath();
  if (id == QStringLiteral("sonuscore_sustained_chords"))
    return findSonuscoreSustainedChordsPath();
  return {};
}

static QString defaultBankIdForFamily(InstrumentFamily family) {
  switch (family) {
  case InstrumentFamily::Violin:    return QStringLiteral("sonuscore_sustained_chords");
  case InstrumentFamily::Orchestral: return QStringLiteral("sonuscore_orchestra");
  case InstrumentFamily::Piano:
  case InstrumentFamily::Other:
  case InstrumentFamily::Default:   return QStringLiteral("fluidr3_gm");
  }
  return QStringLiteral("fluidr3_gm");
}

QString getBankPathForInstrument(InstrumentFamily family) {
  QString overrideId = getSoundBankOverride(family);
  if (!overrideId.isEmpty()) {
    if (QFileInfo::exists(overrideId))
      return overrideId;
    QString resolved = resolveSoundBankPath(overrideId);
    if (!resolved.isEmpty() && QFileInfo::exists(resolved))
      return resolved;
    if (overrideId.startsWith(QStringLiteral("custom:")))
      return overrideId.mid(7).trimmed();
    return resolved.isEmpty() ? overrideId : resolved;
  }
  QStringList order = getSoundBankPreferenceOrder();
  for (const QString& id : order) {
    if (id.isEmpty()) continue;
    QString path = resolveSoundBankPath(id);
    if (!path.isEmpty() && (path.contains(QLatin1Char('/')) || QFileInfo::exists(path)))
      return path;
  }
  QString defaultId = defaultBankIdForFamily(family);
  return resolveSoundBankPath(defaultId);
}

QStringList getSoundBankPreferenceOrder() {
  QSettings s;
  return s.value(QStringLiteral("soundBankPreferenceOrder")).toStringList();
}

void setSoundBankPreferenceOrder(const QStringList& ids) {
  QSettings s;
  s.setValue(QStringLiteral("soundBankPreferenceOrder"), ids);
}

static QString settingsKeyForFamily(InstrumentFamily family) {
  switch (family) {
  case InstrumentFamily::Default:   return QStringLiteral("soundBankOverrideDefault");
  case InstrumentFamily::Piano:     return QStringLiteral("soundBankOverridePiano");
  case InstrumentFamily::Violin:   return QStringLiteral("soundBankOverrideViolin");
  case InstrumentFamily::Orchestral: return QStringLiteral("soundBankOverrideOrchestral");
  case InstrumentFamily::Other:    return QStringLiteral("soundBankOverrideOther");
  }
  return QStringLiteral("soundBankOverrideDefault");
}

QString getSoundBankOverride(InstrumentFamily family) {
  QSettings s;
  return s.value(settingsKeyForFamily(family)).toString();
}

void setSoundBankOverride(InstrumentFamily family, const QString& bankIdOrPath) {
  QSettings s;
  s.setValue(settingsKeyForFamily(family), bankIdOrPath);
}

} // namespace score
