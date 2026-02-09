#ifndef SKETCHPLANE_H
#define SKETCHPLANE_H

#include <AIS_InteractiveContext.hxx>
#include <AIS_Shape.hxx>
#include <Geom_Plane.hxx>
#include <gp_Pln.hxx>

// Undef X11 macros
#ifdef None
#undef None
#endif

#include <QObject>

/**
 * @brief Plan de travail pour le dessin 2D
 *
 * Gère le plan sur lequel les esquisses sont dessinées,
 * affiche une grille visuelle et permet le snap.
 */
class SketchPlane : public QObject {
  Q_OBJECT

public:
  explicit SketchPlane(Handle(AIS_InteractiveContext) context,
                       QObject *parent = nullptr);
  ~SketchPlane();

  // === Plane Configuration ===
  void setPlane(const gp_Pln &plane);
  gp_Pln plane() const { return m_plane; }

  // Standard planes
  void setXYPlane(double z = 0.0);
  void setXZPlane(double y = 0.0);
  void setYZPlane(double x = 0.0);

  // === Grid ===
  void setGridSpacing(double spacing);
  double gridSpacing() const { return m_gridSpacing; }

  void setGridSize(double size);
  double gridSize() const { return m_gridSize; }

  void showGrid(bool show);
  bool isGridVisible() const { return m_gridVisible; }

  // === Snapping ===
  void enableGridSnap(bool enable);
  bool isGridSnapEnabled() const { return m_gridSnapEnabled; }

  gp_Pnt snapToGrid(const gp_Pnt &point) const;

#include <gp_Lin.hxx>

  // === Projection ===
  gp_Pnt projectOnPlane(const gp_Pnt &point) const;
  bool intersectRay(const gp_Lin &ray, gp_Pnt &intersection) const;

  // === Display ===
  void display();
  void erase();
  void update();

signals:
  void planeChanged();
  void gridChanged();

private:
  void createGridShape();
  void createAxesIndicator();

  Handle(AIS_InteractiveContext) m_context;
  Handle(AIS_Shape) m_gridShape;
  Handle(AIS_Shape) m_axesShape;

  gp_Pln m_plane;
  double m_gridSpacing;
  double m_gridSize;
  bool m_gridVisible;
  bool m_gridSnapEnabled;
};

#endif // SKETCHPLANE_H
