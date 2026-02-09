#ifndef CIRCLETOOL_H
#define CIRCLETOOL_H

#include "SketchTool.h"
#include <AIS_Shape.hxx>
#include <gp_Circ.hxx>
#include <gp_Pnt.hxx>

/**
 * @brief Outil pour dessiner des cercles
 *
 * Crée une face circulaire définie par un centre et un rayon.
 */
class CircleTool : public SketchTool {
  Q_OBJECT

public:
  explicit CircleTool(Handle(AIS_InteractiveContext) context,
                      SketchPlane *sketchPlane, QObject *parent = nullptr);
  ~CircleTool() override;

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
  void updatePreview(const gp_Pnt &pointOnCircle);
  void createCircle(const gp_Pnt &pointOnCircle);
  void clearPreview();

  gp_Pnt m_center;                  // Center of the circle
  Handle(AIS_Shape) m_previewShape; // Preview circle
};

#endif // CIRCLETOOL_H
