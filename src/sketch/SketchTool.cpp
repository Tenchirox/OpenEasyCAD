// OCCT headers first
#include <TopoDS_Shape.hxx>

// Undef X11 macros
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif

#include "SketchPlane.h"
#include "SketchTool.h"

SketchTool::SketchTool(Handle(AIS_InteractiveContext) context,
                       SketchPlane *sketchPlane, QObject *parent)
    : QObject(parent), m_context(context), m_sketchPlane(sketchPlane),
      m_state(State::Idle), m_active(false) {}

void SketchTool::activate() {
  m_active = true;
  m_state = State::Idle;
  emit stateChanged(m_state);
}

void SketchTool::deactivate() {
  cancel();
  m_active = false;
}

void SketchTool::cancel() {
  m_state = State::Idle;
  emit stateChanged(m_state);
}

void SketchTool::reset() {
  m_state = State::Idle;
  emit stateChanged(m_state);
}

void SketchTool::setState(State state) {
  m_state = state;
  emit stateChanged(state);
}

gp_Pnt SketchTool::snapPoint(const gp_Pnt &point) const {
  if (m_sketchPlane) {
    // First project onto the sketch plane
    gp_Pnt projected = m_sketchPlane->projectOnPlane(point);
    // Then snap to grid if enabled
    return m_sketchPlane->snapToGrid(projected);
  }
  return point;
}

void SketchTool::updateViewer() {
  if (!m_context.IsNull()) {
    m_context->UpdateCurrentViewer();
  }
}
