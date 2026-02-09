#ifndef SNAPENGINE_H
#define SNAPENGINE_H

// OCCT headers first
#include <AIS_InteractiveContext.hxx>
#include <Graphic3d_Vec2.hxx>
#include <V3d_View.hxx>
#include <gp_Pnt.hxx>

// Undefine X11 macros that conflict with Qt and our enum
// These must be undefined BEFORE Qt headers and before our enum that uses
// "None"
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif

// Qt headers
#include <QString>

// STL
#include <vector>

/**
 * @brief Moteur de magnétisme géométrique (Snapping)
 *
 * Détecte et projette le curseur sur les éléments topologiques remarquables:
 * - Sommets (Vertex)
 * - Points milieux d'arêtes
 * - Arêtes (point le plus proche)
 * - Centres de cercles/arcs
 */
class SnapEngine {
public:
  enum class SnapType {
    NoSnap, // Renamed from "None" to avoid X11 macro conflict
    Vertex,
    Midpoint,
    Edge,
    Center,
    Intersection,
    Perpendicular,
    Grid
  };

  explicit SnapEngine(const Handle(AIS_InteractiveContext) & context);
  ~SnapEngine() = default;

  /**
   * @brief Effectue le snapping pour une position souris
   * @param mousePos Position souris en pixels
   * @param snapPoint Point 3D après snapping (sortie)
   * @param snapTypeStr Description textuelle du type de snap
   * @return true si un snap a été trouvé
   */
  bool snap(const Graphic3d_Vec2i &mousePos, gp_Pnt &snapPoint,
            QString &snapTypeStr);

  /**
   * @brief Active/désactive les types de snap
   */
  void setSnapEnabled(SnapType type, bool enabled);
  bool isSnapEnabled(SnapType type) const;

  /**
   * @brief Rayon de tolérance en pixels
   */
  void setTolerance(double tolerancePx) { m_tolerancePx = tolerancePx; }
  double tolerance() const { return m_tolerancePx; }

  /**
   * @brief Vue courante pour les projections
   */
  void setView(const Handle(V3d_View) & view) { m_view = view; }

private:
  gp_Pnt snapToVertex(const Graphic3d_Vec2i &mousePos, bool &found);
  gp_Pnt snapToMidpoint(const Graphic3d_Vec2i &mousePos, bool &found);
  gp_Pnt snapToEdge(const Graphic3d_Vec2i &mousePos, bool &found);
  gp_Pnt snapToCenter(const Graphic3d_Vec2i &mousePos, bool &found);

  gp_Pnt projectToScreen(const gp_Pnt &pt3d) const;
  double distanceToMouse(const gp_Pnt &pt3d,
                         const Graphic3d_Vec2i &mousePos) const;

  Handle(AIS_InteractiveContext) m_context;
  Handle(V3d_View) m_view;
  double m_tolerancePx;
  std::vector<bool> m_enabledSnaps;
};

#endif // SNAPENGINE_H
