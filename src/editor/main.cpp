#include "score/editor/mainwindow.hpp"
#include <QtWidgets/QApplication>
#include <QtCore/QDir>
#include <iostream>
#include <new>
#include <cstdlib>

int main(int argc, char* argv[]) {
  try {
    QApplication app(argc, argv);
    app.setApplicationName("Score Editor");
    app.setApplicationVersion("0.1.0");
    app.setOrganizationName("ScoreEditor");

    score::MainWindow w;
    w.show();
    return app.exec();
  } catch (const std::bad_alloc& e) {
    std::cerr << "Erreur mémoire au démarrage (std::bad_alloc).\n"
              << "Vérifiez que DISPLAY est défini (export DISPLAY=:0) et que la mémoire est suffisante.\n";
    return 1;
  }
}
