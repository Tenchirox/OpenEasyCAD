#ifndef OCCTGLWIDGET_H
#define OCCTGLWIDGET_H

// OCCT headers first
#include <AIS_InteractiveContext.hxx>
#include <AIS_ViewController.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <OpenGl_Context.hxx>
#include <OpenGl_FrameBuffer.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <TopoDS_Shape.hxx>
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>

// Undef X11 macros that conflict with Qt
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif
#ifdef Bool
#undef Bool
#endif
#ifdef CursorShape
#undef CursorShape
#endif
#ifdef KeyPress
#undef KeyPress
#endif
#ifdef KeyRelease
#undef KeyRelease
#endif
#ifdef FocusIn
#undef FocusIn
#endif
#ifdef FocusOut
#undef FocusOut
#endif
#ifdef FontChange
#undef FontChange
#endif
#ifdef Expose
#undef Expose
#endif

// Qt headers
#include <QOpenGLFunctions>
#include <QOpenGLWidget>

// Forward declarations
class SnapEngine;
class PushPullTool;

/**
 * @brief Widget de visualisation 3D OCCT basé sur QOpenGLWidget
 *
 * Cette classe utilise QOpenGLWidget pour gérer le contexte OpenGL,
 * ce qui permet la compatibilité avec X11 ET Wayland.
 * OCCT rend dans le contexte OpenGL fourni par Qt.
 */
class OcctGLWidget : public QOpenGLWidget,
                     protected QOpenGLFunctions,
                     public AIS_ViewController {
  Q_OBJECT

public:
  enum class Tool { Select, PushPull, Line, Rectangle, Circle, Arc };

  enum class ViewDirection { Top, Bottom, Front, Back, Left, Right, Isometric };

  explicit OcctGLWidget(QWidget *parent = nullptr);
  ~OcctGLWidget() override;

  // Document operations
  void newDocument();
  void loadDocument(const QString &filename);
  void saveDocument(const QString &filename);
  void exportSTEP(const QString &filename);

  // View operations
  void viewFitAll();
  void setViewDirection(ViewDirection dir);

  // Tool management
  void setCurrentTool(int toolId);
  Tool currentTool() const { return m_currentTool; }

  // Access to OCCT context
  Handle(AIS_InteractiveContext) context() const { return m_context; }

signals:
  void cursorPositionChanged(double x, double y, double z);
  void snapPointChanged(const QString &snapType, double x, double y, double z);
  void toolChanged(Tool tool);

protected:
  // QOpenGLWidget overrides
  void initializeGL() override;
  void paintGL() override;
  void resizeGL(int w, int h) override;

  // Qt Events
  void mousePressEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;

private:
  void setupViewer();
  void setupNavigationGestures();
  void createDefaultScene();
  void displayShape(const TopoDS_Shape &shape);

  // Conversion Qt -> OCCT
  static Aspect_VKeyMouse mapQtButtons(Qt::MouseButtons buttons);
  static Aspect_VKeyFlags mapQtModifiers(Qt::KeyboardModifiers modifiers);

  // OCCT Components
  Handle(Aspect_DisplayConnection) m_displayConnection;
  Handle(OpenGl_GraphicDriver) m_graphicDriver;
  Handle(V3d_Viewer) m_viewer;
  Handle(V3d_View) m_view;
  Handle(AIS_InteractiveContext) m_context;

  // Modeling Tools
  SnapEngine *m_snapEngine;
  PushPullTool *m_pushPullTool;
  Tool m_currentTool;

  // Current model
  TopoDS_Shape m_currentShape;

  // Initialization flag
  bool m_initialized;
};

#endif // OCCTGLWIDGET_H
