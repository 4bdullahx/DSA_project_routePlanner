// main.cpp (GUI) - find and load the map, then open the main window.
#include <QApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <sstream>
#include "../core/CityMap.h"
#include "MainWindow.h"

// Look next to the .exe first, then the usual places; finally ask the user.
static std::string locateMap() {
    QString besideExe = QCoreApplication::applicationDirPath() + "/data/lahore_map.txt";
    std::string path = findMapFile(besideExe.toLocal8Bit().constData());
    if (!path.empty()) return path;
    QString chosen = QFileDialog::getOpenFileName(nullptr, "Find lahore_map.txt", QString(), "Map file (*.txt)");
    return chosen.toLocal8Bit().constData();
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    std::string path = locateMap();
    CityMap map;
    std::ostringstream log;
    if (path.empty() || !map.loadFromFile(path.c_str(), log)) {
        QMessageBox::critical(nullptr, "Lahore City Route Planner",
                              "Could not load the map file.\n\n" + QString::fromStdString(log.str()));
        return 1;
    }
    MainWindow window(map);
    window.show();
    return app.exec();
}
