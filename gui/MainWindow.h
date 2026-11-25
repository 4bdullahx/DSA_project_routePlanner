// MainWindow.h - the Qt window. It only collects input and shows results;
// every calculation is done by the same core/ functions the console uses.
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include "../core/CityMap.h"
#include "../core/AVLTree.h"
#include "../core/NearbyGraph.h"
#include "../core/StopSelection.h"
#include "../core/RoutePlanner.h"

class QComboBox;
class QRadioButton;
class QListWidget;
class QListWidgetItem;
class QLineEdit;
class QDoubleSpinBox;
class QSpinBox;
class QSlider;
class QLabel;
class QPlainTextEdit;
class QTabWidget;
class MapWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const CityMap& map, QWidget* parent = nullptr);

private slots:
    void onPlaceItemChanged(QListWidgetItem* item);
    void onMapPlaceClicked(int placeId);
    void onFindPlace();
    void onUndo();
    void onClearStops();
    void onTripChanged();
    void onCategoryFilter();
    void onRadiusChanged(int value);
    void onPlan();
    void onBothWays();
    void onPlacesWithin();
    void onBfsHops();
    void onBenchmark();
    void onTraceDijkstra();
    void onTraceBacktracking();
    void onAbout();

private:
    const CityMap& map;
    AVLTree names;
    NearbyGraph zones;
    StopSelection selection;

    QComboBox* startBox = nullptr;
    QComboBox* endBox = nullptr;
    QRadioButton* roundTripRadio = nullptr;
    QRadioButton* oneWayRadio = nullptr;
    QComboBox* categoryBox = nullptr;
    QLineEdit* findEdit = nullptr;
    QListWidget* placeList = nullptr;
    QDoubleSpinBox* economySpin = nullptr;
    QDoubleSpinBox* priceSpin = nullptr;
    QDoubleSpinBox* speedSpin = nullptr;
    QSlider* radiusSlider = nullptr;
    QLabel* radiusLabel = nullptr;
    MapWidget* mapView = nullptr;
    QTabWidget* tabs = nullptr;
    QPlainTextEdit* resultsText = nullptr;
    QPlainTextEdit* zonesText = nullptr;
    QPlainTextEdit* exploreText = nullptr;
    QPlainTextEdit* benchmarkText = nullptr;
    QPlainTextEdit* traceText = nullptr;
    QComboBox* placeA = nullptr;
    QComboBox* placeB = nullptr;
    QDoubleSpinBox* withinSpin = nullptr;
    QSpinBox* kSpin = nullptr;

    QWidget* buildLeftPanel();
    QWidget* buildTripGroup();
    QWidget* buildStopsGroup();
    QWidget* buildFuelGroup();
    QWidget* buildTabs();
    QWidget* buildZonesTab();
    QWidget* buildExploreTab();
    QWidget* buildGraphTab();
    QWidget* buildBenchmarkTab();
    QWidget* buildTraceTab();
    QPlainTextEdit* makeTextBox();
    QComboBox* makePlaceCombo();

    void fillPlaceList();
    void setItemChecked(int placeId, bool checked);
    TripRequest buildTripRequest() const;   // copy the form into a TripRequest
    void refreshMap();
    void showZones();
    void showText(QPlainTextEdit* box, const QString& text);
};

#endif
