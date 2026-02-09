#include "app/Application.h"
#include "app/MainWindow.h"

#include <QGuiApplication>
#include <QSurfaceFormat>
#include <cstdlib>

int main(int argc, char *argv[]) {
  // Platform detection and configuration
  // OpenCASCADE (OCCT) uses X11 native calls which don't work with native
  // Wayland. On Wayland systems, Qt will use XWayland when we force xcb
  // platform. This is the standard approach used by CAD applications like
  // FreeCAD.

  // Check if running on Wayland by looking at environment
  const char *waylandDisplay = std::getenv("WAYLAND_DISPLAY");
  const char *xdgSessionType = std::getenv("XDG_SESSION_TYPE");

  bool isWayland =
      (waylandDisplay != nullptr) ||
      (xdgSessionType != nullptr && std::string(xdgSessionType) == "wayland");

  // Check if user explicitly set a platform
  const char *qtPlatform = std::getenv("QT_QPA_PLATFORM");
  bool userSetPlatform = (qtPlatform != nullptr);

  // If Wayland and user didn't explicitly set platform, force xcb (XWayland)
  // This ensures OCCT's X11 calls work correctly
  if (isWayland && !userSetPlatform) {
    qputenv("QT_QPA_PLATFORM", "xcb");
    // Note: To use native Wayland in the future when OCCT gains support,
    // users can set QT_QPA_PLATFORM=wayland explicitly
  }

  // Use desktop OpenGL (not ANGLE or Software)
  qputenv("QT_OPENGL", "desktop");

  // Configuration OpenGL avant création de l'application
  QSurfaceFormat format;
  format.setDepthBufferSize(24);
  format.setStencilBufferSize(8);
  format.setSamples(4); // Antialiasing
  format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
  format.setRenderableType(QSurfaceFormat::OpenGL);
  format.setVersion(4, 5); // OpenGL 4.5
  format.setProfile(QSurfaceFormat::CoreProfile);
  QSurfaceFormat::setDefaultFormat(format);

  // Création de l'application
  Application app(argc, argv);
  app.initialize();

  // Création et affichage de la fenêtre principale
  MainWindow mainWindow;
  mainWindow.show();

  return app.exec();
}
