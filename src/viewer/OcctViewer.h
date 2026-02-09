#ifndef OCCTVIEWER_H
#define OCCTVIEWER_H

// Include OCCT headers first (before Qt)
#include <AIS_InteractiveContext.hxx>
#include <AIS_ViewController.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <TopoDS_Shape.hxx>
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>
#include <Xw_Window.hxx>

// Include compatibility header to undef X11 macros
#include "OcctQtCompat.h"

// Now Qt headers are safe
#include <QString>
#include <QWidget>

// Forward declarations
class SnapEngine;
class PushPullTool;
class SketchPlane;
class SketchTool;
class LineTool;
class RectangleTool;
class CircleTool;

/**
 * @brief Widget de visualisation 3D OCCT intégré dans Qt6
 *
 * Utilise l'approche fenêtre native X11 pour des performances maximales.
 * Hérite de AIS_ViewController pour la navigation style SketchUp.
 */
class OcctViewer : public QWidget, public AIS_ViewController {
  Q_OBJECT

public:
  enum class ViewDirection { Top, Bottom, Front, Back, Right, Left, Isometric };

  enum class Tool {
    Select = 0,
    PushPull = 1,
    Line = 2,
    Rectangle = 3,
    Circle = 4,
    Arc = 5
  };

  explicit OcctViewer(QWidget *parent = nullptr);
  ~OcctViewer() override;

  // === Document Operations ===
  void newDocument();
  bool loadDocument(const QString &filename);
  bool saveDocument(const QString &filename);
  bool exportSTEP(const QString &filename);

  // === View Operations ===
  void viewFitAll();
  void setViewDirection(ViewDirection direction);

  // === Tool Operations ===
  void setCurrentTool(int toolId);
  Tool currentTool() const { return m_currentTool; }

  // === OCCT Accessors ===
  Handle(V3d_View) view() const { return m_view; }
  Handle(V3d_Viewer) viewer() const { return m_viewer; }
  Handle(AIS_InteractiveContext) context() const { return m_context; }

signals:
  void cursorPositionChanged(double x, double y, double z);
  void snapPointChanged(const QString &snapType, double x, double y, double z);
  void toolChanged(Tool tool);

protected:
  // === Qt Events ===
  void paintEvent(QPaintEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;
  void showEvent(QShowEvent *event) override;
  QPaintEngine *paintEngine() const override { return nullptr; }

private:
  void initializeViewer();
  void setupNavigationGestures();
  void createDefaultScene();
  void displayShape(const TopoDS_Shape &shape);

  // Conversion Qt -> OCCT
  static Aspect_VKeyMouse mapQtButtons(Qt::MouseButtons buttons);
  static Aspect_VKeyFlags mapQtModifiers(Qt::KeyboardModifiers modifiers);

  // OCCT Components
  Handle(Aspect_DisplayConnection) m_displayConnection;
  Handle(V3d_Viewer) m_viewer;
  Handle(V3d_View) m_view;
  Handle(AIS_InteractiveContext) m_context;
  Handle(Xw_Window) m_occtWindow;

  // Modeling Tools
  SnapEngine *m_snapEngine;
  PushPullTool *m_pushPullTool;
  Tool m_currentTool;

  // Sketch Tools
  SketchPlane *m_sketchPlane;
  LineTool *m_lineTool;
  RectangleTool *m_rectangleTool;
  CircleTool *m_circleTool;
  SketchTool *m_activeTool; // Currently active sketch tool

  // Current model
  TopoDS_Shape m_currentShape;

  // Initialization flag
  bool m_initialized;
};

#endif // OCCTVIEWER_H
