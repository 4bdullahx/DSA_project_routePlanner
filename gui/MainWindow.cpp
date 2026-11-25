// MainWindow.cpp - builds the widgets and forwards every request to core/.
// Core functions write text to a std::ostream; here we pass a std::ostringstream
// and show the text, so the GUI and the console print exactly the same results.
#include "MainWindow.h"
#include "MapWidget.h"
#include <sstream>
#include <QComboBox>
#include <QRadioButton>
#include <QListWidget>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QSlider>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTabWidget>
#include <QPushButton>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QSplitter>
#include <QScrollArea>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QFontDatabase>
#include "../core/Dijkstra.h"
#include "../core/Report.h"
#include "../core/Benchmark.h"

MainWindow::MainWindow(const CityMap& cityMap, QWidget* parent) : QMainWindow(parent), map(cityMap) {
    for (int i = 0; i < map.placeCount(); i++) names.insert(map.nameOf(i), i);
    zones.build(map, DEFAULT_RADIUS_KM);

    mapView = new MapWidget;
    mapView->setCityMap(&map);
    mapView->setNearbyGraph(&zones);
    connect(mapView, &MapWidget::placeClicked, this, &MainWindow::onMapPlaceClicked);

    QSplitter* splitter = new QSplitter(Qt::Horizontal);
    splitter->addWidget(buildLeftPanel());
    splitter->addWidget(mapView);
    splitter->addWidget(buildTabs());
    splitter->setStretchFactor(1, 3);
    splitter->setStretchFactor(2, 2);
    splitter->setSizes({300, 640, 560});
    setCentralWidget(splitter);

    QMenu* help = menuBar()->addMenu("&Help");
    help->addAction("&About", this, &MainWindow::onAbout);
    setWindowTitle("Lahore City Route Planner");
    resize(1500, 860);
    std::ostringstream loaded;
    loaded << map.placeCount() << " places, " << map.directedEdgeCount() << " directed distances loaded";
    statusBar()->showMessage(QString::fromStdString(loaded.str()));
    showZones();
    tabs->setCurrentIndex(0);
    onTripChanged();
}

// ---------- building the widgets ----------

QWidget* MainWindow::buildLeftPanel() {
    QWidget* panel = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->addWidget(buildTripGroup());
    layout->addWidget(buildStopsGroup(), 1);
    layout->addWidget(buildFuelGroup());
    QPushButton* plan = new QPushButton("Plan route");
    plan->setMinimumHeight(34);
    QFont f = plan->font();
    f.setBold(true);
    plan->setFont(f);
    connect(plan, &QPushButton::clicked, this, &MainWindow::onPlan);
    layout->addWidget(plan);
    QScrollArea* scroll = new QScrollArea;
    scroll->setWidget(panel);
    scroll->setWidgetResizable(true);
    scroll->setMinimumWidth(290);
    return scroll;
}

// Start, end and trip type.
QWidget* MainWindow::buildTripGroup() {
    QGroupBox* box = new QGroupBox("Trip");
    QFormLayout* form = new QFormLayout(box);
    startBox = makePlaceCombo();
    endBox = makePlaceCombo();
    startBox->setCurrentIndex(map.indexOf("Lahore Fort"));
    endBox->setCurrentIndex(map.indexOf("Allama Iqbal Airport"));
    roundTripRadio = new QRadioButton("Round trip");
    oneWayRadio = new QRadioButton("One-way");
    roundTripRadio->setChecked(true);
    QHBoxLayout* radios = new QHBoxLayout;
    radios->addWidget(roundTripRadio);
    radios->addWidget(oneWayRadio);
    form->addRow("Start:", startBox);
    form->addRow("", radios);
    form->addRow("End:", endBox);
    connect(startBox, &QComboBox::currentIndexChanged, this, &MainWindow::onTripChanged);
    connect(endBox, &QComboBox::currentIndexChanged, this, &MainWindow::onTripChanged);
    connect(roundTripRadio, &QRadioButton::toggled, this, &MainWindow::onTripChanged);
    return box;
}

// Category filter, name search, checkable place list, undo/clear.
QWidget* MainWindow::buildStopsGroup() {
    QGroupBox* box = new QGroupBox("Places to visit (max 8)");
    QVBoxLayout* layout = new QVBoxLayout(box);
    categoryBox = new QComboBox;
    categoryBox->addItem("All categories", -1);
    for (int c = 0; c < CATEGORY_COUNT; c++) categoryBox->addItem(categoryName(c), c);
    connect(categoryBox, &QComboBox::currentIndexChanged, this, &MainWindow::onCategoryFilter);
    findEdit = new QLineEdit;
    findEdit->setPlaceholderText("Type a name, press Enter to add");
    connect(findEdit, &QLineEdit::returnPressed, this, &MainWindow::onFindPlace);
    placeList = new QListWidget;
    fillPlaceList();
    connect(placeList, &QListWidget::itemChanged, this, &MainWindow::onPlaceItemChanged);
    QPushButton* undo = new QPushButton("Undo last stop");
    QPushButton* clear = new QPushButton("Clear");
    connect(undo, &QPushButton::clicked, this, &MainWindow::onUndo);
    connect(clear, &QPushButton::clicked, this, &MainWindow::onClearStops);
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(undo);
    buttons->addWidget(clear);
    layout->addWidget(categoryBox);
    layout->addWidget(findEdit);
    layout->addWidget(placeList, 1);
    layout->addLayout(buttons);
    return box;
}

// Fuel numbers and the zone radius slider.
QWidget* MainWindow::buildFuelGroup() {
    QGroupBox* box = new QGroupBox("Fuel and zones");
    QFormLayout* form = new QFormLayout(box);
    FuelSettings defaults;
    economySpin = new QDoubleSpinBox;
    economySpin->setRange(0.0, 50.0);
    economySpin->setValue(defaults.kmPerLitre);
    economySpin->setSuffix(" km/l");
    priceSpin = new QDoubleSpinBox;
    priceSpin->setRange(0.0, 2000.0);
    priceSpin->setValue(defaults.pricePerLitre);
    priceSpin->setPrefix("Rs ");
    priceSpin->setToolTip("Replace with today's petrol price");
    speedSpin = new QDoubleSpinBox;
    speedSpin->setRange(0.0, 120.0);
    speedSpin->setValue(defaults.averageSpeedKmh);
    speedSpin->setSuffix(" km/h");
    radiusSlider = new QSlider(Qt::Horizontal);
    radiusSlider->setRange(10, 50);   // tenths of a km: 1.0 .. 5.0
    radiusSlider->setValue((int)(DEFAULT_RADIUS_KM * 10));
    radiusLabel = new QLabel;
    connect(radiusSlider, &QSlider::valueChanged, this, &MainWindow::onRadiusChanged);
    form->addRow("Fuel economy:", economySpin);
    form->addRow("Petrol price:", priceSpin);
    form->addRow("Average speed:", speedSpin);
    form->addRow(radiusLabel, radiusSlider);
    onRadiusChanged(radiusSlider->value());
    return box;
}

QWidget* MainWindow::buildTabs() {
    tabs = new QTabWidget;
    resultsText = makeTextBox();
    resultsText->setPlainText("Choose a start place and some places to visit, then press 'Plan route'.\n"
                              "Click dots on the map to add or remove places.");
    tabs->addTab(resultsText, "Results");
    tabs->addTab(buildZonesTab(), "Zones");
    tabs->addTab(buildExploreTab(), "Explore");
    tabs->addTab(buildGraphTab(), "Graph");
    tabs->addTab(buildBenchmarkTab(), "Sorting benchmark");
    tabs->addTab(buildTraceTab(), "Algorithm trace");
    return tabs;
}

// Zones list plus a BFS "nearby hops" query.
QWidget* MainWindow::buildZonesTab() {
    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    QHBoxLayout* row = new QHBoxLayout;
    QComboBox* from = makePlaceCombo();
    QComboBox* to = makePlaceCombo();
    from->setObjectName("bfsFrom");
    to->setObjectName("bfsTo");
    QPushButton* hops = new QPushButton("Nearby hops (BFS)");
    connect(hops, &QPushButton::clicked, this, &MainWindow::onBfsHops);
    row->addWidget(from);
    row->addWidget(to);
    row->addWidget(hops);
    zonesText = makeTextBox();
    layout->addLayout(row);
    layout->addWidget(zonesText);
    return tab;
}

// Both directions between two places; places within X km; k nearest.
QWidget* MainWindow::buildExploreTab() {
    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    QHBoxLayout* row1 = new QHBoxLayout;
    placeA = makePlaceCombo();
    placeB = makePlaceCombo();
    placeA->setCurrentIndex(map.indexOf("Delhi Gate"));
    placeB->setCurrentIndex(map.indexOf("Food Street"));
    QPushButton* both = new QPushButton("Shortest drive, both directions");
    connect(both, &QPushButton::clicked, this, &MainWindow::onBothWays);
    row1->addWidget(placeA);
    row1->addWidget(placeB);
    row1->addWidget(both);
    QHBoxLayout* row2 = new QHBoxLayout;
    withinSpin = new QDoubleSpinBox;
    withinSpin->setRange(0.0, 30.0);
    withinSpin->setValue(5.0);
    withinSpin->setSuffix(" km");
    kSpin = new QSpinBox;
    kSpin->setRange(1, 19);
    kSpin->setValue(3);
    kSpin->setPrefix("k = ");
    QPushButton* within = new QPushButton("Places near the start place");
    connect(within, &QPushButton::clicked, this, &MainWindow::onPlacesWithin);
    row2->addWidget(new QLabel("Within"));
    row2->addWidget(withinSpin);
    row2->addWidget(kSpin);
    row2->addWidget(within);
    exploreText = makeTextBox();
    layout->addLayout(row1);
    layout->addLayout(row2);
    layout->addWidget(exploreText);
    return tab;
}

// Map facts, adjacency matrix, adjacency list and memory comparison (filled once).
QWidget* MainWindow::buildGraphTab() {
    QPlainTextEdit* text = makeTextBox();
    std::ostringstream out;
    printMapSummary(out, map);
    out << "\n";
    map.printMemoryComparison(out);
    out << "\n";
    map.printMatrix(out);
    out << "\n";
    map.printAdjacencyList(out);
    out << "\n";
    printAlphabetical(out, map, names);
    text->setPlainText(QString::fromStdString(out.str()));
    return text;
}

QWidget* MainWindow::buildBenchmarkTab() {
    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    QPushButton* run = new QPushButton("Run benchmark (100 / 1,000 / 5,000 values)");
    connect(run, &QPushButton::clicked, this, &MainWindow::onBenchmark);
    benchmarkText = makeTextBox();
    layout->addWidget(run);
    layout->addWidget(benchmarkText);
    return tab;
}

QWidget* MainWindow::buildTraceTab() {
    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    QHBoxLayout* row = new QHBoxLayout;
    QPushButton* dijkstra = new QPushButton("Trace Dijkstra from the start place");
    QPushButton* backtrack = new QPushButton("Trace backtracking (up to 4 stops)");
    connect(dijkstra, &QPushButton::clicked, this, &MainWindow::onTraceDijkstra);
    connect(backtrack, &QPushButton::clicked, this, &MainWindow::onTraceBacktracking);
    row->addWidget(dijkstra);
    row->addWidget(backtrack);
    traceText = makeTextBox();
    layout->addLayout(row);
    layout->addWidget(traceText);
    return tab;
}

// Read-only monospace text box (so the core's aligned columns line up).
QPlainTextEdit* MainWindow::makeTextBox() {
    QPlainTextEdit* box = new QPlainTextEdit;
    box->setReadOnly(true);
    box->setLineWrapMode(QPlainTextEdit::NoWrap);
    box->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    return box;
}

// Combo box listing all places; item index = place id.
QComboBox* MainWindow::makePlaceCombo() {
    QComboBox* box = new QComboBox;
    for (int i = 0; i < map.placeCount(); i++) box->addItem(QString::fromStdString(map.nameOf(i)));
    return box;
}

// One checkable row per place; the row's data is the place id.
void MainWindow::fillPlaceList() {
    for (int i = 0; i < map.placeCount(); i++) {
        QString text = QString::fromStdString(map.nameOf(i)) + "  (" + categoryName(map.place(i).category) + ")";
        QListWidgetItem* item = new QListWidgetItem(text, placeList);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
        item->setData(Qt::UserRole, i);
    }
}

// ---------- reacting to input ----------

// Change a row's tick without triggering onPlaceItemChanged.
void MainWindow::setItemChecked(int placeId, bool checked) {
    placeList->blockSignals(true);
    placeList->item(placeId)->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    placeList->blockSignals(false);
}

// A tick in the list adds/removes the stop (the order of ticking = "order as typed").
void MainWindow::onPlaceItemChanged(QListWidgetItem* item) {
    int id = item->data(Qt::UserRole).toInt();
    if (item->checkState() == Qt::Checked) selection.add(id);
    else selection.remove(id);
    refreshMap();
}

// Clicking a dot toggles the same tick box.
void MainWindow::onMapPlaceClicked(int placeId) {
    bool nowChosen = selection.toggle(placeId);
    setItemChecked(placeId, nowChosen);
    refreshMap();
}

// Look the typed name up in the AVL tree (or by partial name) and add it.
void MainWindow::onFindPlace() {
    std::string text = findEdit->text().toStdString();
    int id = names.find(text);
    if (id == -1) id = map.findPartial(text);
    if (id == -1) {
        statusBar()->showMessage("No single place matches '" + findEdit->text() + "'", 4000);
        return;
    }
    if (selection.add(id)) setItemChecked(id, true);
    findEdit->clear();
    statusBar()->showMessage("Added " + QString::fromStdString(map.nameOf(id)), 3000);
    refreshMap();
}

// Undo pops the stop stack inside StopSelection.
void MainWindow::onUndo() {
    int id = selection.undoLast();
    if (id == -1) {
        statusBar()->showMessage("Nothing to undo", 3000);
        return;
    }
    setItemChecked(id, false);
    statusBar()->showMessage("Removed " + QString::fromStdString(map.nameOf(id)), 3000);
    refreshMap();
}

void MainWindow::onClearStops() {
    for (int i = 0; i < selection.stops().size(); i++) setItemChecked(selection.stops().get(i), false);
    selection.clear();
    refreshMap();
}

// Start/end/trip type changed: the end box is only used for one-way trips.
void MainWindow::onTripChanged() {
    endBox->setEnabled(oneWayRadio->isChecked());
    refreshMap();
}

// Hide rows that are not in the chosen category (ticks are kept).
void MainWindow::onCategoryFilter() {
    int category = categoryBox->currentData().toInt();
    for (int i = 0; i < placeList->count(); i++) {
        QListWidgetItem* item = placeList->item(i);
        int id = item->data(Qt::UserRole).toInt();
        item->setHidden(category != -1 && map.place(id).category != category);
    }
}

// Slider value is in tenths of a km; rebuild the nearby graph in core.
void MainWindow::onRadiusChanged(int value) {
    double km = value / 10.0;
    radiusLabel->setText(QString("Zone radius %1 km:").arg(km, 0, 'f', 1));
    zones.build(map, km);
    if (mapView) mapView->setNearbyGraph(&zones);
    if (zonesText) showZones();
}

// Any input change makes the old route out of date.
void MainWindow::refreshMap() {
    mapView->setTrip(startBox->currentIndex(), oneWayRadio->isChecked() ? endBox->currentIndex() : -1,
                     selection.stops());
    mapView->clearRoute();
}

void MainWindow::showZones() {
    std::ostringstream out;
    printZones(out, map, zones);
    DynArray<MstEdge> tree;
    double total = zones.primMST(tree);
    out.precision(1);
    out << "\nPrim minimum spanning forest on the nearby graph (symmetrised weights; extra analysis\n"
        << "only - MST does not apply to the directed driving graph): " << tree.size() << " links, " << total << " km\n";
    for (int i = 0; i < tree.size(); i++) {
        out << "  " << map.nameOf(tree.get(i).from) << " - " << map.nameOf(tree.get(i).to) << "  " << tree.get(i).km << " km\n";
    }
    showText(zonesText, QString::fromStdString(out.str()));
}

// Put text in a box and bring its tab to the front.
void MainWindow::showText(QPlainTextEdit* box, const QString& text) {
    box->setPlainText(text);
    QWidget* page = box;
    while (page != nullptr && tabs->indexOf(page) == -1) page = page->parentWidget();
    if (page != nullptr) tabs->setCurrentWidget(page);
}

// Copy the form into a TripRequest (validation happens in core).
TripRequest MainWindow::buildTripRequest() const {
    TripRequest trip;
    trip.start = startBox->currentIndex();
    trip.roundTrip = roundTripRadio->isChecked();
    trip.end = trip.roundTrip ? -1 : endBox->currentIndex();
    trip.stops = selection.stops();
    trip.fuel.kmPerLitre = economySpin->value();
    trip.fuel.pricePerLitre = priceSpin->value();
    trip.fuel.averageSpeedKmh = speedSpin->value();
    return trip;
}

// Validate and plan in core, show the text report and draw the exact route.
void MainWindow::onPlan() {
    TripRequest trip = buildTripRequest();
    RoutePlanner planner(map);
    std::ostringstream out;
    if (!planner.prepare(trip, out)) {
        showText(resultsText, "Cannot plan this trip:\n\n" + QString::fromStdString(out.str()));
        mapView->clearRoute();
        return;
    }
    planner.printStopTable(out);
    out << "\n";
    printFullPlan(out, map, planner, zones);
    showText(resultsText, QString::fromStdString(out.str()));
    mapView->setRoute(planner.solveExact());
}

void MainWindow::onBothWays() {
    std::ostringstream out;
    printBothDirections(out, map, placeA->currentIndex(), placeB->currentIndex());
    showText(exploreText, QString::fromStdString(out.str()));
}

void MainWindow::onPlacesWithin() {
    std::ostringstream out;
    printPlacesWithin(out, map, startBox->currentIndex(), withinSpin->value());
    out << "\n";
    printKNearest(out, map, startBox->currentIndex(), kSpin->value());
    showText(exploreText, QString::fromStdString(out.str()));
}

void MainWindow::onBfsHops() {
    int from = findChild<QComboBox*>("bfsFrom")->currentIndex();
    int to = findChild<QComboBox*>("bfsTo")->currentIndex();
    std::ostringstream out;
    out << "BFS on the nearby graph (R = " << zones.radius() << " km), queue trace:\n";
    DynArray<int> path;
    int hops = zones.bfsHops(from, to, path, &out);
    if (hops == -1) {
        out << "Not connected: " << map.nameOf(from) << " and " << map.nameOf(to) << " are in different zones.\n";
    } else {
        out << hops << " nearby hops:";
        for (int i = 0; i < path.size(); i++) out << (i ? " -> " : " ") << map.nameOf(path.get(i));
        out << "\n";
    }
    out << "\n";
    printZones(out, map, zones);
    showText(zonesText, QString::fromStdString(out.str()));
}

void MainWindow::onBenchmark() {
    int sizes[] = {100, 1000, 5000};
    DynArray<BenchmarkRow> rows;
    runBenchmark(sizes, 3, rows);
    std::ostringstream out;
    out << "Hand-written sorts on random arrays (times in milliseconds):\n\n";
    printBenchmark(out, rows);
    showText(benchmarkText, QString::fromStdString(out.str()));
}

void MainWindow::onTraceDijkstra() {
    std::ostringstream out;
    out.setf(std::ios::fixed);
    out.precision(1);
    out << "Place numbers:\n";
    printPlaceList(out, map);
    out << "\n";
    ShortestPaths sp(map);
    sp.run(startBox->currentIndex(), &out);
    showText(traceText, QString::fromStdString(out.str()));
}

void MainWindow::onTraceBacktracking() {
    TripRequest trip = buildTripRequest();
    std::ostringstream out;
    if (trip.stops.size() > MAX_TRACE_STOPS) {
        out << "Trace mode shows the recursion tree for at most " << MAX_TRACE_STOPS
            << " stops. Untick some places (you have " << trip.stops.size() << ").\n";
        showText(traceText, QString::fromStdString(out.str()));
        return;
    }
    RoutePlanner planner(map);
    if (planner.prepare(trip, out)) {
        planner.printStopTable(out);
        out << "\nRecursion tree (each line = one choice; PRUNED = already longer than the best):\n";
        RouteResult exact = planner.solveExact(&out);
        out << "\n";
        printRoute(out, map, exact);
    }
    showText(traceText, QString::fromStdString(out.str()));
}

void MainWindow::onAbout() {
    QMessageBox::about(this, "About Lahore City Route Planner",
        "<b>Lahore City Route Planner</b><br>CS2003 Data Structures &amp; Algorithms capstone.<br><br>"
        "Map data &copy; <a href='https://www.openstreetmap.org/copyright'>OpenStreetMap contributors</a>, "
        "licensed under the ODbL.<br>Driving distances computed with the OSRM routing engine "
        "(router.project-osrm.org, car profile).<br><br>"
        "OSRM gives the fastest route (not always the shortest) and has no live traffic. "
        "Place coordinates are approximate and only used to draw this map.");
}
