#include "CircleTool.h"
#include "SketchPlane.h"

#include <AIS_InteractiveContext.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <GC_MakeCircle.hxx>
#include <Prs3d_LineAspect.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Wire.hxx>

CircleTool::CircleTool(Handle(AIS_InteractiveContext) context,
                       SketchPlane *sketchPlane, QObject *parent)
    : SketchTool(context, sketchPlane, parent), m_previewShape(nullptr) {}

CircleTool::~CircleTool() { clearPreview(); }

void CircleTool::activate() {
  SketchTool::activate();
  emit statusMessage("Cercle: Cliquez pour définir le centre");
}

void CircleTool::deactivate() {
  SketchTool::deactivate();
  clearPreview();
}

void CircleTool::cancel() {
  if (m_state == State::Drawing) {
    reset();
    emit statusMessage("Cercle: Annulé. Cliquez pour définir le centre");
  } else {
    deactivate();
  }
}

void CircleTool::reset() {
  clearPreview();
  m_state = State::Idle;
}

void CircleTool::onMousePress(const gp_Pnt &point, int button) {
  if (button != Qt::LeftButton)
    return;

  // Snap to grid or existing geometry
  gp_Pnt snappedPoint = snapPoint(point);

  if (m_state == State::Idle) {
    m_center = snappedPoint;
    m_state = State::Drawing;
    emit statusMessage(
        "Cercle: Déplacez pour définir le rayon, cliquez pour terminer");
  } else if (m_state == State::Drawing) {
    createCircle(snappedPoint);
    reset();
    emit statusMessage("Cercle: Terminé. Cliquez pour un nouveau cercle");
  }
}

void CircleTool::onMouseMove(const gp_Pnt &point) {
  if (m_state == State::Drawing) {
    gp_Pnt snappedPoint = snapPoint(point);
    updatePreview(snappedPoint);
  }
}

void CircleTool::onMouseRelease(const gp_Pnt &point, int button) {
  // Not used for Circle currently (click-click workflow)
}

void CircleTool::onKeyPress(int key) {
  if (key == Qt::Key_Escape) {
    cancel();
  }
}

void CircleTool::updatePreview(const gp_Pnt &pointOnCircle) {
  clearPreview();

  // Avoid zero radius
  if (m_center.Distance(pointOnCircle) < Precision::Confusion()) {
    return;
  }

  try {
    // Create connection circle on the active plane
    gp_Circ circ(gp_Ax2(m_center, m_sketchPlane->plane().Axis().Direction()),
                 m_center.Distance(pointOnCircle));
    TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(circ);

    m_previewShape = new AIS_Shape(edge);

    // Style: Dashed line
    Handle(Prs3d_LineAspect) aspect =
        new Prs3d_LineAspect(Quantity_NOC_YELLOW, Aspect_TOL_DASH, 1.0);
    m_previewShape->Attributes()->SetWireAspect(aspect);

    m_context->Display(m_previewShape, Standard_True);
  } catch (...) {
    // Ignore construction errors
  }
}

void CircleTool::createCircle(const gp_Pnt &pointOnCircle) {
  if (m_center.Distance(pointOnCircle) < Precision::Confusion()) {
    emit statusMessage("Rayon nul !");
    return;
  }

  try {
    gp_Dir normal = m_sketchPlane->plane().Axis().Direction();
    gp_Circ circ(gp_Ax2(m_center, normal), m_center.Distance(pointOnCircle));

    TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(circ);
    TopoDS_Wire wire = BRepBuilderAPI_MakeWire(edge);
    TopoDS_Face face = BRepBuilderAPI_MakeFace(wire);

    Handle(AIS_Shape) aisShape = new AIS_Shape(face);

    // Set material for the face
    aisShape->SetMaterial(Graphic3d_NOM_PLASTIC);
    aisShape->SetColor(Quantity_NOC_AZURE);

    m_context->Display(aisShape, Standard_True);
    emit statusMessage("Cercle créé");
  } catch (...) {
    emit statusMessage("Erreur lors de la création du cercle");
  }
}

void CircleTool::clearPreview() {
  if (!m_previewShape.IsNull()) {
    m_context->Remove(m_previewShape, Standard_True);
    m_previewShape.Nullify();
  }
}
