// OCCT headers first
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRep_Builder.hxx>
#include <Geom_Line.hxx>
#include <Prs3d_LineAspect.hxx>
#include <Quantity_Color.hxx>
#include <TopoDS_Compound.hxx>

// Undef X11 macros
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif

#include "SketchPlane.h"
#include <cmath>

SketchPlane::SketchPlane(Handle(AIS_InteractiveContext) context,
                         QObject *parent)
    : QObject(parent), m_context(context), m_plane(gp::XOY()),
      m_gridSpacing(10.0), m_gridSize(500.0), m_gridVisible(true),
      m_gridSnapEnabled(true) {}

SketchPlane::~SketchPlane() { erase(); }

void SketchPlane::setPlane(const gp_Pln &plane) {
  m_plane = plane;
  update();
  emit planeChanged();
}

void SketchPlane::setXYPlane(double z) {
  m_plane = gp_Pln(gp_Pnt(0, 0, z), gp_Dir(0, 0, 1));
  update();
  emit planeChanged();
}

void SketchPlane::setXZPlane(double y) {
  m_plane = gp_Pln(gp_Pnt(0, y, 0), gp_Dir(0, 1, 0));
  update();
  emit planeChanged();
}

void SketchPlane::setYZPlane(double x) {
  m_plane = gp_Pln(gp_Pnt(x, 0, 0), gp_Dir(1, 0, 0));
  update();
  emit planeChanged();
}

void SketchPlane::setGridSpacing(double spacing) {
  m_gridSpacing = spacing;
  update();
  emit gridChanged();
}

void SketchPlane::setGridSize(double size) {
  m_gridSize = size;
  update();
  emit gridChanged();
}

void SketchPlane::showGrid(bool show) {
  m_gridVisible = show;
  if (show) {
    display();
  } else {
    erase();
  }
  emit gridChanged();
}

void SketchPlane::enableGridSnap(bool enable) { m_gridSnapEnabled = enable; }

gp_Pnt SketchPlane::snapToGrid(const gp_Pnt &point) const {
  if (!m_gridSnapEnabled) {
    return point;
  }

  // Project point onto plane first
  gp_Pnt projected = projectOnPlane(point);

  // Get local coordinates on the plane
  gp_Ax3 ax3(m_plane.Position());
  gp_Trsf toLocal;
  toLocal.SetTransformation(ax3, gp_Ax3());

  gp_Pnt localPt = projected.Transformed(toLocal);

  // Snap to grid
  double snappedU = std::round(localPt.X() / m_gridSpacing) * m_gridSpacing;
  double snappedV = std::round(localPt.Y() / m_gridSpacing) * m_gridSpacing;

  // Transform back to world coordinates
  gp_Pnt snappedLocal(snappedU, snappedV, 0);
  gp_Trsf toWorld = toLocal.Inverted();

  return snappedLocal.Transformed(toWorld);
}

gp_Pnt SketchPlane::projectOnPlane(const gp_Pnt &point) const {
  // Project point onto the plane along the plane normal
  gp_Vec normal(m_plane.Axis().Direction());
  gp_Pnt planeOrigin = m_plane.Location();

  gp_Vec toPoint(planeOrigin, point);
  double distance = toPoint.Dot(normal);

  return point.Translated(-distance * normal);
}

void SketchPlane::display() {
  if (m_context.IsNull())
    return;

  if (m_gridVisible) {
    createGridShape();
    createAxesIndicator();

    if (!m_gridShape.IsNull()) {
      m_context->Display(m_gridShape, Standard_False);
    }
    if (!m_axesShape.IsNull()) {
      m_context->Display(m_axesShape, Standard_False);
    }
    m_context->UpdateCurrentViewer();
  }
}

void SketchPlane::erase() {
  if (m_context.IsNull())
    return;

  if (!m_gridShape.IsNull()) {
    m_context->Erase(m_gridShape, Standard_False);
    m_gridShape.Nullify();
  }
  if (!m_axesShape.IsNull()) {
    m_context->Erase(m_axesShape, Standard_False);
    m_axesShape.Nullify();
  }
  m_context->UpdateCurrentViewer();
}

void SketchPlane::update() {
  erase();
  if (m_gridVisible) {
    display();
  }
}

void SketchPlane::createGridShape() {
  if (m_context.IsNull())
    return;

  TopoDS_Compound compound;
  BRep_Builder builder;
  builder.MakeCompound(compound);

  gp_Ax3 ax3(m_plane.Position());
  gp_Dir xDir = ax3.XDirection();
  gp_Dir yDir = ax3.YDirection();
  gp_Pnt origin = m_plane.Location();

  double halfSize = m_gridSize / 2.0;
  int numLines = static_cast<int>(m_gridSize / m_gridSpacing);

  // Create grid lines along X direction
  for (int i = -numLines / 2; i <= numLines / 2; ++i) {
    double offset = i * m_gridSpacing;
    gp_Pnt p1 =
        origin.Translated(offset * gp_Vec(yDir) - halfSize * gp_Vec(xDir));
    gp_Pnt p2 =
        origin.Translated(offset * gp_Vec(yDir) + halfSize * gp_Vec(xDir));

    try {
      TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(p1, p2).Edge();
      builder.Add(compound, edge);
    } catch (...) {
      // Skip degenerate edges
    }
  }

  // Create grid lines along Y direction
  for (int i = -numLines / 2; i <= numLines / 2; ++i) {
    double offset = i * m_gridSpacing;
    gp_Pnt p1 =
        origin.Translated(offset * gp_Vec(xDir) - halfSize * gp_Vec(yDir));
    gp_Pnt p2 =
        origin.Translated(offset * gp_Vec(xDir) + halfSize * gp_Vec(yDir));

    try {
      TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(p1, p2).Edge();
      builder.Add(compound, edge);
    } catch (...) {
      // Skip degenerate edges
    }
  }

  m_gridShape = new AIS_Shape(compound);

  // Style: thin gray lines
  Handle(Prs3d_LineAspect) lineAspect =
      new Prs3d_LineAspect(Quantity_NOC_GRAY50, Aspect_TOL_SOLID, 0.5);
  m_gridShape->Attributes()->SetWireAspect(lineAspect);
  m_gridShape->SetDisplayMode(AIS_WireFrame);
}

void SketchPlane::createAxesIndicator() {
  if (m_context.IsNull())
    return;

  TopoDS_Compound compound;
  BRep_Builder builder;
  builder.MakeCompound(compound);

  gp_Pnt origin = m_plane.Location();
  double axisLength = m_gridSpacing * 5; // 5 grid units

  // X axis (red) - use plane's X direction
  gp_Ax3 ax3(m_plane.Position());
  gp_Pnt xEnd = origin.Translated(axisLength * gp_Vec(ax3.XDirection()));
  try {
    TopoDS_Edge xEdge = BRepBuilderAPI_MakeEdge(origin, xEnd).Edge();
    builder.Add(compound, xEdge);
  } catch (...) {
  }

  // Y axis (green) - use plane's Y direction
  gp_Pnt yEnd = origin.Translated(axisLength * gp_Vec(ax3.YDirection()));
  try {
    TopoDS_Edge yEdge = BRepBuilderAPI_MakeEdge(origin, yEnd).Edge();
    builder.Add(compound, yEdge);
  } catch (...) {
  }

  m_axesShape = new AIS_Shape(compound);

  // Bold colored lines for axes
  Handle(Prs3d_LineAspect) lineAspect =
      new Prs3d_LineAspect(Quantity_NOC_RED, Aspect_TOL_SOLID, 2.0);
  m_axesShape->Attributes()->SetWireAspect(lineAspect);
  m_axesShape->SetDisplayMode(AIS_WireFrame);
}

bool SketchPlane::intersectRay(const gp_Lin &ray, gp_Pnt &intersection) const {
  gp_Dir rayDir = ray.Direction();
  gp_Dir planeDir = m_plane.Axis().Direction();

  double dot = rayDir.Dot(planeDir);

  // Check if ray is parallel to plane
  if (std::abs(dot) < 1e-6) {
    return false;
  }

  gp_Pnt rayLoc = ray.Location();
  gp_Pnt planeLoc = m_plane.Location();

  gp_Vec p0p(rayLoc, planeLoc);
  double t = p0p.Dot(planeDir) / dot;

  // Calculate intersection point
  intersection = rayLoc.Translated(gp_Vec(rayDir) * t);
  return true;
}
