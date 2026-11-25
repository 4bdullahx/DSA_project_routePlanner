// MapWidget.h - draws the Lahore map with QPainter. Display only: no algorithms here.
// Places are placed from their lat/lon (equirectangular projection). Mouse wheel zooms,
// dragging pans, double-click resets the view, clicking a dot toggles that place.
#ifndef MAPWIDGET_H
#define MAPWIDGET_H

#include <QWidget>
#include <QPointF>
#include <QRectF>
#include <QVector>
#include "../core/CityMap.h"
#include "../core/NearbyGraph.h"
#include "../core/RoutePlanner.h"

class MapWidget : public QWidget {
    Q_OBJECT
public:
    explicit MapWidget(QWidget* parent = nullptr);

    void setCityMap(const CityMap* map);
    void setNearbyGraph(const NearbyGraph* graph);          // links + zone colours
    void setTrip(int start, int end, const DynArray<int>& stops);
    void setRoute(const RouteResult& route);
    void clearRoute();

signals:
    void placeClicked(int placeId);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    const CityMap* cityMap = nullptr;
    const NearbyGraph* nearby = nullptr;
    int zoneOf[EXPECTED_PLACES];
    int zoneSize[EXPECTED_PLACES];
    int startId = -1;
    int endId = -1;
    DynArray<int> stops;
    RouteResult route;
    bool hasRoute = false;

    double zoom = 1.0;
    QPointF pan;
    QPoint pressPos;
    QPoint lastDragPos;
    bool dragging = false;

    QPointF basePoint(int placeId) const;   // projected point before zoom/pan
    QPointF screenPoint(int placeId) const; // final widget coordinates
    int placeAt(const QPoint& pos) const;   // place under the mouse, or -1
    void updateZones();

    void drawLinks(QPainter& p);
    void drawRoute(QPainter& p);
    void drawArrow(QPainter& p, QPointF from, QPointF to, const QColor& colour);
    void drawPlaces(QPainter& p, QVector<QRectF>& taken);
    void drawStopNumbers(QPainter& p, QVector<QRectF>& taken);
    void drawLabels(QPainter& p, QVector<QRectF>& taken);
    void drawLegend(QPainter& p);
};

QColor categoryColour(int category);

#endif
