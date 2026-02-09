// OCCT headers first
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <Prs3d_LineAspect.hxx>
#include <Prs3d_ShadingAspect.hxx>
#include <Quantity_Color.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Wire.hxx>

// Undef X11 macros
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif

#include "RectangleTool.h"
#include "SketchPlane.h"

#include <Qt>

RectangleTool::RectangleTool(Handle(AIS_InteractiveContext) context,
                             SketchPlane *sketchPlane, QObject *parent)
    : SketchTool(context, sketchPlane, parent) {}

RectangleTool::~RectangleTool() { clearPreview(); }

void RectangleTool::activate() {
  SketchTool::activate();
  clearPreview();
  emit statusMessage("Rectangle: Cliquez pour le premier coin");
}

void RectangleTool::deactivate() {
  clearPreview();
  SketchTool::deactivate();
}

void RectangleTool::cancel() {
  clearPreview();
  SketchTool::cancel();
  emit statusMessage("Rectangle annulé");
}

void RectangleTool::reset() {
  clearPreview();
  SketchTool::reset();
}

void RectangleTool::onMousePress(const gp_Pnt &point, int button) {
  if (!m_active)
    return;

  if (button == Qt::LeftButton) {
    gp_Pnt snapped = snapPoint(point);

    if (m_state == State::Idle) {
      // First corner
      m_corner1 = snapped;
      setState(State::Drawing);
      emit statusMessage("Rectangle: Cliquez pour le coin opposé");
    } else if (m_state == State::Drawing) {
      // Second corner - create the rectangle
      finishRectangle(snapped);
    }
  } else if (button == Qt::RightButton) {
    cancel();
  }
}

void RectangleTool::onMouseMove(const gp_Pnt &point) {
  if (!m_active)
    return;

  if (m_state == State::Drawing) {
    gp_Pnt snapped = snapPoint(point);
    updatePreview(snapped);
  }
}

void RectangleTool::onMouseRelease(const gp_Pnt & /*point*/, int /*button*/) {
  // Nothing to do
}

void RectangleTool::onKeyPress(int key) {
  if (!m_active)
    return;

  if (key == Qt::Key_Escape) {
    cancel();
  }
}

void RectangleTool::updatePreview(const gp_Pnt &corner2) {
  clearPreview();

  try {
    TopoDS_Face face = createRectangleFace(m_corner1, corner2);
    if (face.IsNull())
      return;

    m_previewShape = new AIS_Shape(face);

    // Semi-transparent blue for preview
    Handle(Prs3d_ShadingAspect) shadingAspect = new Prs3d_ShadingAspect();
    shadingAspect->SetColor(Quantity_NOC_CYAN1);
    shadingAspect->SetTransparency(0.5);
    m_previewShape->Attributes()->SetShadingAspect(shadingAspect);

    m_context->Display(m_previewShape, AIS_Shaded, 0, Standard_False);
    updateViewer();
  } catch (...) {
    // Rectangle too small
  }
}

void RectangleTool::finishRectangle(const gp_Pnt &corner2) {
  clearPreview();

  try {
    TopoDS_Face face = createRectangleFace(m_corner1, corner2);
    if (face.IsNull()) {
      emit statusMessage("Rectangle invalide (trop petit)");
      setState(State::Idle);
      return;
    }

    Handle(AIS_Shape) shape = new AIS_Shape(face);
    shape->SetColor(Quantity_NOC_STEELBLUE3);

    m_context->Display(shape, AIS_Shaded, 0, Standard_True);

    emit shapeCreated(face);
    emit statusMessage("Rectangle créé. Cliquez pour un nouveau rectangle.");

  } catch (...) {
    emit statusMessage("Erreur lors de la création du rectangle");
  }

  setState(State::Idle);
}

void RectangleTool::clearPreview() {
  if (!m_previewShape.IsNull() && !m_context.IsNull()) {
    m_context->Erase(m_previewShape, Standard_False);
    m_previewShape.Nullify();
    updateViewer();
  }
}

TopoDS_Face RectangleTool::createRectangleFace(const gp_Pnt &corner1,
                                               const gp_Pnt &corner2) {
  if (!m_sketchPlane) {
    return TopoDS_Face();
  }

  // Get the plane axes
  gp_Pln plane = m_sketchPlane->plane();
  gp_Ax3 ax3(plane.Position());
  gp_Dir xDir = ax3.XDirection();
  gp_Dir yDir = ax3.YDirection();

  // Calculate the 4 corners in 3D
  // corner1 and corner2 are already on the plane
  gp_Vec d = gp_Vec(corner1, corner2);

  // Project onto plane's local axes
  double dx = d.Dot(gp_Vec(xDir));
  double dy = d.Dot(gp_Vec(yDir));

  // Skip if too small
  if (std::abs(dx) < 1.0 || std::abs(dy) < 1.0) {
    return TopoDS_Face();
  }

  gp_Pnt p1 = corner1;
  gp_Pnt p2 = corner1.Translated(dx * gp_Vec(xDir));
  gp_Pnt p3 = corner2;
  gp_Pnt p4 = corner1.Translated(dy * gp_Vec(yDir));

  // Create edges
  TopoDS_Edge e1 = BRepBuilderAPI_MakeEdge(p1, p2).Edge();
  TopoDS_Edge e2 = BRepBuilderAPI_MakeEdge(p2, p3).Edge();
  TopoDS_Edge e3 = BRepBuilderAPI_MakeEdge(p3, p4).Edge();
  TopoDS_Edge e4 = BRepBuilderAPI_MakeEdge(p4, p1).Edge();

  // Create wire
  BRepBuilderAPI_MakeWire wireBuilder;
  wireBuilder.Add(e1);
  wireBuilder.Add(e2);
  wireBuilder.Add(e3);
  wireBuilder.Add(e4);

  if (!wireBuilder.IsDone()) {
    return TopoDS_Face();
  }

  TopoDS_Wire wire = wireBuilder.Wire();

  // Create face from wire
  BRepBuilderAPI_MakeFace faceBuilder(plane, wire);
  if (!faceBuilder.IsDone()) {
    return TopoDS_Face();
  }

  return faceBuilder.Face();
}
