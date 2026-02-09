// OCCT headers MUST come before Qt headers to avoid X11 macro conflicts
// OCCT Visualization
#include <Aspect_DisplayConnection.hxx>
#include <Graphic3d_AspectFillArea3d.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <Prs3d_ShadingAspect.hxx>
#include <V3d_AmbientLight.hxx>
#include <V3d_DirectionalLight.hxx>

// OCCT Primitives
#include <AIS_Shape.hxx>
#include <AIS_ViewCube.hxx>
#include <BRepPrimAPI_MakeBox.hxx>

// OCCT File I/O
#include <IGESControl_Reader.hxx>
#include <STEPControl_Reader.hxx>
#include <STEPControl_Writer.hxx>

// Compatibility header (undef X11 macros)
#include "OcctQtCompat.h"

// Qt headers (after X11 macro cleanup)
#include <QMouseEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>

// Project headers
#include "OcctViewer.h"
#include "modeling/PushPullTool.h"
#include "modeling/SnapEngine.h"
#include "sketch/CircleTool.h"
#include "sketch/LineTool.h"
#include "sketch/RectangleTool.h"
#include "sketch/SketchPlane.h"

OcctViewer::OcctViewer(QWidget *parent)
    : QWidget(parent), AIS_ViewController(), m_snapEngine(nullptr),
      m_pushPullTool(nullptr), m_currentTool(Tool::Select),
      m_sketchPlane(nullptr), m_lineTool(nullptr), m_rectangleTool(nullptr),
      m_circleTool(nullptr), m_activeTool(nullptr), m_initialized(false) {
  // Configuration du widget pour rendu natif
  setAttribute(Qt::WA_PaintOnScreen);
  setAttribute(Qt::WA_NoSystemBackground);
  setAttribute(Qt::WA_NativeWindow);
  setAutoFillBackground(false);
  setMouseTracking(true);
  setFocusPolicy(Qt::StrongFocus);

  // Note: initializeViewer() will be called in showEvent() when window is ready
}

OcctViewer::~OcctViewer() {
  delete m_lineTool;
  delete m_rectangleTool;
  delete m_circleTool;
  delete m_sketchPlane;
  delete m_snapEngine;
  delete m_pushPullTool;
}

void OcctViewer::initializeViewer() {
  // 1. Connexion au serveur d'affichage X11
  m_displayConnection = new Aspect_DisplayConnection();

  // 2. Création du pilote graphique OpenGL
  Handle(OpenGl_GraphicDriver) graphicDriver =
      new OpenGl_GraphicDriver(m_displayConnection);

  // 3. Création du Viewer
  m_viewer = new V3d_Viewer(graphicDriver);

  // Configuration des lumières
  m_viewer->SetDefaultLights();
  m_viewer->SetLightOn();

  // Lumière directionnelle additionnelle pour l'ombrage
  Handle(V3d_DirectionalLight) dirLight =
      new V3d_DirectionalLight(V3d_Zneg, Quantity_NOC_WHITE, Standard_True);
  m_viewer->AddLight(dirLight);
  m_viewer->SetLightOn(dirLight);

  // 4. Création de la Vue
  m_view = m_viewer->CreateView();

  // 5. Création de la fenêtre OCCT native (Xw_Window)
  m_occtWindow = new Xw_Window(m_displayConnection, (Aspect_Drawable)winId());
  m_view->SetWindow(m_occtWindow);

  // Configuration du rendu
  m_view->ChangeRenderingParams().Method = Graphic3d_RM_RAYTRACING;
  m_view->ChangeRenderingParams().RaytracingDepth = 3;
  m_view->ChangeRenderingParams().IsShadowEnabled = Standard_True;
  m_view->ChangeRenderingParams().IsReflectionEnabled = Standard_False;
  m_view->ChangeRenderingParams().IsAntialiasingEnabled = Standard_True;
  m_view->ChangeRenderingParams().NbMsaaSamples = 4;

  // Couleur de fond gradient style CAO
  m_view->SetBgGradientColors(
      Quantity_Color(0.2, 0.25, 0.35, Quantity_TOC_RGB), // Bleu foncé
      Quantity_Color(0.05, 0.05, 0.1, Quantity_TOC_RGB), // Presque noir
      Aspect_GFM_VER);

  // 6. Création du contexte interactif
  m_context = new AIS_InteractiveContext(m_viewer);

  // Configuration du shading par défaut
  m_context->SetDisplayMode(AIS_Shaded, Standard_False);

  // Configuration de la navigation style SketchUp
  setupNavigationGestures();

  // Création des outils de modélisation
  m_snapEngine = new SnapEngine(m_context);
  m_pushPullTool = new PushPullTool(m_context);

  // Création du plan de sketch et des outils
  m_sketchPlane = new SketchPlane(m_context);
  m_sketchPlane->setXYPlane(0.0);      // Plan XY à Z=0
  m_sketchPlane->setGridSpacing(10.0); // Grille de 10 unités
  m_sketchPlane->setGridSize(500.0);   // Taille 500x500
  m_sketchPlane->display();

  m_lineTool = new LineTool(m_context, m_sketchPlane);
  m_lineTool->setView(m_view);

  m_rectangleTool = new RectangleTool(m_context, m_sketchPlane);
  m_rectangleTool->setView(m_view);

  m_circleTool = new CircleTool(m_context, m_sketchPlane);
  m_circleTool->setView(m_view);

  // Affichage du ViewCube
  Handle(AIS_ViewCube) viewCube = new AIS_ViewCube();
  viewCube->SetSize(50);
  viewCube->SetBoxColor(Quantity_NOC_GRAY50);
  viewCube->SetTransformPersistence(new Graphic3d_TransformPers(
      Graphic3d_TMF_TriedronPers, Aspect_TOTP_RIGHT_UPPER,
      Graphic3d_Vec2i(100, 100)));
  m_context->Display(viewCube, Standard_False);

  // Pas de scène par défaut (on veut un canevas vide pour dessiner)
  // createDefaultScene();

  // Vue isométrique initiale
  setViewDirection(ViewDirection::Isometric);
  viewFitAll();
}

void OcctViewer::setupNavigationGestures() {
  // Configuration style SketchUp
  AIS_MouseGestureMap &gestureMap = ChangeMouseGestureMap();
  gestureMap.Clear();

  // Rotation: Bouton milieu (molette cliquée)
  gestureMap.Bind(Aspect_VKeyMouse_MiddleButton, AIS_MouseGesture_RotateOrbit);

  // Pan: Shift + Bouton milieu
  gestureMap.Bind(Aspect_VKeyMouse_MiddleButton | Aspect_VKeyFlags_SHIFT,
                  AIS_MouseGesture_Pan);

  // Zoom rectangulaire: Ctrl + Bouton milieu
  gestureMap.Bind(Aspect_VKeyMouse_MiddleButton | Aspect_VKeyFlags_CTRL,
                  AIS_MouseGesture_ZoomWindow);

  // Sélection: Bouton gauche
  gestureMap.Bind(Aspect_VKeyMouse_LeftButton,
                  AIS_MouseGesture_SelectRectangle);
}

void OcctViewer::createDefaultScene() {
  // Création d'un cube de démonstration
  TopoDS_Shape box = BRepPrimAPI_MakeBox(100.0, 100.0, 50.0).Shape();
  m_currentShape = box;
  displayShape(box);
}

void OcctViewer::displayShape(const TopoDS_Shape &shape) {
  Handle(AIS_Shape) aisShape = new AIS_Shape(shape);

  // Configuration de l'apparence
  aisShape->SetColor(Quantity_NOC_STEELBLUE);
  aisShape->SetMaterial(Graphic3d_NOM_STONE);

  m_context->Display(aisShape, AIS_Shaded, 0, Standard_True);
}

// === Document Operations ===

void OcctViewer::newDocument() {
  m_context->RemoveAll(Standard_False);
  m_currentShape = TopoDS_Shape();
  createDefaultScene();
  m_view->Redraw();
}

bool OcctViewer::loadDocument(const QString &filename) {
  STEPControl_Reader reader;
  IFSelect_ReturnStatus status = reader.ReadFile(filename.toUtf8().constData());

  if (status != IFSelect_RetDone) {
    // Essayer IGES
    IGESControl_Reader igesReader;
    status = igesReader.ReadFile(filename.toUtf8().constData());
    if (status != IFSelect_RetDone) {
      return false;
    }
    igesReader.TransferRoots();
    m_currentShape = igesReader.OneShape();
  } else {
    reader.TransferRoots();
    m_currentShape = reader.OneShape();
  }

  m_context->RemoveAll(Standard_False);
  displayShape(m_currentShape);
  viewFitAll();
  return true;
}

bool OcctViewer::saveDocument(const QString &filename) {
  return exportSTEP(filename);
}

bool OcctViewer::exportSTEP(const QString &filename) {
  if (m_currentShape.IsNull()) {
    return false;
  }

  STEPControl_Writer writer;
  writer.Transfer(m_currentShape, STEPControl_AsIs);
  IFSelect_ReturnStatus status = writer.Write(filename.toUtf8().constData());
  return status == IFSelect_RetDone;
}

// === View Operations ===

void OcctViewer::viewFitAll() {
  if (!m_view.IsNull()) {
    m_view->FitAll();
    m_view->ZFitAll();
    m_view->Redraw();
  }
}

void OcctViewer::setViewDirection(ViewDirection direction) {
  if (m_view.IsNull())
    return;

  switch (direction) {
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
  case ViewDirection::Right:
    m_view->SetProj(V3d_Xpos);
    break;
  case ViewDirection::Left:
    m_view->SetProj(V3d_Xneg);
    break;
  case ViewDirection::Isometric:
    m_view->SetProj(V3d_XposYnegZpos);
    break;
  }
  viewFitAll();
}

void OcctViewer::setCurrentTool(int toolId) {
  // Désactiver l'outil précédent
  if (m_activeTool) {
    m_activeTool->deactivate();
    m_activeTool = nullptr;
  }

  m_currentTool = static_cast<Tool>(toolId);
  emit toolChanged(m_currentTool);

  // Configuration des modes de sélection selon l'outil
  m_context->Deactivate();

  switch (m_currentTool) {
  case Tool::Select:
    m_context->Activate(AIS_Shape::SelectionMode(TopAbs_SHAPE));
    break;

  case Tool::PushPull:
    // Mode sélection de faces pour Push-Pull
    m_context->Activate(AIS_Shape::SelectionMode(TopAbs_FACE));
    break;

  case Tool::Line:
    // Activer l'outil ligne
    if (m_lineTool) {
      m_activeTool = m_lineTool;
      m_activeTool->activate();
    }
    m_context->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
    m_context->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
    break;

  case Tool::Rectangle:
    // Activer l'outil rectangle
    if (m_rectangleTool) {
      m_activeTool = m_rectangleTool;
      m_activeTool->activate();
    }
    break;

  case Tool::Circle:
    // Activer l'outil cercle
    if (m_circleTool) {
      m_activeTool = m_circleTool;
      m_activeTool->activate();
    }
    break;

  case Tool::Arc:
    // Outils pas encore implémentés - sélection basique
    m_context->Activate(AIS_Shape::SelectionMode(TopAbs_VERTEX));
    m_context->Activate(AIS_Shape::SelectionMode(TopAbs_EDGE));
    break;
  }
}

// === Qt Events ===

void OcctViewer::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);

  // Initialize OCCT viewer only after the window is visible
  // Use singleShot to ensure the window is fully mapped by the X server
  if (!m_initialized) {
    m_initialized = true;
    QTimer::singleShot(0, this, &OcctViewer::initializeViewer);
  }
}

void OcctViewer::paintEvent(QPaintEvent *) {
  if (!m_view.IsNull()) {
    m_view->Redraw();
  }
}

void OcctViewer::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);

  if (!m_view.IsNull()) {
    m_view->MustBeResized();
  }
}

void OcctViewer::mousePressEvent(QMouseEvent *event) {
  const Graphic3d_Vec2i pos(event->position().x(), event->position().y());
  const Aspect_VKeyMouse buttons = mapQtButtons(event->buttons());
  const Aspect_VKeyFlags flags = mapQtModifiers(event->modifiers());

  // Router vers l'outil de sketch actif
  if (m_activeTool && m_activeTool->isActive()) {
    gp_Pnt point3d;
    bool hasIntersection = false;

    // Ray-Plane intersection for accurate 3D picking
    if (m_sketchPlane) {
      Standard_Real valX, valY, valZ;
      Standard_Real dirX, dirY, dirZ;
      m_view->ConvertWithProj(pos.x(), pos.y(), valX, valY, valZ, dirX, dirY,
                              dirZ);

      gp_Lin ray(gp_Pnt(valX, valY, valZ), gp_Dir(dirX, dirY, dirZ));
      hasIntersection = m_sketchPlane->intersectRay(ray, point3d);
    }

    if (!hasIntersection) {
      // Fallback or default conversion
      Standard_Real x, y, z;
      m_view->Convert(pos.x(), pos.y(), x, y, z);
      point3d = gp_Pnt(x, y, z);

      if (m_sketchPlane) {
        point3d = m_sketchPlane->projectOnPlane(point3d);
      }
    }

    m_activeTool->onMousePress(point3d, event->button());
  }

  UpdateMouseButtons(pos, buttons, flags, false);
  update();
}

void OcctViewer::mouseReleaseEvent(QMouseEvent *event) {
  const Graphic3d_Vec2i pos(event->position().x(), event->position().y());
  const Aspect_VKeyMouse buttons = mapQtButtons(event->buttons());
  const Aspect_VKeyFlags flags = mapQtModifiers(event->modifiers());

  // Router vers l'outil de sketch actif
  if (m_activeTool && m_activeTool->isActive()) {
    gp_Pnt point3d;
    bool hasIntersection = false;

    if (m_sketchPlane) {
      Standard_Real valX, valY, valZ;
      Standard_Real dirX, dirY, dirZ;
      m_view->ConvertWithProj(pos.x(), pos.y(), valX, valY, valZ, dirX, dirY,
                              dirZ);

      gp_Lin ray(gp_Pnt(valX, valY, valZ), gp_Dir(dirX, dirY, dirZ));
      hasIntersection = m_sketchPlane->intersectRay(ray, point3d);
    }

    if (!hasIntersection) {
      Standard_Real x, y, z;
      m_view->Convert(pos.x(), pos.y(), x, y, z);
      point3d = gp_Pnt(x, y, z);

      if (m_sketchPlane) {
        point3d = m_sketchPlane->projectOnPlane(point3d);
      }
    }

    m_activeTool->onMouseRelease(point3d, event->button());
  }

  UpdateMouseButtons(pos, buttons, flags, false);

  // Gestion Push-Pull au relâchement
  if (m_currentTool == Tool::PushPull && event->button() == Qt::LeftButton) {
    m_pushPullTool->finishOperation();
  }

  update();
}

void OcctViewer::mouseMoveEvent(QMouseEvent *event) {
  const Graphic3d_Vec2i pos(event->position().x(), event->position().y());
  const Aspect_VKeyMouse buttons = mapQtButtons(event->buttons());
  const Aspect_VKeyFlags flags = mapQtModifiers(event->modifiers());

  // Détection sous le curseur
  m_context->MoveTo(pos.x(), pos.y(), m_view, Standard_True);

  // Coordonnées 3D sous le curseur
  gp_Pnt point3d;
  bool hasIntersection = false;

  if (m_sketchPlane) {
    Standard_Real valX, valY, valZ;
    Standard_Real dirX, dirY, dirZ;
    m_view->ConvertWithProj(pos.x(), pos.y(), valX, valY, valZ, dirX, dirY,
                            dirZ);

    gp_Lin ray(gp_Pnt(valX, valY, valZ), gp_Dir(dirX, dirY, dirZ));
    hasIntersection = m_sketchPlane->intersectRay(ray, point3d);
  }

  if (!hasIntersection) {
    Standard_Real x, y, z;
    m_view->Convert(pos.x(), pos.y(), x, y, z);
    point3d = gp_Pnt(x, y, z);

    if (m_sketchPlane) {
      point3d = m_sketchPlane->projectOnPlane(point3d);
    }
  }

  // Router vers l'outil de sketch actif
  if (m_activeTool && m_activeTool->isActive()) {
    m_activeTool->onMouseMove(point3d);
  }

  // Snapping
  if (m_snapEngine) {
    gp_Pnt snapPt;
    QString snapType;
    if (m_snapEngine->snap(pos, snapPt, snapType)) {
      emit snapPointChanged(snapType, snapPt.X(), snapPt.Y(), snapPt.Z());
    }
  }

  emit cursorPositionChanged(point3d.X(), point3d.Y(), point3d.Z());

  UpdateMousePosition(pos, buttons, flags, false);

  if (HasTouchPoints()) {
    update();
  }
}

void OcctViewer::wheelEvent(QWheelEvent *event) {
  const Graphic3d_Vec2i pos(event->position().x(), event->position().y());

  // Zoom centré sur le curseur
  UpdateMouseScroll(Aspect_ScrollDelta(pos, event->angleDelta().y() / 8.0));
  update();
}

// === Conversion Helpers ===

Aspect_VKeyMouse OcctViewer::mapQtButtons(Qt::MouseButtons buttons) {
  Aspect_VKeyMouse result = Aspect_VKeyMouse_NONE;
  if (buttons & Qt::LeftButton)
    result = result | Aspect_VKeyMouse_LeftButton;
  if (buttons & Qt::MiddleButton)
    result = result | Aspect_VKeyMouse_MiddleButton;
  if (buttons & Qt::RightButton)
    result = result | Aspect_VKeyMouse_RightButton;
  return result;
}

Aspect_VKeyFlags OcctViewer::mapQtModifiers(Qt::KeyboardModifiers modifiers) {
  Aspect_VKeyFlags result = Aspect_VKeyFlags_NONE;
  if (modifiers & Qt::ShiftModifier)
    result = result | Aspect_VKeyFlags_SHIFT;
  if (modifiers & Qt::ControlModifier)
    result = result | Aspect_VKeyFlags_CTRL;
  if (modifiers & Qt::AltModifier)
    result = result | Aspect_VKeyFlags_ALT;
  return result;
}
