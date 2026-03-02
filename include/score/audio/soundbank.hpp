#pragma once

#include <QString>
#include <QStringList>
#include <QList>

namespace score {

// Formats de banques sonores supportés (sélection / import).
enum class BankFormat {
  SF2,    // SoundFont 2
  SFZ,    // SFZ (fichiers texte + samples)
  SF3,    // SoundFont 3 (SF2 compressé, Ogg Vorbis)
  VST,    // VST / VSTi (instruments virtuels)
  Cubase, // Formats propriétaires Cubase
};

QString bankFormatExtension(BankFormat f);
QString bankFormatDisplayName(BankFormat f);

// Famille d'instrument pour le choix implicite de la banque.
enum class InstrumentFamily {
  Default,   // Pas d'instrument spécifique
  Piano,
  Violin,    // → par défaut Sonuscore Sustained Chords
  Orchestral,// → par défaut Sonuscore Free Orchestra
  Other,     // → par défaut FluidR3 GM
};

// Entrée dans la liste des banques sonores par défaut.
struct SoundBankEntry {
  QString id;              // identifiant interne (ex. "fluidr3_gm")
  QString displayName;     // nom affiché
  QString defaultPath;     // chemin par défaut (peut être vide si non trouvé)
  BankFormat format = BankFormat::SF2;
  InstrumentFamily suggestedFor = InstrumentFamily::Other; // usage suggéré
};

// Retourne la liste des banques sonores par défaut (SF2, SFZ, SF3, Sonuscore, etc.).
QList<SoundBankEntry> getDefaultSoundBanks();

// Résout le chemin d'une banque par son id (emplacements système + Téléchargements).
QString resolveSoundBankPath(const QString& id);

// Retourne le chemin de la banque à utiliser pour une famille d'instrument,
// en respectant les préférences utilisateur (QSettings).
// Si aucune préférence : violon → sonuscore_sustained, orchestral → sonuscore_orchestra,
// piano/other → fluidr3_gm.
QString getBankPathForInstrument(InstrumentFamily family);

// Ordre de préférence des banques (ids) enregistré par l'utilisateur.
QStringList getSoundBankPreferenceOrder();
void setSoundBankPreferenceOrder(const QStringList& ids);

// Override explicite par famille (id de banque ou chemin personnalisé).
QString getSoundBankOverride(InstrumentFamily family);
void setSoundBankOverride(InstrumentFamily family, const QString& bankIdOrPath);

// Filtre pour dialogs : tous les formats supportés.
inline const char* soundFontFileFilter() {
  return "SoundFont (*.sf2 *.SF2 *.sf3 *.SF3);;SFZ (*.sfz *.SFz);;VST (*.vst3 *.so *.dll);;Tous (*)";
}

inline const char* allBankExtensionsFilter() {
  return "Banques sonores (*.sf2 *.sf3 *.sfz *.vst3);;SoundFont (*.sf2 *.sf3);;SFZ (*.sfz);;VST (*.vst3);;Tous (*)";
}

} // namespace score
