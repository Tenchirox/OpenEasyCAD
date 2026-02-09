#include "Application.h"

Application::Application(int &argc, char **argv) : QApplication(argc, argv) {
  setApplicationName("OpenEasyCad");
  setApplicationVersion("1.0.0");
  setOrganizationName("OpenEasyCad");
}

Application *Application::instance() {
  return qobject_cast<Application *>(QCoreApplication::instance());
}

void Application::initialize() { setupStyleSheet(); }

void Application::setupStyleSheet() {
  // Style moderne sombre style SketchUp
  setStyleSheet(R"(
        QMainWindow {
            background-color: #2b2b2b;
        }
        QMenuBar {
            background-color: #3c3c3c;
            color: #ffffff;
            border-bottom: 1px solid #505050;
            padding: 4px;
        }
        QMenuBar::item:selected {
            background-color: #4a90d9;
        }
        QMenu {
            background-color: #3c3c3c;
            color: #ffffff;
            border: 1px solid #505050;
        }
        QMenu::item:selected {
            background-color: #4a90d9;
        }
        QToolBar {
            background-color: #353535;
            border: none;
            spacing: 4px;
            padding: 4px;
        }
        QToolButton {
            background-color: transparent;
            border: 1px solid transparent;
            border-radius: 4px;
            padding: 6px;
            color: #ffffff;
        }
        QToolButton:hover {
            background-color: #4a4a4a;
            border-color: #606060;
        }
        QToolButton:pressed, QToolButton:checked {
            background-color: #4a90d9;
        }
        QStatusBar {
            background-color: #3c3c3c;
            color: #b0b0b0;
            border-top: 1px solid #505050;
        }
        QDockWidget {
            color: #ffffff;
            titlebar-close-icon: url(close.png);
        }
        QDockWidget::title {
            background-color: #353535;
            padding: 6px;
        }
    )");
}
