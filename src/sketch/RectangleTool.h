#ifndef RECTANGLETOOL_H
#define RECTANGLETOOL_H

#include "SketchTool.h"
#include <AIS_Shape.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Pnt.hxx>

/**
 * @brief Outil pour dessiner des rectangles
 *
 * Crée une face rectangulaire à partir de deux coins opposés.
 * Cette face peut ensuite être extrudée avec Push-Pull.
 */
class RectangleTool : public SketchTool {
  Q_OBJECT

public:
  explicit RectangleTool(Handle(AIS_InteractiveContext) context,
                         SketchPlane *sketchPlane, QObject *parent = nullptr);
  ~RectangleTool() override;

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
  void updatePreview(const gp_Pnt &corner2);
  void finishRectangle(const gp_Pnt &corner2);
  void clearPreview();
  TopoDS_Face createRectangleFace(const gp_Pnt &corner1, const gp_Pnt &corner2);

  gp_Pnt m_corner1;                 // First corner
  Handle(AIS_Shape) m_previewShape; // Preview rectangle
};

#endif // RECTANGLETOOL_H
