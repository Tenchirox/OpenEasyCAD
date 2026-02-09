#ifndef PUSHPULLTOOL_H
#define PUSHPULLTOOL_H

#include <AIS_InteractiveContext.hxx>
#include <AIS_Shape.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <V3d_View.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

/**
 * @brief Outil de modélisation Push-Pull style SketchUp
 *
 * Permet de sélectionner une face plane et de l'extruder dynamiquement
 * pour ajouter (Fuse) ou soustraire (Cut) de la matière.
 */
class PushPullTool {
public:
  enum class State { Idle, FaceSelected, Dragging };

  explicit PushPullTool(const Handle(AIS_InteractiveContext) & context);
  ~PushPullTool();

  /**
   * @brief Démarre l'opération Push-Pull sur la face sélectionnée
   */
  bool startOperation(const TopoDS_Face &face, const gp_Pnt &startPoint);

  /**
   * @brief Met à jour la prévisualisation pendant le drag
   */
  void updatePreview(const gp_Pnt &currentPoint);

  /**
   * @brief Termine l'opération et applique le booléen
   * @return Le nouveau shape résultant
   */
  TopoDS_Shape finishOperation();

  /**
   * @brief Annule l'opération en cours
   */
  void cancelOperation();

  /**
   * @brief Définit le shape de base à modifier
   */
  void setBaseShape(const TopoDS_Shape &shape) { m_baseShape = shape; }
  TopoDS_Shape baseShape() const { return m_baseShape; }

  /**
   * @brief État courant de l'outil
   */
  State state() const { return m_state; }

  /**
   * @brief Vue courante pour les projections
   */
  void setView(const Handle(V3d_View) & view) { m_view = view; }

  /**
   * @brief Distance d'extrusion courante
   */
  double currentDistance() const { return m_extrusionDistance; }

private:
  gp_Dir computeFaceNormal(const TopoDS_Face &face) const;
  TopoDS_Shape createPrism(const TopoDS_Face &face, double distance) const;
  TopoDS_Shape applyBoolean(const TopoDS_Shape &base, const TopoDS_Shape &tool,
                            bool isFuse) const;
  TopoDS_Shape cleanupTopology(const TopoDS_Shape &shape) const;
  double projectDistanceOnNormal(const gp_Pnt &from, const gp_Pnt &to) const;

  Handle(AIS_InteractiveContext) m_context;
  Handle(V3d_View) m_view;
  Handle(AIS_Shape) m_previewShape;

  TopoDS_Shape m_baseShape;
  TopoDS_Face m_selectedFace;
  gp_Dir m_faceNormal;
  gp_Pnt m_startPoint;
  double m_extrusionDistance;
  State m_state;
};

#endif // PUSHPULLTOOL_H
