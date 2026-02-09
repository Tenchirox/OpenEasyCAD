// OCCT headers first
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <Prs3d_LineAspect.hxx>
#include <Quantity_Color.hxx>
#include <TopoDS_Edge.hxx>

// Undef X11 macros
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif

#include "LineTool.h"
#include "SketchPlane.h"

#include <Qt>

LineTool::LineTool(Handle(AIS_InteractiveContext) context,
                   SketchPlane *sketchPlane, QObject *parent)
    : SketchTool(context, sketchPlane, parent) {}

LineTool::~LineTool() { clearPreview(); }

void LineTool::activate() {
  SketchTool::activate();
  m_points.clear();
  clearPreview();
  emit statusMessage("Ligne: Cliquez pour placer le premier point");
}

void LineTool::deactivate() {
  clearPreview();
  SketchTool::deactivate();
}

void LineTool::cancel() {
  clearPreview();
  m_points.clear();
  SketchTool::cancel();
  emit statusMessage("Ligne annulée");
}

void LineTool::reset() {
  clearPreview();
  m_points.clear();
  SketchTool::reset();
}

void LineTool::onMousePress(const gp_Pnt &point, int button) {
  if (!m_active)
    return;

  if (button == Qt::LeftButton) {
    gp_Pnt snapped = snapPoint(point);
    addPoint(snapped);
  } else if (button == Qt::RightButton) {
    // Right-click finishes the line
    if (m_points.size() >= 2) {
      finishLine();
    } else {
      cancel();
    }
  }
}

void LineTool::onMouseMove(const gp_Pnt &point) {
  if (!m_active)
    return;

  if (m_state == State::Drawing && !m_points.empty()) {
    gp_Pnt snapped = snapPoint(point);
    updatePreview(snapped);
  }
}

void LineTool::onMouseRelease(const gp_Pnt & /*point*/, int /*button*/) {
  // Nothing to do on release for line tool
}

void LineTool::onKeyPress(int key) {
  if (!m_active)
    return;

  if (key == Qt::Key_Escape) {
    cancel();
  } else if (key == Qt::Key_Return || key == Qt::Key_Enter) {
    if (m_points.size() >= 2) {
      finishLine();
    }
  }
}

void LineTool::addPoint(const gp_Pnt &point) {
  if (m_points.empty()) {
    // First point
    m_points.push_back(point);
    m_lastPoint = point;
    setState(State::Drawing);
    emit statusMessage("Ligne: Cliquez pour le point suivant "
                       "(Entrée/Clic-droit pour terminer)");
  } else {
    // Create permanent edge from last point to this one
    createEdge(m_lastPoint, point);
    m_points.push_back(point);
    m_lastPoint = point;
  }

  clearPreview();
}

void LineTool::updatePreview(const gp_Pnt &currentPoint) {
  if (m_points.empty())
    return;

  clearPreview();

  try {
    TopoDS_Edge edge =
        BRepBuilderAPI_MakeEdge(m_lastPoint, currentPoint).Edge();
    m_previewShape = new AIS_Shape(edge);

    // Dashed line style for preview
    Handle(Prs3d_LineAspect) lineAspect =
        new Prs3d_LineAspect(Quantity_NOC_CYAN1, Aspect_TOL_DASH, 1.5);
    m_previewShape->Attributes()->SetWireAspect(lineAspect);

    m_context->Display(m_previewShape, Standard_False);
    updateViewer();
  } catch (...) {
    // Points too close, skip preview
  }
}

void LineTool::finishLine() {
  clearPreview();
  m_points.clear();
  setState(State::Idle);
  emit statusMessage("Ligne terminée. Cliquez pour une nouvelle ligne.");
}

void LineTool::clearPreview() {
  if (!m_previewShape.IsNull() && !m_context.IsNull()) {
    m_context->Erase(m_previewShape, Standard_False);
    m_previewShape.Nullify();
    updateViewer();
  }
}

void LineTool::createEdge(const gp_Pnt &p1, const gp_Pnt &p2) {
  try {
    TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(p1, p2).Edge();
    Handle(AIS_Shape) shape = new AIS_Shape(edge);

    // Solid line style for committed edges
    Handle(Prs3d_LineAspect) lineAspect =
        new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, 2.0);
    shape->Attributes()->SetWireAspect(lineAspect);

    m_context->Display(shape, Standard_True);
    m_committedShapes.push_back(shape);

    emit shapeCreated(edge);
  } catch (...) {
    // Failed to create edge (points too close)
  }
}
