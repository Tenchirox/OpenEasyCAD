// OCCT headers first
#include <AIS_Shape.hxx>
#include <Aspect_NeutralWindow.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <IGESControl_Reader.hxx>
#include <OpenGl_Context.hxx>
#include <OpenGl_FrameBuffer.hxx>
#include <Prs3d_DatumAspect.hxx>
#include <Quantity_Color.hxx>
#include <STEPControl_Reader.hxx>
#include <STEPControl_Writer.hxx>
#include <V3d_AmbientLight.hxx>
#include <V3d_DirectionalLight.hxx>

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
#include <QMouseEvent>
#include <QOpenGLContext>

// Project headers
#include "OcctGLWidget.h"
#include "modeling/PushPullTool.h"
#include "modeling/SnapEngine.h"

OcctGLWidget::OcctGLWidget(QWidget *parent)
    : QOpenGLWidget(parent), QOpenGLFunctions(), AIS_ViewController(),
      m_snapEngine(nullptr), m_pushPullTool(nullptr),
      m_currentTool(Tool::Select), m_initialized(false) {
  setMouseTracking(true);
  setFocusPolicy(Qt::StrongFocus);

  // Request OpenGL format
  QSurfaceFormat format;
  format.setDepthBufferSize(24);
  format.setStencilBufferSize(8);
  format.setSamples(4);
  format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
  setFormat(format);
}

OcctGLWidget::~OcctGLWidget() {
  makeCurrent();
  delete m_snapEngine;
  delete m_pushPullTool;
  doneCurrent();
}

void OcctGLWidget::initializeGL() {
  initializeOpenGLFunctions();
  setupViewer();
  setupNavigationGestures();
  createDefaultScene();
  m_initialized = true;
}

void OcctGLWidget::setupViewer() {
  // 1. Create display connection (platform-independent)
  m_displayConnection = new Aspect_DisplayConnection();

  // 2. Create OpenGL graphic driver
  m_graphicDriver = new OpenGl_GraphicDriver(m_displayConnection, false);

  // Don't initialize the default OpenGL context - we'll use Qt's
  m_graphicDriver->ChangeOptions().buffersNoSwap = true;
  m_graphicDriver->ChangeOptions().buffersOpaqueAlpha = true;
  m_graphicDriver->ChangeOptions().useSystemBuffer = false;

  // 3. Create Viewer
  m_viewer = new V3d_Viewer(m_graphicDriver);

  // Configure lights
  m_viewer->SetDefaultLights();
  m_viewer->SetLightOn();

  Handle(V3d_AmbientLight) ambLight = new V3d_AmbientLight(Quantity_NOC_GRAY50);
  m_viewer->AddLight(ambLight);
  m_viewer->SetLightOn(ambLight);

  Handle(V3d_DirectionalLight) dirLight =
      new V3d_DirectionalLight(V3d_Zneg, Quantity_NOC_WHITE, Standard_True);
  m_viewer->AddLight(dirLight);
  m_viewer->SetLightOn(dirLight);

  // 4. Create View
  m_view = m_viewer->CreateView();

  // 5. Create a neutral window - works with Qt's OpenGL context
  // Aspect_NeutralWindow doesn't require a native window handle
  // It works with the current OpenGL context provided by QOpenGLWidget
  Handle(Aspect_NeutralWindow) window = new Aspect_NeutralWindow();
  window->SetSize(width() > 0 ? width() : 100, height() > 0 ? height() : 100);

  m_view->SetWindow(window);

  // Make sure the view doesn't try to swap buffers - Qt handles that
  m_view->ChangeRenderingParams().ToShowStats = Standard_False;

  // Rendering configuration
  m_view->ChangeRenderingParams().Method = Graphic3d_RM_RASTERIZATION;
  m_view->ChangeRenderingParams().IsAntialiasingEnabled = Standard_True;
  m_view->ChangeRenderingParams().NbMsaaSamples = 4;

  // Background gradient
  m_view->SetBgGradientColors(Quantity_Color(0.2, 0.25, 0.35, Quantity_TOC_RGB),
                              Quantity_Color(0.05, 0.05, 0.1, Quantity_TOC_RGB),
                              Aspect_GFM_VER);

  // 6. Create interactive context
  m_context = new AIS_InteractiveContext(m_viewer);
  m_context->SetDisplayMode(AIS_Shaded, Standard_False);

  // Selection highlighting
  Handle(Prs3d_Drawer) hiStyle = m_context->HighlightStyle();
  hiStyle->SetColor(Quantity_NOC_CYAN1);
  hiStyle->SetTransparency(0.3f);

  // Initialize modeling tools
  m_snapEngine = new SnapEngine(m_context);
  m_snapEngine->setView(m_view);

  m_pushPullTool = new PushPullTool(m_context);
}

void OcctGLWidget::setupNavigationGestures() {
  // Configure AIS_ViewController navigation
  myMouseGestureMap.Clear();
  myMouseGestureMap.Bind(Aspect_VKeyMouse_LeftButton,
                         AIS_MouseGesture_RotateOrbit);
  myMouseGestureMap.Bind(Aspect_VKeyMouse_MiddleButton, AIS_MouseGesture_Pan);
  myMouseGestureMap.Bind(Aspect_VKeyMouse_RightButton, AIS_MouseGesture_Zoom);
}

void OcctGLWidget::createDefaultScene() {
  // Create a demo box
  TopoDS_Shape box = BRepPrimAPI_MakeBox(100.0, 100.0, 50.0).Shape();
  Handle(AIS_Shape) aisShape = new AIS_Shape(box);

  // Material
  Graphic3d_MaterialAspect material(Graphic3d_NameOfMaterial_Silver);
  aisShape->SetMaterial(material);
  aisShape->SetColor(Quantity_NOC_STEELBLUE3);

  m_context->Display(aisShape, AIS_Shaded, 0, Standard_False);
  m_currentShape = box;

  m_view->FitAll();
  m_view->ZFitAll();
}

void OcctGLWidget::paintGL() {
  if (m_view.IsNull()) {
    return;
  }

  // Flush any pending events from the controller
  FlushViewEvents(m_context, m_view, Standard_True);

  // Render
  m_view->Redraw();
}

void OcctGLWidget::resizeGL(int w, int h) {
  if (!m_view.IsNull()) {
    Handle(Aspect_NeutralWindow) window =
        Handle(Aspect_NeutralWindow)::DownCast(m_view->Window());
    if (!window.IsNull()) {
      window->SetSize(w, h);
    }
    m_view->MustBeResized();
  }
}

// === Mouse Events ===

void OcctGLWidget::mousePressEvent(QMouseEvent *event) {
  const Graphic3d_Vec2i pos(event->position().x(), event->position().y());
  const Aspect_VKeyMouse buttons = mapQtButtons(event->buttons());
  const Aspect_VKeyFlags flags = mapQtModifiers(event->modifiers());

  UpdateMouseButtons(pos, buttons, flags, false);
  update();
}

void OcctGLWidget::mouseReleaseEvent(QMouseEvent *event) {
  const Graphic3d_Vec2i pos(event->position().x(), event->position().y());
  const Aspect_VKeyMouse buttons = mapQtButtons(event->buttons());
  const Aspect_VKeyFlags flags = mapQtModifiers(event->modifiers());

  UpdateMouseButtons(pos, buttons, flags, false);
  update();
}

void OcctGLWidget::mouseMoveEvent(QMouseEvent *event) {
  const Graphic3d_Vec2i pos(event->position().x(), event->position().y());
  const Aspect_VKeyMouse buttons = mapQtButtons(event->buttons());
  const Aspect_VKeyFlags flags = mapQtModifiers(event->modifiers());

  UpdateMousePosition(pos, buttons, flags, false);

  // 3D cursor position
  if (!m_view.IsNull()) {
    Standard_Real x, y, z;
    m_view->Convert(pos.x(), pos.y(), x, y, z);
    emit cursorPositionChanged(x, y, z);

    // Snapping
    gp_Pnt snapPt;
    QString snapType;
    if (m_snapEngine && m_snapEngine->snap(pos, snapPt, snapType)) {
      emit snapPointChanged(snapType, snapPt.X(), snapPt.Y(), snapPt.Z());
    }
  }

  update();
}

void OcctGLWidget::wheelEvent(QWheelEvent *event) {
  const Graphic3d_Vec2i pos(event->position().x(), event->position().y());
  const double delta = event->angleDelta().y() / 120.0;

  UpdateZoom(Aspect_ScrollDelta(pos, delta));
  update();
}

// === Document Operations ===

void OcctGLWidget::newDocument() {
  m_context->RemoveAll(Standard_False);
  createDefaultScene();
  update();
}

void OcctGLWidget::loadDocument(const QString &filename) {
  TopoDS_Shape shape;
  bool loaded = false;

  QString ext = filename.section('.', -1).toLower();

  if (ext == "step" || ext == "stp") {
    STEPControl_Reader reader;
    if (reader.ReadFile(filename.toUtf8().constData()) == IFSelect_RetDone) {
      reader.TransferRoots();
      shape = reader.OneShape();
      loaded = true;
    }
  } else if (ext == "iges" || ext == "igs") {
    IGESControl_Reader reader;
    if (reader.ReadFile(filename.toUtf8().constData()) == IFSelect_RetDone) {
      reader.TransferRoots();
      shape = reader.OneShape();
      loaded = true;
    }
  }

  if (loaded && !shape.IsNull()) {
    m_context->RemoveAll(Standard_False);

    Handle(AIS_Shape) aisShape = new AIS_Shape(shape);
    aisShape->SetColor(Quantity_NOC_STEELBLUE3);
    m_context->Display(aisShape, AIS_Shaded, 0, Standard_True);

    m_currentShape = shape;
    m_view->FitAll();
    update();
  }
}

void OcctGLWidget::saveDocument(const QString &filename) {
  exportSTEP(filename);
}

void OcctGLWidget::exportSTEP(const QString &filename) {
  if (m_currentShape.IsNull()) {
    return;
  }

  STEPControl_Writer writer;
  writer.Transfer(m_currentShape, STEPControl_AsIs);
  writer.Write(filename.toUtf8().constData());
}

// === View Operations ===

void OcctGLWidget::viewFitAll() {
  if (!m_view.IsNull()) {
    m_view->FitAll();
    m_view->ZFitAll();
    update();
  }
}

void OcctGLWidget::setViewDirection(ViewDirection dir) {
  if (m_view.IsNull()) {
    return;
  }

  switch (dir) {
  case ViewDirection::Top:
    m_view->SetProj(V3d_Zpos);
    break;
  case ViewDirection::Bottom:
    m_view->SetProj(V3d_Zneg);
    break;
  case ViewDirection::Front:
    m_view->SetProj(V3d_Yneg);
    break;
  case ViewDirection::Back:
    m_view->SetProj(V3d_Ypos);
    break;
  case ViewDirection::Left:
    m_view->SetProj(V3d_Xneg);
    break;
  case ViewDirection::Right:
    m_view->SetProj(V3d_Xpos);
    break;
  case ViewDirection::Isometric:
    m_view->SetProj(V3d_XposYnegZpos);
    break;
  }

  m_view->FitAll();
  update();
}

void OcctGLWidget::setCurrentTool(int toolId) {
  m_currentTool = static_cast<Tool>(toolId);
  emit toolChanged(m_currentTool);
}

void OcctGLWidget::displayShape(const TopoDS_Shape &shape) {
  Handle(AIS_Shape) aisShape = new AIS_Shape(shape);
  aisShape->SetColor(Quantity_NOC_STEELBLUE3);
  m_context->Display(aisShape, AIS_Shaded, 0, Standard_True);
  m_currentShape = shape;
}

// === Helper Functions ===

Aspect_VKeyMouse OcctGLWidget::mapQtButtons(Qt::MouseButtons buttons) {
  Aspect_VKeyMouse result = Aspect_VKeyMouse_NONE;
  if (buttons & Qt::LeftButton) {
    result = result | Aspect_VKeyMouse_LeftButton;
  }
  if (buttons & Qt::MiddleButton) {
    result = result | Aspect_VKeyMouse_MiddleButton;
  }
  if (buttons & Qt::RightButton) {
    result = result | Aspect_VKeyMouse_RightButton;
  }
  return result;
}

Aspect_VKeyFlags OcctGLWidget::mapQtModifiers(Qt::KeyboardModifiers modifiers) {
  Aspect_VKeyFlags result = Aspect_VKeyFlags_NONE;
  if (modifiers & Qt::ShiftModifier) {
    result = result | Aspect_VKeyFlags_SHIFT;
  }
  if (modifiers & Qt::ControlModifier) {
    result = result | Aspect_VKeyFlags_CTRL;
  }
  if (modifiers & Qt::AltModifier) {
    result = result | Aspect_VKeyFlags_ALT;
  }
  return result;
}
