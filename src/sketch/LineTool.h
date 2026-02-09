#ifndef LINETOOL_H
#define LINETOOL_H

#include "SketchTool.h"
#include <AIS_Shape.hxx>
#include <gp_Pnt.hxx>
#include <vector>

/**
 * @brief Outil pour dessiner des lignes
 *
 * Permet de dessiner une série de lignes connectées.
 * Double-clic ou Escape pour terminer.
 */
class LineTool : public SketchTool {
  Q_OBJECT

public:
  explicit LineTool(Handle(AIS_InteractiveContext) context,
                    SketchPlane *sketchPlane, QObject *parent = nullptr);
  ~LineTool() override;

  // === Events ===
  void onMousePress(const gp_Pnt &point, int button) override;
  void onMouseMove(const gp_Pnt &point) override;
  void onMouseRelease(const gp_Pnt &point, int button) override;
  void onKeyPress(int key) override;

  // === Tool Control ===
  void activate() override;
  void deactivate() override;
  void cancel() override;
  void reset() override;

private:
  void addPoint(const gp_Pnt &point);
  void updatePreview(const gp_Pnt &currentPoint);
  void finishLine();
  void clearPreview();
  void createEdge(const gp_Pnt &p1, const gp_Pnt &p2);

  std::vector<gp_Pnt> m_points;                     // Points already clicked
  gp_Pnt m_lastPoint;                               // Last confirmed point
  Handle(AIS_Shape) m_previewShape;                 // Preview line being drawn
  std::vector<Handle(AIS_Shape)> m_committedShapes; // Lines already drawn
};

#endif // LINETOOL_H
