#include "PushPullTool.h"

#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRep_Tool.hxx>
#include <GeomLProp_SLProps.hxx>
#include <Geom_Plane.hxx>
#include <Geom_Surface.hxx>
#include <Graphic3d_MaterialAspect.hxx>
#include <Quantity_Color.hxx>
#include <ShapeUpgrade_UnifySameDomain.hxx>
#include <gp_Vec.hxx>

PushPullTool::PushPullTool(const Handle(AIS_InteractiveContext) & context)
    : m_context(context), m_extrusionDistance(0.0), m_state(State::Idle) {}

PushPullTool::~PushPullTool() { cancelOperation(); }

bool PushPullTool::startOperation(const TopoDS_Face &face,
                                  const gp_Pnt &startPoint) {
  // Vérifier que la face est plane
  BRepAdaptor_Surface surface(face);
  if (surface.GetType() != GeomAbs_Plane) {
    return false; // Push-Pull uniquement sur faces planes
  }

  m_selectedFace = face;
  m_startPoint = startPoint;
  m_faceNormal = computeFaceNormal(face);
  m_extrusionDistance = 0.0;
  m_state = State::FaceSelected;

  return true;
}

void PushPullTool::updatePreview(const gp_Pnt &currentPoint) {
  if (m_state == State::Idle) {
    return;
  }

  m_state = State::Dragging;
  m_extrusionDistance = projectDistanceOnNormal(m_startPoint, currentPoint);

  // Créer le prisme de prévisualisation
  if (std::abs(m_extrusionDistance) > 0.001) {
    TopoDS_Shape prism = createPrism(m_selectedFace, m_extrusionDistance);

    if (!prism.IsNull()) {
      // Supprimer l'ancienne prévisualisation
      if (!m_previewShape.IsNull()) {
        m_context->Remove(m_previewShape, Standard_False);
      }

      // Créer la nouvelle prévisualisation
      m_previewShape = new AIS_Shape(prism);
      m_previewShape->SetColor(Quantity_NOC_YELLOW);
      m_previewShape->SetTransparency(0.6);
      m_context->Display(m_previewShape, Standard_True);
    }
  }
}

TopoDS_Shape PushPullTool::finishOperation() {
  if (m_state != State::Dragging || m_baseShape.IsNull()) {
    cancelOperation();
    return m_baseShape;
  }

  // Supprimer la prévisualisation
  if (!m_previewShape.IsNull()) {
    m_context->Remove(m_previewShape, Standard_True);
    m_previewShape.Nullify();
  }

  // Créer le prisme final
  TopoDS_Shape prism = createPrism(m_selectedFace, m_extrusionDistance);
  if (prism.IsNull()) {
    m_state = State::Idle;
    return m_baseShape;
  }

  // Appliquer l'opération booléenne
  bool isFuse = m_extrusionDistance > 0; // Positif = extrusion vers l'extérieur
  TopoDS_Shape result = applyBoolean(m_baseShape, prism, isFuse);

  // Nettoyer la topologie
  if (!result.IsNull()) {
    result = cleanupTopology(result);
  }

  m_state = State::Idle;
  return result.IsNull() ? m_baseShape : result;
}

void PushPullTool::cancelOperation() {
  if (!m_previewShape.IsNull()) {
    m_context->Remove(m_previewShape, Standard_False);
    m_previewShape.Nullify();
  }
  m_state = State::Idle;
  m_extrusionDistance = 0.0;
}

gp_Dir PushPullTool::computeFaceNormal(const TopoDS_Face &face) const {
  BRepAdaptor_Surface surface(face);

  // Point milieu de la surface
  Standard_Real uMid =
      (surface.FirstUParameter() + surface.LastUParameter()) / 2.0;
  Standard_Real vMid =
      (surface.FirstVParameter() + surface.LastVParameter()) / 2.0;

  // Propriétés locales de surface
  GeomLProp_SLProps props(surface.Surface().Surface(), uMid, vMid, 1,
                          Precision::Confusion());

  if (props.IsNormalDefined()) {
    gp_Dir normal = props.Normal();

    // Inverser si la face est orientée "Reversed"
    if (face.Orientation() == TopAbs_REVERSED) {
      normal.Reverse();
    }
    return normal;
  }

  // Fallback: normale Z
  return gp_Dir(0, 0, 1);
}

TopoDS_Shape PushPullTool::createPrism(const TopoDS_Face &face,
                                       double distance) const {
  try {
    gp_Vec extrusionVec(m_faceNormal);
    extrusionVec.Scale(distance);

    BRepPrimAPI_MakePrism maker(face, extrusionVec);
    if (maker.IsDone()) {
      return maker.Shape();
    }
  } catch (...) {
    // Gestion silencieuse des erreurs
  }
  return TopoDS_Shape();
}

TopoDS_Shape PushPullTool::applyBoolean(const TopoDS_Shape &base,
                                        const TopoDS_Shape &tool,
                                        bool isFuse) const {
  try {
    if (isFuse) {
      BRepAlgoAPI_Fuse fuser(base, tool);
      if (fuser.IsDone()) {
        return fuser.Shape();
      }
    } else {
      BRepAlgoAPI_Cut cutter(base, tool);
      if (cutter.IsDone()) {
        return cutter.Shape();
      }
    }
  } catch (...) {
    // Gestion silencieuse des erreurs
  }
  return TopoDS_Shape();
}

TopoDS_Shape PushPullTool::cleanupTopology(const TopoDS_Shape &shape) const {
  try {
    // Unification des faces coplanaires et arêtes collinéaires
    ShapeUpgrade_UnifySameDomain unifier(shape);
    unifier.Build();
    if (unifier.Shape().IsNull()) {
      return shape;
    }
    return unifier.Shape();
  } catch (...) {
    return shape;
  }
}

double PushPullTool::projectDistanceOnNormal(const gp_Pnt &from,
                                             const gp_Pnt &to) const {
  gp_Vec displacement(from, to);
  // Projection du vecteur déplacement sur la normale
  return displacement.Dot(gp_Vec(m_faceNormal));
}
