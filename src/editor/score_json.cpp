#include "score/editor/score_json.hpp"
#include "score/core/types.hpp"
#include <QJsonArray>
#include <QJsonObject>

namespace score {

static QString clefToString(ClefType c) {
  switch (c) {
  case ClefType::Treble: return "treble";
  case ClefType::Bass:   return "bass";
  case ClefType::Alto:   return "alto";
  case ClefType::Tenor:  return "tenor";
  }
  return "treble";
}

static ClefType clefFromString(const QString& s) {
  if (s == "bass") return ClefType::Bass;
  if (s == "alto") return ClefType::Alto;
  if (s == "tenor") return ClefType::Tenor;
  return ClefType::Treble;
}

static int durationTypeToInt(DurationType t) {
  return static_cast<int>(t);
}

static DurationType durationTypeFromInt(int v) {
  switch (v) {
  case 1:  return DurationType::Whole;
  case 2:  return DurationType::Half;
  case 4:  return DurationType::Quarter;
  case 8:  return DurationType::Eighth;
  case 16: return DurationType::Sixteenth;
  case 32: return DurationType::ThirtySecond;
  }
  return DurationType::Quarter;
}

QJsonDocument scoreToJson(const Score& s) {
  QJsonObject root;
  root["title"] = QString::fromStdString(s.title);
  root["composer"] = QString::fromStdString(s.composer);
  root["tempoBpm"] = s.tempoBpm;

  QJsonArray stavesArr;
  for (const Staff& staff : s.staves) {
    QJsonObject so;
    so["clef"] = clefToString(staff.clef);
    so["keySig"] = staff.keySig;
    so["keyMode"] = (staff.keyMode == KeyMode::Minor) ? 1 : 0;
    QJsonArray measuresArr;
    for (const Measure& m : staff.measures) {
      QJsonObject mo;
      mo["num"] = m.timeSig.numerator;
      mo["denom"] = m.timeSig.denominator;
      QJsonArray notesArr;
      for (const Note& n : m.notes) {
        QJsonObject no;
        no["midi"] = n.pitch.midi;
        no["dur"] = durationTypeToInt(n.duration.type);
        no["dots"] = n.duration.dots;
        no["offset"] = n.offset;
        no["voice"] = n.voice;
        no["artic"] = static_cast<int>(n.articulation);
        if (n.ornament != Ornament::None) no["ornament"] = static_cast<int>(n.ornament);
        if (n.graceType != GraceType::None) no["graceType"] = static_cast<int>(n.graceType);
        if (n.tremolo != TremoloType::None) no["tremolo"] = static_cast<int>(n.tremolo);
        if (n.fermata) no["fermata"] = true;
        if (n.arpeggio) no["arpeggio"] = true;
        if (n.glissando) no["glissando"] = true;
        if (n.tupletNum != 0) { no["tupletNum"] = n.tupletNum; no["tupletDen"] = n.tupletDen; }
        notesArr.append(no);
      }
      QJsonArray restsArr;
      for (const Rest& r : m.rests) {
        QJsonObject ro;
        ro["dur"] = durationTypeToInt(r.duration.type);
        ro["dots"] = r.duration.dots;
        ro["offset"] = r.offset;
        ro["voice"] = r.voice;
        if (r.fermata) ro["fermata"] = true;
        restsArr.append(ro);
      }
      QJsonArray dynamicsArr;
      for (const Dynamic& d : m.dynamics) {
        QJsonObject do_;
        do_["offset"] = d.offset;
        do_["text"] = QString::fromStdString(d.text);
        dynamicsArr.append(do_);
      }
      QJsonArray tiesArr;
      for (const Tie& t : m.ties) {
        QJsonObject to;
        to["start"] = static_cast<int>(t.startNoteIdx);
        to["end"] = static_cast<int>(t.endNoteIdx);
        to["voice"] = t.voice;
        tiesArr.append(to);
      }
      QJsonArray slursArr;
      for (const Slur& sl : m.slurs) {
        QJsonObject so;
        so["start"] = static_cast<int>(sl.startNoteIdx);
        so["end"] = static_cast<int>(sl.endNoteIdx);
        so["voice"] = sl.voice;
        so["above"] = sl.above;
        slursArr.append(so);
      }
      QJsonArray hairpinsArr;
      for (const Hairpin& hp : m.hairpins) {
        QJsonObject ho;
        ho["startOffset"] = hp.startOffset;
        ho["endOffset"] = hp.endOffset;
        ho["type"] = (hp.type == HairpinType::Crescendo) ? "crescendo" : "decrescendo";
        hairpinsArr.append(ho);
      }
      QJsonArray ottavasArr;
      for (const Ottava& ot : m.ottavas) {
        QJsonObject oo;
        oo["startOffset"] = ot.startOffset;
        oo["endOffset"] = ot.endOffset;
        oo["semitones"] = ot.semitones;
        ottavasArr.append(oo);
      }
      QJsonArray breathArr;
      for (const BreathMark& bm : m.breathMarks) {
        QJsonObject bo;
        bo["offset"] = bm.offset;
        breathArr.append(bo);
      }
      mo["notes"] = notesArr;
      mo["rests"] = restsArr;
      mo["dynamics"] = dynamicsArr;
      mo["ties"] = tiesArr;
      mo["slurs"] = slursArr;
      mo["hairpins"] = hairpinsArr;
      mo["ottavas"] = ottavasArr;
      mo["breathMarks"] = breathArr;
      measuresArr.append(mo);
    }
    so["measures"] = measuresArr;
    stavesArr.append(so);
  }
  root["staves"] = stavesArr;

  return QJsonDocument(root);
}

bool scoreFromJson(const QJsonDocument& doc, Score& s) {
  if (!doc.isObject()) return false;
  QJsonObject root = doc.object();

  s.title = root["title"].toString("Sans titre").toStdString();
  s.composer = root["composer"].toString().toStdString();
  s.tempoBpm = root["tempoBpm"].toDouble(120.0);
  s.staves.clear();

  QJsonArray stavesArr = root["staves"].toArray();
  for (const QJsonValue& sv : stavesArr) {
    QJsonObject so = sv.toObject();
    Staff staff;
    staff.clef = clefFromString(so["clef"].toString("treble"));
    staff.keySig = so["keySig"].toInt(0);
    staff.keyMode = (so["keyMode"].toInt(0) == 1) ? KeyMode::Minor : KeyMode::Major;
    QJsonArray measuresArr = so["measures"].toArray();
    for (const QJsonValue& mv : measuresArr) {
      QJsonObject mo = mv.toObject();
      Measure m;
      m.timeSig.numerator = mo["num"].toInt(4);
      m.timeSig.denominator = mo["denom"].toInt(4);
      for (const QJsonValue& nv : mo["notes"].toArray()) {
        QJsonObject no = nv.toObject();
        Note n;
        n.pitch.midi = static_cast<std::int8_t>(no["midi"].toInt(60));
        n.duration.type = durationTypeFromInt(no["dur"].toInt(4));
        n.duration.dots = no["dots"].toInt(0);
        n.offset = no["offset"].toDouble(0);
        n.voice = no["voice"].toInt(0);
        int a = no["artic"].toInt(0);
        n.articulation = (a >= 0 && a <= 6) ? static_cast<Articulation>(a) : Articulation::None;
        n.ornament = static_cast<Ornament>(qBound(0, no["ornament"].toInt(0), 5));
        n.graceType = static_cast<GraceType>(qBound(0, no["graceType"].toInt(0), 2));
        n.tremolo = static_cast<TremoloType>(qBound(0, no["tremolo"].toInt(0), 3));
        n.fermata = no["fermata"].toBool(false);
        n.arpeggio = no["arpeggio"].toBool(false);
        n.glissando = no["glissando"].toBool(false);
        n.tupletNum = no["tupletNum"].toInt(0);
        n.tupletDen = no["tupletDen"].toInt(0);
        m.notes.push_back(n);
      }
      for (const QJsonValue& rv : mo["rests"].toArray()) {
        QJsonObject ro = rv.toObject();
        Rest r;
        r.duration.type = durationTypeFromInt(ro["dur"].toInt(4));
        r.duration.dots = ro["dots"].toInt(0);
        r.offset = ro["offset"].toDouble(0);
        r.voice = ro["voice"].toInt(0);
        r.fermata = ro["fermata"].toBool(false);
        m.rests.push_back(r);
      }
      for (const QJsonValue& dv : mo["dynamics"].toArray()) {
        QJsonObject do_ = dv.toObject();
        Dynamic d;
        d.offset = do_["offset"].toDouble(0);
        d.text = do_["text"].toString("f").toStdString();
        m.dynamics.push_back(d);
      }
      for (const QJsonValue& tv : mo["ties"].toArray()) {
        QJsonObject to = tv.toObject();
        Tie t;
        t.startNoteIdx = static_cast<size_t>(to["start"].toInt(0));
        t.endNoteIdx = static_cast<size_t>(to["end"].toInt(0));
        t.voice = to["voice"].toInt(0);
        m.ties.push_back(t);
      }
      for (const QJsonValue& sv : mo["slurs"].toArray()) {
        QJsonObject so = sv.toObject();
        Slur sl;
        sl.startNoteIdx = static_cast<size_t>(so["start"].toInt(0));
        sl.endNoteIdx = static_cast<size_t>(so["end"].toInt(0));
        sl.voice = so["voice"].toInt(0);
        sl.above = so["above"].toBool(true);
        m.slurs.push_back(sl);
      }
      for (const QJsonValue& hv : mo["hairpins"].toArray()) {
        QJsonObject ho = hv.toObject();
        Hairpin hp;
        hp.startOffset = ho["startOffset"].toDouble(0);
        hp.endOffset = ho["endOffset"].toDouble(0);
        hp.type = (ho["type"].toString("crescendo") == "decrescendo") ? HairpinType::Decrescendo : HairpinType::Crescendo;
        m.hairpins.push_back(hp);
      }
      for (const QJsonValue& ov : mo["ottavas"].toArray()) {
        QJsonObject oo = ov.toObject();
        Ottava ot;
        ot.startOffset = oo["startOffset"].toDouble(0);
        ot.endOffset = oo["endOffset"].toDouble(0);
        ot.semitones = oo["semitones"].toInt(0);
        m.ottavas.push_back(ot);
      }
      for (const QJsonValue& bv : mo["breathMarks"].toArray()) {
        QJsonObject bo = bv.toObject();
        BreathMark bm;
        bm.offset = bo["offset"].toDouble(0);
        m.breathMarks.push_back(bm);
      }
      m.sortElements();
      staff.measures.push_back(std::move(m));
    }
    s.staves.push_back(std::move(staff));
  }
  return true;
}

} // namespace score
