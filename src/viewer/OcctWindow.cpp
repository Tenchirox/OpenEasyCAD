#include "OcctWindow.h"

IMPLEMENT_STANDARD_RTTIEXT(OcctWindow, Aspect_Window)

OcctWindow::OcctWindow(const Handle(Aspect_DisplayConnection) & theConnection,
                       const unsigned long theWinId)
    : m_connection(theConnection), m_winId(theWinId), m_width(1), m_height(1) {}

Aspect_Drawable OcctWindow::NativeHandle() const {
  return static_cast<Aspect_Drawable>(m_winId);
}

Aspect_Drawable OcctWindow::NativeParentHandle() const { return 0; }

Standard_Boolean OcctWindow::IsMapped() const { return Standard_True; }

Standard_Boolean OcctWindow::DoMapping() const { return Standard_True; }

void OcctWindow::Map() const {
  // Rien à faire - géré par Qt
}

void OcctWindow::Unmap() const {
  // Rien à faire - géré par Qt
}

Aspect_TypeOfResize OcctWindow::DoResize() { return Aspect_TOR_UNKNOWN; }

void OcctWindow::Position(Standard_Integer &theX1, Standard_Integer &theY1,
                          Standard_Integer &theX2,
                          Standard_Integer &theY2) const {
  theX1 = 0;
  theY1 = 0;
  theX2 = m_width;
  theY2 = m_height;
}

void OcctWindow::Size(Standard_Integer &theWidth,
                      Standard_Integer &theHeight) const {
  theWidth = m_width;
  theHeight = m_height;
}

void OcctWindow::UpdateSize(int theWidth, int theHeight) {
  m_width = theWidth > 0 ? theWidth : 1;
  m_height = theHeight > 0 ? theHeight : 1;
}

Standard_Real OcctWindow::Ratio() const {
  return (m_height > 0) ? static_cast<Standard_Real>(m_width) / m_height : 1.0;
}
