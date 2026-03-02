#include "score/editor/mainwindow.hpp"
#include "score/editor/scoreview.hpp"
#include "score/editor/score_json.hpp"
#include <QtWidgets/QApplication>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtCore/QSettings>
#include <QtGui/QUndoStack>
#include <QtGui/QPdfWriter>
#include <QtGui/QPageSize>
#include <QtGui/QPainter>
#include <QtGui/QImage>
#include <QtSvg/QSvgGenerator>
#include <QtGui/QKeySequence>
#include "score/core/types.hpp"
#include "score/core/note.hpp"
#include "score/audio/soundbank.hpp"
#include "score/audio/synth_engine.hpp"
#include "score/audio/playback_engine.hpp"
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QMenu>
#include <QtGui/QCursor>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>

namespace score {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  setWindowTitle(tr("Score Editor"));
  resize(1000, 600);

  scrollArea_ = new QScrollArea(this);
  scrollArea_->setWidgetResizable(false);
  scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  scrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  scrollArea_->setFrameShape(QFrame::NoFrame);
  scrollArea_->setBackgroundRole(QPalette::Base);

  scoreView_ = new ScoreView(this);
  scrollArea_->setWidget(scoreView_);

  undoStack_ = new QUndoStack(this);
  scoreView_->setUndoStack(undoStack_);

  setCentralWidget(scrollArea_);

  synth_ = new SynthEngine();
  QString bankPath = score::getBankPathForInstrument(score::InstrumentFamily::Default);
  if (!bankPath.isEmpty() && QFileInfo::exists(bankPath))
    synth_->loadSoundFont(bankPath);
  playback_ = new PlaybackEngine(synth_, this);
  connect(playback_, &PlaybackEngine::positionChanged, this, [this](double positionMs) {
    if (scoreView_) {
      scoreView_->setPlaybackPositionMs(positionMs);
      if (scrollArea_ && scoreView_->isPlaybackCursorVisible()) {
        const double cursorX = scoreView_->renderer().playbackPositionToDocumentX(positionMs);
        if (cursorX >= 0) {
          const double zoom = scoreView_->zoom();
          const int viewportW = scrollArea_->viewport()->width();
          const int scrollVal = scrollArea_->horizontalScrollBar()->value();
          const double cursorScreenX = cursorX * zoom - scrollVal;
          if (cursorScreenX > viewportW * 0.75)
            scrollArea_->horizontalScrollBar()->setValue(qBound(0, static_cast<int>(cursorX * zoom - viewportW * 0.25), scrollArea_->horizontalScrollBar()->maximum()));
          else if (cursorScreenX < viewportW * 0.2)
            scrollArea_->horizontalScrollBar()->setValue(qBound(0, static_cast<int>(cursorX * zoom - viewportW * 0.25), scrollArea_->horizontalScrollBar()->maximum()));
        }
      }
    }
  });

  setupMenu();
  setupToolbar();
  statusBar()->showMessage(tr("Prêt"));
  statusBar()->showMessage(tr("Clic: sélectionner/ajouter | Glisser: déplacer | 1-2-4-8: durée | Suppr: supprimer | Ctrl+Z/Y: annuler/rétablir"), 12000);

  onNewScore();
}

MainWindow::~MainWindow() {
  if (playback_) playback_->stop();
  delete synth_;
  synth_ = nullptr;
}

void MainWindow::setupMenu() {
  auto* fileMenu = menuBar()->addMenu(tr("&Fichier"));
  fileMenu->addAction(tr("&Nouvelle partition"), this, &MainWindow::onNewScore);
  fileMenu->addAction(tr("Charger partition d'&exemple"), this, &MainWindow::onLoadSampleScore);
  fileMenu->addAction(tr("&Ouvrir..."), this, &MainWindow::onOpen);
  fileMenu->addAction(tr("&Enregistrer..."), this, &MainWindow::onSave);
  fileMenu->addAction(tr("Exporter en &PDF..."), this, &MainWindow::onExportPdf);
  fileMenu->addAction(tr("Exporter en S&VG..."), this, &MainWindow::onExportSvg);
  fileMenu->addAction(tr("Exporter en P&NG..."), this, &MainWindow::onExportPng);
  fileMenu->addSeparator();
  fileMenu->addAction(tr("&Quitter"), qApp, &QApplication::quit);

  auto* editMenu = menuBar()->addMenu(tr("&Édition"));
  QAction* undoAct = undoStack_->createUndoAction(this, tr("Annuler"));
  undoAct->setShortcut(QKeySequence::Undo);
  editMenu->addAction(undoAct);
  QAction* redoAct = undoStack_->createRedoAction(this, tr("Rétablir"));
  redoAct->setShortcut(QKeySequence::Redo);
  editMenu->addAction(redoAct);
  editMenu->addSeparator();
  QAction* copyAct = editMenu->addAction(tr("&Copier"), this, [this]() {
    if (scoreView_) scoreView_->copySelection();
  });
  copyAct->setShortcut(QKeySequence::Copy);
  QAction* pasteAct = editMenu->addAction(tr("Col&ler"), this, [this]() {
    if (scoreView_) scoreView_->pasteFromClipboard();
  });
  pasteAct->setShortcut(QKeySequence::Paste);
  editMenu->addSeparator();
  QAction* deleteAct = editMenu->addAction(tr("Supprimer"), this, [this]() {
    if (scoreView_) scoreView_->deleteSelected();
  });
  deleteAct->setShortcut(QKeySequence::Delete);

  auto* partMenu = menuBar()->addMenu(tr("&Partition"));
  partMenu->addAction(tr("&Ajouter une mesure"), this, [this]() {
    if (!scoreView_ || !scoreView_->score()) return;
    TimeSignature ts{4, 4};
    if (!score_.staves.empty() && !score_.staves[0].measures.empty())
      ts = score_.staves[0].measures.back().timeSig;
    score_.appendMeasure(ts);
    scoreView_->update();
  });
  partMenu->addAction(tr("Supprimer la &dernière mesure"), this, [this]() {
    if (scoreView_ && scoreView_->score() && score_.measureCount() > 1) {
      score_.removeMeasureAt(score_.measureCount() - 1);
      scoreView_->update();
    }
  });
  auto* tsMenu = partMenu->addMenu(tr("&Chiffrage (nouvelle mesure)"));
  for (const auto& entry : { std::make_pair(2, 4), std::make_pair(3, 4), std::make_pair(4, 4), std::make_pair(2, 2),
                             std::make_pair(3, 8), std::make_pair(6, 8), std::make_pair(9, 8), std::make_pair(12, 8) }) {
    int num = entry.first, den = entry.second;
    tsMenu->addAction(QString("%1/%2").arg(num).arg(den), this, [this, num, den]() {
      if (scoreView_ && scoreView_->score()) {
        score_.appendMeasure(TimeSignature{num, den});
        scoreView_->update();
      }
    });
  }
  partMenu->addAction(tr("&Tempo..."), this, &MainWindow::onTempoDialog);
  auto* keyMenu = partMenu->addMenu(tr("&Tonalité"));
  auto* armureMenu = keyMenu->addMenu(tr("&Armure"));
  armureMenu->addAction(tr("Do / La m. (0)"), this, [this]() { setKeyAllStaves(0); });
  armureMenu->addAction(tr("Sol / Mi m. (1 dièse)"), this, [this]() { setKeyAllStaves(1); });
  armureMenu->addAction(tr("Ré / Si m. (2 dièses)"), this, [this]() { setKeyAllStaves(2); });
  armureMenu->addAction(tr("La / Fa# m. (3 dièses)"), this, [this]() { setKeyAllStaves(3); });
  armureMenu->addAction(tr("Mi / Do# m. (4 dièses)"), this, [this]() { setKeyAllStaves(4); });
  armureMenu->addAction(tr("Si / Sol# m. (5 dièses)"), this, [this]() { setKeyAllStaves(5); });
  armureMenu->addAction(tr("Fa# / Ré# m. (6 dièses)"), this, [this]() { setKeyAllStaves(6); });
  armureMenu->addAction(tr("Do# / La# m. (7 dièses)"), this, [this]() { setKeyAllStaves(7); });
  armureMenu->addSeparator();
  armureMenu->addAction(tr("Fa / Ré m. (1 bémol)"), this, [this]() { setKeyAllStaves(-1); });
  armureMenu->addAction(tr("Sib / Sol m. (2 bémols)"), this, [this]() { setKeyAllStaves(-2); });
  armureMenu->addAction(tr("Mib / Do m. (3 bémols)"), this, [this]() { setKeyAllStaves(-3); });
  armureMenu->addAction(tr("Lab / Fa m. (4 bémols)"), this, [this]() { setKeyAllStaves(-4); });
  armureMenu->addAction(tr("Réb / Sib m. (5 bémols)"), this, [this]() { setKeyAllStaves(-5); });
  armureMenu->addAction(tr("Solb / Mib m. (6 bémols)"), this, [this]() { setKeyAllStaves(-6); });
  armureMenu->addAction(tr("Dob / Lab m. (7 bémols)"), this, [this]() { setKeyAllStaves(-7); });
  auto* modeMenu = keyMenu->addMenu(tr("&Mode"));
  modeMenu->addAction(tr("Majeur"), this, [this]() { setKeyModeAllStaves(KeyMode::Major); });
  modeMenu->addAction(tr("Mineur"), this, [this]() { setKeyModeAllStaves(KeyMode::Minor); });
  keyMenu->addAction(tr("&Transposer..."), this, &MainWindow::onTransposeDialog);
  auto* dynMenu = partMenu->addMenu(tr("&Dynamique (début mesure 1)"));
  dynMenu->addAction(tr("p"), this, [this]() { if (scoreView_) scoreView_->addDynamic(0, 0, 0.0, "p"); });
  dynMenu->addAction(tr("f"), this, [this]() { if (scoreView_) scoreView_->addDynamic(0, 0, 0.0, "f"); });
  dynMenu->addAction(tr("mf"), this, [this]() { if (scoreView_) scoreView_->addDynamic(0, 0, 0.0, "mf"); });
  dynMenu->addAction(tr("mp"), this, [this]() { if (scoreView_) scoreView_->addDynamic(0, 0, 0.0, "mp"); });

  auto* notationMenu = menuBar()->addMenu(tr("No&tation"));
  auto* noteArticMenu = notationMenu->addMenu(tr("Articulation"));
  noteArticMenu->addAction(tr("Aucune"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteArticulation(Articulation::None);
  });
  noteArticMenu->addAction(tr("Staccato"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteArticulation(Articulation::Staccato);
  });
  noteArticMenu->addAction(tr("Staccatissimo"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteArticulation(Articulation::Staccatissimo);
  });
  noteArticMenu->addAction(tr("Tenuto"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteArticulation(Articulation::Tenuto);
  });
  noteArticMenu->addAction(tr("Accent"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteArticulation(Articulation::Accent);
  });
  noteArticMenu->addAction(tr("Marcato"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteArticulation(Articulation::Marcato);
  });
  noteArticMenu->addAction(tr("Portato"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteArticulation(Articulation::Portato);
  });
  auto* noteOrnMenu = notationMenu->addMenu(tr("Ornement"));
  noteOrnMenu->addAction(tr("Aucun"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteOrnament(Ornament::None);
  });
  noteOrnMenu->addAction(tr("Trille"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteOrnament(Ornament::Trill);
  });
  noteOrnMenu->addAction(tr("Mordant"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteOrnament(Ornament::Mordent);
  });
  noteOrnMenu->addAction(tr("Mordant renversé"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteOrnament(Ornament::InvertedMordent);
  });
  noteOrnMenu->addAction(tr("Gruppetto"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteOrnament(Ornament::Turn);
  });
  noteOrnMenu->addAction(tr("Gruppetto renversé"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteOrnament(Ornament::InvertedTurn);
  });
  auto* noteGraceMenu = notationMenu->addMenu(tr("Note de grâce"));
  noteGraceMenu->addAction(tr("Aucune"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteGraceType(GraceType::None);
  });
  noteGraceMenu->addAction(tr("Appoggiature"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteGraceType(GraceType::Appoggiatura);
  });
  noteGraceMenu->addAction(tr("Acciaccature"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteGraceType(GraceType::Acciaccatura);
  });
  auto* noteTremoloMenu = notationMenu->addMenu(tr("Trémolo"));
  noteTremoloMenu->addAction(tr("Aucun"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteTremolo(TremoloType::None);
  });
  noteTremoloMenu->addAction(tr("1 trait"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteTremolo(TremoloType::OneStroke);
  });
  noteTremoloMenu->addAction(tr("2 traits"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteTremolo(TremoloType::TwoStrokes);
  });
  noteTremoloMenu->addAction(tr("3 traits"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteTremolo(TremoloType::ThreeStrokes);
  });
  notationMenu->addSeparator();
  notationMenu->addAction(tr("Fermata"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteFermata(true);
  });
  notationMenu->addAction(tr("Arpège"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteArpeggio(true);
  });
  notationMenu->addAction(tr("Glissando"), this, [this]() {
    if (scoreView_ && scoreView_->hasSelection()) scoreView_->setSelectedNoteGlissando(true);
  });
  auto* crescMenu = partMenu->addMenu(tr("Nuance en ligne"));
  crescMenu->addAction(tr("Crescendo (mesure 1)"), this, [this]() {
    if (scoreView_ && scoreView_->score() && score_.staffCount() > 0 && score_.staves[0].measureCount() > 0) {
      double q = score_.staves[0].measures[0].quarterLength();
      scoreView_->addHairpin(0, 0, 0, q, true);
    }
  });
  crescMenu->addAction(tr("Decrescendo (mesure 1)"), this, [this]() {
    if (scoreView_ && scoreView_->score() && score_.staffCount() > 0 && score_.staves[0].measureCount() > 0) {
      double q = score_.staves[0].measures[0].quarterLength();
      scoreView_->addHairpin(0, 0, 0, q, false);
    }
  });
  auto* ottavaMenu = partMenu->addMenu(tr("&Ottava"));
  ottavaMenu->addAction(tr("8va (une octave au-dessus, mesure 1)"), this, [this]() {
    if (scoreView_ && scoreView_->score() && score_.staffCount() > 0 && score_.staves[0].measureCount() > 0) {
      double q = score_.staves[0].measures[0].quarterLength();
      scoreView_->addOttava(0, 0, 0, q, 12);
    }
  });
  ottavaMenu->addAction(tr("8vb (une octave en dessous, mesure 1)"), this, [this]() {
    if (scoreView_ && scoreView_->score() && score_.staffCount() > 0 && score_.staves[0].measureCount() > 0) {
      double q = score_.staves[0].measures[0].quarterLength();
      scoreView_->addOttava(0, 0, 0, q, -12);
    }
  });
  partMenu->addAction(tr("Reprise de souffle (début mesure 1)"), this, [this]() {
    if (scoreView_ && scoreView_->score() && score_.staffCount() > 0 && score_.staves[0].measureCount() > 0)
      scoreView_->addBreathMark(0, 0, 0.0);
  });
  auto* viewMenu = menuBar()->addMenu(tr("&Affichage"));
  viewMenu->addAction(tr("Zoom avant"), this, [this]() { if (scoreView_) scoreView_->zoomIn(); });
  viewMenu->addAction(tr("Zoom arrière"), this, [this]() { if (scoreView_) scoreView_->zoomOut(); });
  viewMenu->addAction(tr("Zoom 100%"), this, [this]() { if (scoreView_) scoreView_->zoomReset(); });
  viewMenu->addSeparator();
  viewMenu->addAction(tr("&Options..."), this, &MainWindow::onOptions);
  menuBar()->addMenu(tr("&Aide"));
}

void MainWindow::setupToolbar() {
  auto* bar = addToolBar(tr("Outils"));
  bar->setMovable(false);
  QAction* newAct = bar->addAction(tr("Nouveau"));
  connect(newAct, &QAction::triggered, this, &MainWindow::onNewScore);
  QAction* openAct = bar->addAction(tr("Ouvrir"));
  connect(openAct, &QAction::triggered, this, &MainWindow::onOpen);
  QAction* saveAct = bar->addAction(tr("Enregistrer"));
  connect(saveAct, &QAction::triggered, this, &MainWindow::onSave);
  bar->addSeparator();
  QAction* noteAct = bar->addAction(tr("Note"));
  connect(noteAct, &QAction::triggered, this, [this]() {
    if (scoreView_ && scoreView_->score() && scoreView_->score()->staffCount() > 0)
      scoreView_->insertNoteAt(0, 0, 0.0, 60);
  });
  QAction* restAct = bar->addAction(tr("Silence"));
  connect(restAct, &QAction::triggered, this, [this]() {
    if (scoreView_ && scoreView_->score() && scoreView_->score()->staffCount() > 0)
      scoreView_->insertRestAt(0, 0, 0.0, DurationType::Quarter);
  });
  QAction* deleteAct = bar->addAction(tr("Supprimer"));
  connect(deleteAct, &QAction::triggered, this, [this]() {
    if (scoreView_) scoreView_->deleteSelected();
  });
  bar->addSeparator();
  QAction* transposeAct = bar->addAction(tr("Transposer"));
  connect(transposeAct, &QAction::triggered, this, &MainWindow::onTransposeDialog);
  bar->addSeparator();
  QAction* playAct = bar->addAction(tr("Lecture"));
  connect(playAct, &QAction::triggered, this, &MainWindow::onPlay);
  QAction* stopAct = bar->addAction(tr("Stop"));
  connect(stopAct, &QAction::triggered, this, &MainWindow::onStop);
}

void MainWindow::buildSampleScore() {
  score_.title = "Exemple";
  score_.composer = "Score Editor";
  score_.tempoBpm = 120.0;

  Staff& treble = score_.addStaff(ClefType::Treble);
  Staff& bass = score_.addStaff(ClefType::Bass);

  TimeSignature ts;
  ts.numerator = 4;
  ts.denominator = 4;

  for (int i = 0; i < 4; ++i) {
    treble.addMeasure(ts);
    bass.addMeasure(ts);
  }

  // Mesure 1 : Do Mi Sol (accord) main droite, Do main gauche
  Measure& m0t = treble.measures[0];
  m0t.addNote(Note{ Pitch{64}, Duration{DurationType::Quarter}, 0.0, 0 }); // E4
  m0t.addNote(Note{ Pitch{67}, Duration{DurationType::Quarter}, 0.0, 0 }); // G4
  m0t.addNote(Note{ Pitch{72}, Duration{DurationType::Quarter}, 0.0, 0 }); // C5
  m0t.addNote(Note{ Pitch{76}, Duration{DurationType::Quarter}, 1.0, 0 });  // E5 à temps 1
  m0t.addNote(Note{ Pitch{79}, Duration{DurationType::Quarter}, 2.0, 0 }); // G5
  m0t.addNote(Note{ Pitch{72}, Duration{DurationType::Quarter}, 3.0, 0 }); // C5

  Measure& m0b = bass.measures[0];
  m0b.addNote(Note{ Pitch{48}, Duration{DurationType::Half}, 0.0, 0 });  // C3
  m0b.addNote(Note{ Pitch{55}, Duration{DurationType::Quarter}, 2.0, 0 }); // G3
  m0b.addNote(Note{ Pitch{60}, Duration{DurationType::Quarter}, 3.0, 0 }); // C4

  // Mesure 2 : gamme main droite, silences main gauche
  Measure& m1t = treble.measures[1];
  for (int i = 0; i < 8; ++i)
    m1t.addNote(Note{ Pitch{static_cast<std::int8_t>(60 + i)}, Duration{DurationType::Eighth}, i * 0.5, 0 });

  Measure& m1b = bass.measures[1];
  m1b.addRest(Rest{ Duration{DurationType::Whole}, 0.0, 0 });

  score_.staves[0].measures[0].sortElements();
  score_.staves[0].measures[1].sortElements();
  score_.staves[1].measures[0].sortElements();
  score_.staves[1].measures[1].sortElements();
}

void MainWindow::onNewScore() {
  score_ = Score();
  score_.title = tr("Sans titre").toStdString();
  score_.tempoBpm = static_cast<double>(QSettings().value("defaultTempo", 120).toInt());
  TimeSignature ts;
  ts.numerator = 4;
  ts.denominator = 4;
  Staff& staff = score_.addStaff(ClefType::Treble);
  for (int i = 0; i < 4; ++i)
    staff.addMeasure(ts);
  if (scoreView_) {
    scoreView_->setScore(&score_);
    scoreView_->clearPlaybackPosition();
  }
  syncPlaybackScore();
  statusBar()->showMessage(tr("Nouvelle partition"));
}

void MainWindow::onLoadSampleScore() {
  try {
    buildSampleScore();
    if (scoreView_) {
      scoreView_->setScore(&score_);
      scoreView_->clearPlaybackPosition();
    }
    syncPlaybackScore();
    statusBar()->showMessage(tr("Partition d'exemple chargée"));
  } catch (const std::bad_alloc&) {
    if (scoreView_) scoreView_->setScore(nullptr);
    QMessageBox::warning(this, tr("Mémoire"),
      tr("Impossible de charger la partition d'exemple (mémoire insuffisante)."));
  }
}

void MainWindow::onOpen() {
  QString path = QFileDialog::getOpenFileName(this, tr("Ouvrir une partition"),
                                              QString(), tr("Partition (*.json);;Tous (*)"));
  if (path.isEmpty()) return;
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    QMessageBox::warning(this, tr("Erreur"), tr("Impossible d'ouvrir le fichier."));
    return;
  }
  QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
  f.close();
  if (!scoreFromJson(doc, score_)) {
    QMessageBox::warning(this, tr("Erreur"), tr("Fichier partition invalide."));
    return;
  }
  scoreView_->setScore(&score_);
  scoreView_->clearPlaybackPosition();
  syncPlaybackScore();
  statusBar()->showMessage(tr("Ouvrir : %1").arg(path));
}

void MainWindow::onExportPdf() {
  if (!scoreView_ || !scoreView_->score()) return;
  QString path = QFileDialog::getSaveFileName(this, tr("Exporter en PDF"),
                                              QString(), tr("PDF (*.pdf);;Tous (*)"));
  if (path.isEmpty()) return;
  if (!path.endsWith(".pdf", Qt::CaseInsensitive)) path += ".pdf";
  QPdfWriter writer(path);
  QSizeF docSize = scoreView_->renderer().documentSize();
  writer.setPageSize(QPageSize(docSize, QPageSize::Point));
  writer.setPageMargins(QMarginsF(0, 0, 0, 0));
  QPainter painter(&writer);
  QRectF fullDoc(0, 0, docSize.width(), docSize.height());
  scoreView_->renderer().paint(painter, fullDoc, QPointF(0, 0));
  painter.end();
  statusBar()->showMessage(tr("Exporté : %1").arg(path));
}

void MainWindow::onExportSvg() {
  if (!scoreView_ || !scoreView_->score()) return;
  QString path = QFileDialog::getSaveFileName(this, tr("Exporter en SVG"),
                                              QString(), tr("SVG (*.svg);;Tous (*)"));
  if (path.isEmpty()) return;
  if (!path.endsWith(".svg", Qt::CaseInsensitive)) path += ".svg";
  QSvgGenerator gen;
  gen.setFileName(path);
  QSizeF docSize = scoreView_->renderer().documentSize();
  gen.setSize(QSize(static_cast<int>(docSize.width()), static_cast<int>(docSize.height())));
  gen.setViewBox(QRect(0, 0, static_cast<int>(docSize.width()), static_cast<int>(docSize.height())));
  QPainter painter(&gen);
  QRectF fullDoc(0, 0, docSize.width(), docSize.height());
  scoreView_->renderer().paint(painter, fullDoc, QPointF(0, 0));
  painter.end();
  statusBar()->showMessage(tr("Exporté : %1").arg(path));
}

void MainWindow::onExportPng() {
  if (!scoreView_ || !scoreView_->score()) return;
  QString path = QFileDialog::getSaveFileName(this, tr("Exporter en PNG"),
                                              QString(), tr("PNG (*.png);;Tous (*)"));
  if (path.isEmpty()) return;
  if (!path.endsWith(".png", Qt::CaseInsensitive)) path += ".png";
  QSizeF docSize = scoreView_->renderer().documentSize();
  int w = qMax(1, static_cast<int>(docSize.width()));
  int h = qMax(1, static_cast<int>(docSize.height()));
  QImage img(w, h, QImage::Format_ARGB32);
  img.fill(QColor(250, 248, 240));
  QPainter painter(&img);
  QRectF fullDoc(0, 0, docSize.width(), docSize.height());
  scoreView_->renderer().paint(painter, fullDoc, QPointF(0, 0));
  painter.end();
  if (!img.save(path)) {
    QMessageBox::warning(this, tr("Erreur"), tr("Impossible d'enregistrer l'image PNG."));
    return;
  }
  statusBar()->showMessage(tr("Exporté : %1").arg(path));
}

void MainWindow::onSave() {
  QString path = QFileDialog::getSaveFileName(this, tr("Enregistrer la partition"),
                                              QString(), tr("Partition (*.json);;Tous (*)"));
  if (path.isEmpty()) return;
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly)) {
    QMessageBox::warning(this, tr("Erreur"), tr("Impossible d'enregistrer le fichier."));
    return;
  }
  QJsonDocument doc = scoreToJson(score_);
  f.write(doc.toJson(QJsonDocument::Indented));
  f.close();
  statusBar()->showMessage(tr("Enregistré : %1").arg(path));
}

void MainWindow::onTempoDialog() {
  bool ok = false;
  int bpm = QInputDialog::getInt(this, tr("Tempo"), tr("Battements par minute (noire = 60 à 300) :"),
                                static_cast<int>(score_.tempoBpm), 60, 300, 5, &ok);
  if (ok) {
    score_.tempoBpm = static_cast<double>(bpm);
    if (scoreView_) scoreView_->update();
    statusBar()->showMessage(tr("Tempo : %1 BPM").arg(bpm));
  }
}

void MainWindow::setKeyAllStaves(int keySig) {
  if (!scoreView_ || !scoreView_->score()) return;
  for (int i = 0; i < scoreView_->score()->staffCount(); ++i)
    scoreView_->setStaffKeySignature(i, keySig);
  if (scoreView_) scoreView_->update();
}

void MainWindow::setKeyModeAllStaves(KeyMode mode) {
  if (!scoreView_ || !scoreView_->score()) return;
  for (int i = 0; i < scoreView_->score()->staffCount(); ++i)
    scoreView_->setStaffKeyMode(i, mode);
  if (scoreView_) scoreView_->update();
}

void MainWindow::onTransposeDialog() {
  if (!scoreView_ || !scoreView_->score()) return;
  bool ok = false;
  int semitones = QInputDialog::getInt(this, tr("Transposer"),
    tr("Demi-tons (-12 à +12) :"), 0, -12, 12, 1, &ok);
  if (!ok) return;
  score_.transpose(semitones);
  scoreView_->update();
  syncPlaybackScore();
  statusBar()->showMessage(tr("Partition transposée de %1 demi-ton(s).").arg(semitones));
}

void MainWindow::syncPlaybackScore() {
  if (playback_)
    playback_->setScore(scoreView_ && scoreView_->score() ? &score_ : nullptr);
}

void MainWindow::onPlay() {
  syncPlaybackScore();
  if (playback_)
    playback_->start();
}

void MainWindow::onStop() {
  if (playback_)
    playback_->stop();
}

void MainWindow::onOptions() {
  QSettings settings;
  QDialog dlg(this);
  dlg.setWindowTitle(tr("Options"));
  QVBoxLayout* mainLayout = new QVBoxLayout(&dlg);

  QFormLayout* form = new QFormLayout();
  QSpinBox* tempoSpin = new QSpinBox(&dlg);
  tempoSpin->setRange(40, 300);
  tempoSpin->setValue(settings.value("defaultTempo", 120).toInt());
  form->addRow(tr("Tempo par défaut (BPM) :"), tempoSpin);
  mainLayout->addLayout(form);

  // --- Banques sonores : ordre de préférence ---
  QGroupBox* bankGroup = new QGroupBox(tr("Banques sonores (SF2, SFZ, SF3, VST)"), &dlg);
  QVBoxLayout* bankLayout = new QVBoxLayout(bankGroup);
  QListWidget* orderList = new QListWidget(&dlg);
  const QList<SoundBankEntry> banks = getDefaultSoundBanks();
  QStringList order = score::getSoundBankPreferenceOrder();
  if (order.isEmpty())
    order = { QStringLiteral("sonuscore_orchestra"), QStringLiteral("sonuscore_sustained_chords"), QStringLiteral("fluidr3_gm") };
  for (const QString& id : order) {
    if (id.isEmpty()) continue;
    QString label;
    if (id.startsWith(QStringLiteral("custom:")))
      label = QFileInfo(id.mid(7).trimmed()).fileName();
    else {
      label = id;
      for (const SoundBankEntry& e : banks) {
        if (e.id == id) {
          label = e.defaultPath.isEmpty() ? e.displayName + tr(" (non installé)") : e.displayName;
          break;
        }
      }
    }
    orderList->addItem(label);
    orderList->item(orderList->count() - 1)->setData(Qt::UserRole, id);
  }
  QHBoxLayout* orderBtns = new QHBoxLayout();
  QPushButton* addBankBtn = new QPushButton(tr("Ajouter un fichier..."), &dlg);
  QPushButton* addDefaultBtn = new QPushButton(tr("Ajouter une banque par défaut"), &dlg);
  QPushButton* removeBankBtn = new QPushButton(tr("Retirer"), &dlg);
  QPushButton* upBtn = new QPushButton(tr("Monter"), &dlg);
  QPushButton* downBtn = new QPushButton(tr("Descendre"), &dlg);
  orderBtns->addWidget(addBankBtn);
  orderBtns->addWidget(addDefaultBtn);
  orderBtns->addWidget(removeBankBtn);
  orderBtns->addWidget(upBtn);
  orderBtns->addWidget(downBtn);
  bankLayout->addWidget(orderList);
  bankLayout->addLayout(orderBtns);

  connect(addDefaultBtn, &QPushButton::clicked, &dlg, [orderList, banks]() {
    QMenu menu(orderList);
    for (const SoundBankEntry& e : banks) {
      if (e.id == QLatin1String("custom")) continue;
      QString label = e.displayName;
      if (e.defaultPath.isEmpty()) label += tr(" (non installé)");
      menu.addAction(label, [orderList, e]() {
        orderList->addItem(e.defaultPath.isEmpty() ? e.displayName + tr(" (non installé)") : e.displayName);
        orderList->item(orderList->count() - 1)->setData(Qt::UserRole, e.id);
      });
    }
    menu.exec(QCursor::pos());
  });
  connect(addBankBtn, &QPushButton::clicked, &dlg, [&dlg, orderList, banks]() {
    QString path = QFileDialog::getOpenFileName(&dlg, tr("Ajouter une banque sonore"),
                                                QString(), score::allBankExtensionsFilter());
    if (path.isEmpty()) return;
    QString id = QStringLiteral("custom:%1").arg(path);
    orderList->addItem(QFileInfo(path).fileName());
    orderList->item(orderList->count() - 1)->setData(Qt::UserRole, id);
  });
  connect(removeBankBtn, &QPushButton::clicked, orderList, [orderList]() {
    int row = orderList->currentRow();
    if (row >= 0) delete orderList->takeItem(row);
  });
  connect(upBtn, &QPushButton::clicked, orderList, [orderList]() {
    int row = orderList->currentRow();
    if (row > 0) {
      QListWidgetItem* it = orderList->takeItem(row);
      orderList->insertItem(row - 1, it);
      orderList->setCurrentRow(row - 1);
    }
  });
  connect(downBtn, &QPushButton::clicked, orderList, [orderList]() {
    int row = orderList->currentRow();
    if (row >= 0 && row < orderList->count() - 1) {
      QListWidgetItem* it = orderList->takeItem(row);
      orderList->insertItem(row + 1, it);
      orderList->setCurrentRow(row + 1);
    }
  });
  mainLayout->addWidget(bankGroup);

  // --- Par instrument (choix implicite) ---
  QGroupBox* instrumentGroup = new QGroupBox(tr("Banque par défaut par instrument"), &dlg);
  QFormLayout* instForm = new QFormLayout(instrumentGroup);
  auto makeInstrumentCombo = [&banks](const QString& currentOverride) {
    QComboBox* c = new QComboBox();
    c->addItem(tr("(Automatique selon l'ordre ci-dessus)"), QString());
    for (const SoundBankEntry& e : banks) {
      if (e.id == QLatin1String("custom")) continue;
      QString label = e.displayName;
      if (e.defaultPath.isEmpty()) label += tr(" (non installé)");
      c->addItem(label, e.id);
    }
    int idx = c->findData(currentOverride);
    if (idx >= 0) c->setCurrentIndex(idx);
    return c;
  };
  QComboBox* violinCombo = makeInstrumentCombo(score::getSoundBankOverride(score::InstrumentFamily::Violin));
  QComboBox* orchestralCombo = makeInstrumentCombo(score::getSoundBankOverride(score::InstrumentFamily::Orchestral));
  QComboBox* pianoCombo = makeInstrumentCombo(score::getSoundBankOverride(score::InstrumentFamily::Piano));
  QComboBox* defaultCombo = makeInstrumentCombo(score::getSoundBankOverride(score::InstrumentFamily::Default));
  instForm->addRow(tr("Violon (sustained) :"), violinCombo);
  instForm->addRow(tr("Orchestre :"), orchestralCombo);
  instForm->addRow(tr("Piano / autre :"), pianoCombo);
  instForm->addRow(tr("Défaut :"), defaultCombo);
  mainLayout->addWidget(instrumentGroup);

  QLineEdit* customPathEdit = new QLineEdit(&dlg);
  customPathEdit->setPlaceholderText(tr("Chemin personnalisé .sf2, .sfz, .sf3, VST..."));
  customPathEdit->setReadOnly(true);
  customPathEdit->setText(settings.value("soundBankCustomPath").toString());
  QPushButton* browseBtn = new QPushButton(tr("Parcourir..."), &dlg);
  connect(browseBtn, &QPushButton::clicked, &dlg, [&dlg, customPathEdit]() {
    QString path = QFileDialog::getOpenFileName(&dlg, tr("Choisir une banque sonore"),
                                                customPathEdit->text(), score::allBankExtensionsFilter());
    if (!path.isEmpty()) customPathEdit->setText(path);
  });
  QWidget* customRow = new QWidget(&dlg);
  QHBoxLayout* customLayout = new QHBoxLayout(customRow);
  customLayout->setContentsMargins(0, 0, 0, 0);
  customLayout->addWidget(customPathEdit);
  customLayout->addWidget(browseBtn);
  QFormLayout* customForm = new QFormLayout();
  customForm->addRow(tr("Fichier personnalisé :"), customRow);
  mainLayout->addLayout(customForm);

  QDialogButtonBox* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  mainLayout->addWidget(btns);
  connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

  if (dlg.exec() == QDialog::Accepted) {
    settings.setValue("defaultTempo", tempoSpin->value());
    QStringList newOrder;
    for (int i = 0; i < orderList->count(); ++i)
      newOrder << orderList->item(i)->data(Qt::UserRole).toString();
    score::setSoundBankPreferenceOrder(newOrder);
    score::setSoundBankOverride(score::InstrumentFamily::Violin, violinCombo->currentData().toString());
    score::setSoundBankOverride(score::InstrumentFamily::Orchestral, orchestralCombo->currentData().toString());
    score::setSoundBankOverride(score::InstrumentFamily::Piano, pianoCombo->currentData().toString());
    score::setSoundBankOverride(score::InstrumentFamily::Default, defaultCombo->currentData().toString());
    QString cp = customPathEdit->text().trimmed();
    if (!cp.isEmpty()) settings.setValue("soundBankCustomPath", cp);
    statusBar()->showMessage(tr("Options enregistrées"));
  }
}

} // namespace score
