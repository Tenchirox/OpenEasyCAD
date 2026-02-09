#include "SnapEngine.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRep_Tool.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <GeomAPI_ProjectPointOnCurve.hxx>
#include <Geom_Circle.hxx>
#include <SelectMgr_EntityOwner.hxx>
#include <StdSelect_BRepOwner.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>
#include <gp_Circ.hxx>

SnapEngine::SnapEngine(const Handle(AIS_InteractiveContext) & context)
    : m_context(context), m_tolerancePx(15.0),
      m_enabledSnaps(static_cast<size_t>(SnapType::Grid) + 1, true) {}

bool SnapEngine::snap(const Graphic3d_Vec2i &mousePos, gp_Pnt &snapPoint,
                      QString &snapTypeStr) {
  if (m_context.IsNull() || m_view.IsNull()) {
    return false;
  }

  // Effectuer la détection sous le curseur
  m_context->MoveTo(mousePos.x(), mousePos.y(), m_view, Standard_False);

  bool found = false;

  // Priorité: Vertex > Midpoint > Center > Edge
  if (isSnapEnabled(SnapType::Vertex)) {
    snapPoint = snapToVertex(mousePos, found);
    if (found) {
      snapTypeStr = "Sommet";
      return true;
    }
  }

  if (isSnapEnabled(SnapType::Midpoint)) {
    snapPoint = snapToMidpoint(mousePos, found);
    if (found) {
      snapTypeStr = "Milieu";
      return true;
    }
  }

  if (isSnapEnabled(SnapType::Center)) {
    snapPoint = snapToCenter(mousePos, found);
    if (found) {
      snapTypeStr = "Centre";
      return true;
    }
  }

  if (isSnapEnabled(SnapType::Edge)) {
    snapPoint = snapToEdge(mousePos, found);
    if (found) {
      snapTypeStr = "Sur arête";
      return true;
    }
  }

  snapTypeStr = "";
  return false;
}

gp_Pnt SnapEngine::snapToVertex(const Graphic3d_Vec2i &mousePos, bool &found) {
  found = false;

  if (!m_context->HasDetected()) {
    return gp_Pnt();
  }

  Handle(SelectMgr_EntityOwner) owner = m_context->DetectedOwner();
  Handle(StdSelect_BRepOwner) brepOwner =
      Handle(StdSelect_BRepOwner)::DownCast(owner);

  if (brepOwner.IsNull()) {
    return gp_Pnt();
  }

  TopoDS_Shape shape = brepOwner->Shape();

  if (shape.ShapeType() == TopAbs_VERTEX) {
    found = true;
    return BRep_Tool::Pnt(TopoDS::Vertex(shape));
  }

  return gp_Pnt();
}

gp_Pnt SnapEngine::snapToMidpoint(const Graphic3d_Vec2i &mousePos,
                                  bool &found) {
  found = false;

  if (!m_context->HasDetected()) {
    return gp_Pnt();
  }

  Handle(SelectMgr_EntityOwner) owner = m_context->DetectedOwner();
  Handle(StdSelect_BRepOwner) brepOwner =
      Handle(StdSelect_BRepOwner)::DownCast(owner);

  if (brepOwner.IsNull()) {
    return gp_Pnt();
  }

  TopoDS_Shape shape = brepOwner->Shape();

  if (shape.ShapeType() == TopAbs_EDGE) {
    TopoDS_Edge edge = TopoDS::Edge(shape);
    BRepAdaptor_Curve curve(edge);

    // Paramètres de début et fin
    Standard_Real uFirst = curve.FirstParameter();
    Standard_Real uLast = curve.LastParameter();

    // Paramètre du milieu
    Standard_Real uMid = (uFirst + uLast) / 2.0;
    gp_Pnt midPoint = curve.Value(uMid);

    // Vérifier si le curseur est proche du milieu
    double dist = distanceToMouse(midPoint, mousePos);
    if (dist <= m_tolerancePx) {
      found = true;
      return midPoint;
    }
  }

  return gp_Pnt();
}

gp_Pnt SnapEngine::snapToEdge(const Graphic3d_Vec2i &mousePos, bool &found) {
  found = false;

  if (!m_context->HasDetected()) {
    return gp_Pnt();
  }

  Handle(SelectMgr_EntityOwner) owner = m_context->DetectedOwner();
  Handle(StdSelect_BRepOwner) brepOwner =
      Handle(StdSelect_BRepOwner)::DownCast(owner);

  if (brepOwner.IsNull()) {
    return gp_Pnt();
  }

  TopoDS_Shape shape = brepOwner->Shape();

  if (shape.ShapeType() == TopAbs_EDGE) {
    TopoDS_Edge edge = TopoDS::Edge(shape);

    // Convertir position souris en coordonnées 3D
    Standard_Real x, y, z;
    m_view->Convert(mousePos.x(), mousePos.y(), x, y, z);
    gp_Pnt mouseWorld(x, y, z);

    // Projeter sur la courbe
    BRepAdaptor_Curve curve(edge);
    Handle(Geom_Curve) geomCurve = curve.Curve().Curve();

    if (!geomCurve.IsNull()) {
      GeomAPI_ProjectPointOnCurve projector(mouseWorld, geomCurve);
      if (projector.NbPoints() > 0) {
        found = true;
        return projector.NearestPoint();
      }
    }
  }

  return gp_Pnt();
}

gp_Pnt SnapEngine::snapToCenter(const Graphic3d_Vec2i &mousePos, bool &found) {
  found = false;

  if (!m_context->HasDetected()) {
    return gp_Pnt();
  }

  Handle(SelectMgr_EntityOwner) owner = m_context->DetectedOwner();
  Handle(StdSelect_BRepOwner) brepOwner =
      Handle(StdSelect_BRepOwner)::DownCast(owner);

  if (brepOwner.IsNull()) {
    return gp_Pnt();
  }

  TopoDS_Shape shape = brepOwner->Shape();

  if (shape.ShapeType() == TopAbs_EDGE) {
    TopoDS_Edge edge = TopoDS::Edge(shape);
    BRepAdaptor_Curve curve(edge);

    // Vérifier si c'est un cercle ou un arc
    if (curve.GetType() == GeomAbs_Circle) {
      gp_Circ circle = curve.Circle();
      gp_Pnt center = circle.Location();

      double dist = distanceToMouse(center, mousePos);
      if (dist <= m_tolerancePx * 2) { // Tolérance plus large pour les centres
        found = true;
        return center;
      }
    }
  }

  return gp_Pnt();
}

void SnapEngine::setSnapEnabled(SnapType type, bool enabled) {
  size_t index = static_cast<size_t>(type);
  if (index < m_enabledSnaps.size()) {
    m_enabledSnaps[index] = enabled;
  }
}

bool SnapEngine::isSnapEnabled(SnapType type) const {
  size_t index = static_cast<size_t>(type);
  return index < m_enabledSnaps.size() && m_enabledSnaps[index];
}

double SnapEngine::distanceToMouse(const gp_Pnt &pt3d,
                                   const Graphic3d_Vec2i &mousePos) const {
  // Projeter le point 3D en coordonnées écran
  Standard_Integer px, py;
  m_view->Convert(pt3d.X(), pt3d.Y(), pt3d.Z(), px, py);

  double dx = px - mousePos.x();
  double dy = py - mousePos.y();
  return std::sqrt(dx * dx + dy * dy);
}
