// MapWidget.cpp - QPainter drawing of places, nearby links, zones and the chosen route.
#include "MapWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QToolTip>
#include <QtMath>

// Space around the drawn places (more on the right for the name labels, top for the hint line).
static const double MARGIN_LEFT = 30.0;
static const double MARGIN_RIGHT = 150.0;
static const double MARGIN_TOP = 45.0;
static const double MARGIN_BOTTOM = 30.0;

// One colour per category (same order as the Category enum).
QColor categoryColour(int category) {
    static const QColor colours[CATEGORY_COUNT] = {
        QColor(140, 86, 75),   // heritage
        QColor(255, 127, 14),  // food
        QColor(148, 103, 189), // shopping
        QColor(31, 119, 180),  // mall
        QColor(44, 160, 44),   // landmark
        QColor(23, 190, 207)   // transport
    };
    if (category < 0 || category >= CATEGORY_COUNT) return Qt::black;
    return colours[category];
}

// Light halo colour for a zone number.
static QColor zoneColour(int zone) {
    static const QColor colours[] = {
        QColor(255, 205, 210), QColor(200, 230, 201), QColor(187, 222, 251), QColor(255, 236, 179),
        QColor(225, 190, 231), QColor(178, 235, 242), QColor(255, 224, 178), QColor(220, 237, 200),
        QColor(197, 202, 233), QColor(248, 187, 208)
    };
    return colours[zone % 10];
}

MapWidget::MapWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumSize(420, 380);
    for (int i = 0; i < EXPECTED_PLACES; i++) {
        zoneOf[i] = -1;
        zoneSize[i] = 0;
    }
}

void MapWidget::setCityMap(const CityMap* map) {
    cityMap = map;
    update();
}

void MapWidget::setNearbyGraph(const NearbyGraph* graph) {
    nearby = graph;
    updateZones();
    update();
}

void MapWidget::setTrip(int start, int end, const DynArray<int>& chosen) {
    startId = start;
    endId = end;
    stops = chosen;
    update();
}

void MapWidget::setRoute(const RouteResult& result) {
    route = result;
    hasRoute = result.valid;
    update();
}

void MapWidget::clearRoute() {
    hasRoute = false;
    update();
}

// Ask core for the zone of every place (the GUI only counts members for colouring).
void MapWidget::updateZones() {
    if (!nearby || !cityMap) return;
    nearby->findZonesRecursive(zoneOf);
    for (int i = 0; i < EXPECTED_PLACES; i++) zoneSize[i] = 0;
    for (int i = 0; i < cityMap->placeCount(); i++) zoneSize[zoneOf[i]]++;
}

// Equirectangular projection fitted into the widget, north at the top.
QPointF MapWidget::basePoint(int placeId) const {
    double minLat = 90, maxLat = -90, minLon = 180, maxLon = -180;
    for (int i = 0; i < cityMap->placeCount(); i++) {
        const Place& pl = cityMap->place(i);
        minLat = qMin(minLat, pl.lat);
        maxLat = qMax(maxLat, pl.lat);
        minLon = qMin(minLon, pl.lon);
        maxLon = qMax(maxLon, pl.lon);
    }
    double kx = qCos(qDegreesToRadians((minLat + maxLat) / 2.0));
    double w = (maxLon - minLon) * kx;
    double h = maxLat - minLat;
    double usableW = width() - MARGIN_LEFT - MARGIN_RIGHT;
    double usableH = height() - MARGIN_TOP - MARGIN_BOTTOM;
    double scale = qMin(usableW / w, usableH / h);
    double offsetX = MARGIN_LEFT + (usableW - w * scale) / 2.0;
    double offsetY = MARGIN_TOP + (usableH - h * scale) / 2.0;
    const Place& p = cityMap->place(placeId);
    return QPointF(offsetX + (p.lon - minLon) * kx * scale, offsetY + (maxLat - p.lat) * scale);
}

QPointF MapWidget::screenPoint(int placeId) const {
    return basePoint(placeId) * zoom + pan;
}

// Closest place within 10 pixels of pos.
int MapWidget::placeAt(const QPoint& pos) const {
    if (!cityMap) return -1;
    int best = -1;
    double bestDist = 10.0;
    for (int i = 0; i < cityMap->placeCount(); i++) {
        QPointF d = screenPoint(i) - QPointF(pos);
        double dist = qSqrt(d.x() * d.x() + d.y() * d.y());
        if (dist <= bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

void MapWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor(250, 250, 246));
    if (!cityMap || !cityMap->isLoaded()) return;
    drawLinks(p);
    if (hasRoute) drawRoute(p);
    QVector<QRectF> taken;    // screen areas already used (dots, badges, labels)
    drawPlaces(p, taken);
    drawStopNumbers(p, taken);
    drawLabels(p, taken);
    drawLegend(p);
}

// Nearby-graph links in light grey.
void MapWidget::drawLinks(QPainter& p) {
    if (!nearby) return;
    p.setPen(QPen(QColor(190, 190, 190), 1.5));
    for (int a = 0; a < nearby->placeCount(); a++) {
        for (ListNode<Edge>* n = nearby->neighbours(a).first(); n != nullptr; n = n->next) {
            if (n->data.to > a) p.drawLine(screenPoint(a), screenPoint(n->data.to));
        }
    }
}

// Small filled arrow head in the middle of a segment (the graph is directed).
void MapWidget::drawArrow(QPainter& p, QPointF from, QPointF to, const QColor& colour) {
    QPointF d = to - from;
    double len = qSqrt(d.x() * d.x() + d.y() * d.y());
    if (len < 12.0) return;
    QPointF u = d / len;
    QPointF n(-u.y(), u.x());
    QPointF tip = from + d * 0.55;
    QPolygonF head;
    head << tip << tip - u * 11 + n * 5.5 << tip - u * 11 - n * 5.5;
    p.setPen(Qt::NoPen);
    p.setBrush(colour);
    p.drawPolygon(head);
}

// Every leg follows its Dijkstra path; a thick line plus a direction arrow per segment.
void MapWidget::drawRoute(QPainter& p) {
    QColor colour(214, 39, 40);
    for (ListNode<Leg>* node = route.legs.first(); node != nullptr; node = node->next) {
        const DynArray<int>& path = node->data.path;
        for (int i = 0; i + 1 < path.size(); i++) {
            QPointF a = screenPoint(path.get(i));
            QPointF b = screenPoint(path.get(i + 1));
            p.setPen(QPen(colour, 3.5, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(a, b);
            drawArrow(p, a, b, colour);
        }
    }
}

// Zone halo, category dot and a black outline for chosen places.
void MapWidget::drawPlaces(QPainter& p, QVector<QRectF>& taken) {
    for (int i = 0; i < cityMap->placeCount(); i++) {
        QPointF c = screenPoint(i);
        if (zoneOf[i] >= 0 && zoneSize[zoneOf[i]] > 1) {
            p.setPen(Qt::NoPen);
            p.setBrush(zoneColour(zoneOf[i]));
            p.drawEllipse(c, 13, 13);
        }
        bool chosen = stops.contains(i) || i == startId || i == endId;
        p.setPen(chosen ? QPen(Qt::black, 2.5) : QPen(Qt::white, 1));
        p.setBrush(categoryColour(cityMap->place(i).category));
        p.drawEllipse(c, chosen ? 7 : 6, chosen ? 7 : 6);
        taken.append(QRectF(c.x() - 7, c.y() - 7, 14, 14));
    }
}

// Greedy label placement: try spots right, left, above, below the dot, then spots
// farther away (drawn with a thin leader line). The first spot that does not cover a
// dot, badge or another label is used; if none is free the label is skipped
// (zoom in, or hover the dot to see its name).
void MapWidget::drawLabels(QPainter& p, QVector<QRectF>& taken) {
    QFont font = p.font();
    font.setPointSizeF(8.0);
    p.setFont(font);
    QFontMetricsF fm(font);
    for (int i = 0; i < cityMap->placeCount(); i++) {
        QString text = QString::fromStdString(cityMap->nameOf(i));
        QPointF c = screenPoint(i);
        double w = fm.horizontalAdvance(text) + 4;
        double h = fm.height();
        const int TRIES = 12;
        QRectF tries[TRIES] = {
            QRectF(c.x() + 9, c.y() - h / 2, w, h), QRectF(c.x() - 9 - w, c.y() - h / 2, w, h),
            QRectF(c.x() - w / 2, c.y() - 9 - h, w, h), QRectF(c.x() - w / 2, c.y() + 9, w, h),
            QRectF(c.x() + 9, c.y() - 4 - h, w, h), QRectF(c.x() + 9, c.y() + 4, w, h),
            QRectF(c.x() - 30 - w, c.y() - 26 - h, w, h), QRectF(c.x() + 30, c.y() - 26 - h, w, h),
            QRectF(c.x() - 30 - w, c.y() + 26, w, h), QRectF(c.x() + 30, c.y() + 26, w, h),
            QRectF(c.x() - 40 - w, c.y() - h / 2, w, h), QRectF(c.x() + 40, c.y() - h / 2, w, h)};
        int chosen = -1;
        for (int t = 0; t < TRIES && chosen == -1; t++) {
            bool free = true;
            for (const QRectF& r : taken) if (tries[t].intersects(r)) { free = false; break; }
            if (free) chosen = t;
        }
        if (chosen == -1) continue;
        QRectF box = tries[chosen];
        taken.append(box);
        if (chosen >= 6) {
            p.setPen(QPen(QColor(120, 120, 120), 1));
            QPointF end(qBound(box.left(), c.x(), box.right()), qBound(box.top(), c.y(), box.bottom()));
            p.drawLine(c, end);
        }
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 190));
        p.drawRoundedRect(box, 3, 3);
        p.setPen(QColor(30, 30, 30));
        p.drawText(box, Qt::AlignCenter, text);
    }
}

// Draw a small rounded badge with text (S, E or a visit number) to the upper-left of c.
static QRectF badge(QPainter& p, QPointF c, const QString& text, const QColor& colour) {
    double w = text.length() > 1 ? 28 : 18;
    QRectF r(c.x() - w - 2, c.y() - 20, w, 16);
    p.setPen(Qt::NoPen);
    p.setBrush(colour);
    p.drawRoundedRect(r, 7, 7);
    p.setPen(Qt::white);
    QFont f = p.font();
    f.setBold(true);
    p.setFont(f);
    p.drawText(r, Qt::AlignCenter, text);
    f.setBold(false);
    p.setFont(f);
    return r;
}

// S = start, E = end, numbers = visiting order of the planned route.
void MapWidget::drawStopNumbers(QPainter& p, QVector<QRectF>& taken) {
    if (hasRoute) {
        for (int i = 0; i < route.order.size(); i++) {
            taken.append(badge(p, screenPoint(route.order.get(i)), QString::number(i + 1), QColor(31, 119, 180)));
        }
    }
    if (startId >= 0) taken.append(badge(p, screenPoint(startId), endId >= 0 ? "S" : "S/E", QColor(44, 140, 44)));
    if (endId >= 0) taken.append(badge(p, screenPoint(endId), "E", QColor(200, 30, 30)));
}

// Legend box in the bottom-right corner (empty part of Lahore), hint line at the top.
void MapWidget::drawLegend(QPainter& p) {
    QFont f = p.font();
    f.setPointSizeF(8.0);
    p.setFont(f);
    double x = width() - 200.0;
    double y = height() - 14.0 * (CATEGORY_COUNT + 3) - 10.0;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 225));
    p.drawRect(QRectF(x - 6, y - 6, 196, 14.0 * (CATEGORY_COUNT + 3) + 8));
    for (int c = 0; c < CATEGORY_COUNT; c++) {
        p.setPen(Qt::NoPen);
        p.setBrush(categoryColour(c));
        p.drawEllipse(QPointF(x + 6, y + 14 * c + 4), 5, 5);
        p.setPen(Qt::black);
        p.drawText(QPointF(x + 18, y + 14 * c + 8), categoryName(c));
    }
    double ly = y + 14 * CATEGORY_COUNT;
    p.setPen(QPen(QColor(190, 190, 190), 2));
    p.drawLine(QPointF(x, ly + 4), QPointF(x + 14, ly + 4));
    p.setPen(Qt::black);
    p.drawText(QPointF(x + 18, ly + 8), "nearby link (shaded = zone)");
    p.setPen(QPen(QColor(214, 39, 40), 3));
    p.drawLine(QPointF(x, ly + 18), QPointF(x + 14, ly + 18));
    p.setPen(Qt::black);
    p.drawText(QPointF(x + 18, ly + 22), "route (arrows = direction)");
    p.drawText(QPointF(x, ly + 36), "S start, E end, 1..n visit order");
    p.setPen(QColor(110, 110, 110));
    p.drawText(QPointF(10, 18), "Wheel: zoom   Drag: pan   Double-click: reset   Click a dot: add/remove stop");
}

void MapWidget::mousePressEvent(QMouseEvent* event) {
    pressPos = event->pos();
    lastDragPos = event->pos();
    dragging = true;
}

// Drag pans the map; hovering a dot shows its name and category.
void MapWidget::mouseMoveEvent(QMouseEvent* event) {
    if (dragging && (event->buttons() & Qt::LeftButton)) {
        pan += QPointF(event->pos() - lastDragPos);
        lastDragPos = event->pos();
        update();
        return;
    }
    int id = placeAt(event->pos());
    if (id >= 0) {
        QString tip = QString::fromStdString(cityMap->nameOf(id)) + " (" + categoryName(cityMap->place(id).category) + ")";
        QToolTip::showText(event->globalPosition().toPoint(), tip, this);
    } else {
        QToolTip::hideText();
    }
}

// A press and release without much movement is a click.
void MapWidget::mouseReleaseEvent(QMouseEvent* event) {
    dragging = false;
    QPoint moved = event->pos() - pressPos;
    if (event->button() == Qt::LeftButton && moved.manhattanLength() < 5) {
        int id = placeAt(event->pos());
        if (id >= 0) emit placeClicked(id);
    }
}

// Double-click on empty space resets zoom and pan (on a dot it counts as a second click).
void MapWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    pressPos = event->pos();
    if (placeAt(event->pos()) >= 0) return;
    zoom = 1.0;
    pan = QPointF(0, 0);
    update();
}

// Zoom around the mouse position so the point under the cursor stays still.
void MapWidget::wheelEvent(QWheelEvent* event) {
    double factor = event->angleDelta().y() > 0 ? 1.25 : 0.8;
    double newZoom = qBound(0.5, zoom * factor, 12.0);
    QPointF cursor = event->position();
    QPointF world = (cursor - pan) / zoom;
    zoom = newZoom;
    pan = cursor - world * zoom;
    update();
}
