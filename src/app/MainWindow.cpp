#include "MainWindow.h"
#include "ui/StatusBar.h"
#include "ui/ToolPanel.h"
#include "viewer/OcctViewer.h"

#include <QDockWidget>
#include <QFileDialog>
#include <QKeySequence>
#include <QMenuBar>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_viewer(nullptr), m_toolPanel(nullptr),
      m_statusBar(nullptr), m_toolGroup(nullptr) {
  setWindowTitle("OpenEasyCad - Modélisation 3D");
  setMinimumSize(1200, 800);
  resize(1600, 1000);

  // Viewer central - QOpenGLWidget-based for X11/Wayland support
  m_viewer = new OcctViewer(this);
  setCentralWidget(m_viewer);

  createActions();
  setupMenus();
  setupToolbars();
  setupDockWidgets();
  setupStatusBar();

  // Connexion statusbar avec viewer
  connect(m_viewer, &OcctViewer::cursorPositionChanged, m_statusBar,
          &StatusBar::updateCursorPosition);
  connect(m_viewer, &OcctViewer::snapPointChanged, m_statusBar,
          &StatusBar::updateSnapPoint);
}

MainWindow::~MainWindow() = default;

void MainWindow::createActions() {
  // === File Actions ===
  m_newAction = new QAction(tr("&Nouveau"), this);
  m_newAction->setShortcut(QKeySequence::New);
  m_newAction->setStatusTip(tr("Créer un nouveau document"));
  connect(m_newAction, &QAction::triggered, this, &MainWindow::onNewDocument);

  m_openAction = new QAction(tr("&Ouvrir..."), this);
  m_openAction->setShortcut(QKeySequence::Open);
  connect(m_openAction, &QAction::triggered, this, &MainWindow::onOpenDocument);

  m_saveAction = new QAction(tr("&Enregistrer"), this);
  m_saveAction->setShortcut(QKeySequence::Save);
  connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSaveDocument);

  m_exportSTEPAction = new QAction(tr("Exporter STEP..."), this);
  connect(m_exportSTEPAction, &QAction::triggered, this,
          &MainWindow::onExportSTEP);

  m_exitAction = new QAction(tr("&Quitter"), this);
  m_exitAction->setShortcut(QKeySequence::Quit);
  connect(m_exitAction, &QAction::triggered, this, &QMainWindow::close);

  // === View Actions ===
  m_fitAllAction = new QAction(tr("Ajuster à la vue"), this);
  m_fitAllAction->setShortcut(Qt::Key_F);
  connect(m_fitAllAction, &QAction::triggered, this, &MainWindow::onViewFitAll);

  m_viewTopAction = new QAction(tr("Vue de dessus"), this);
  m_viewTopAction->setShortcut(Qt::Key_7);
  connect(m_viewTopAction, &QAction::triggered, this, &MainWindow::onViewTop);

  m_viewFrontAction = new QAction(tr("Vue de face"), this);
  m_viewFrontAction->setShortcut(Qt::Key_1);
  connect(m_viewFrontAction, &QAction::triggered, this,
          &MainWindow::onViewFront);

  m_viewRightAction = new QAction(tr("Vue de droite"), this);
  m_viewRightAction->setShortcut(Qt::Key_3);
  connect(m_viewRightAction, &QAction::triggered, this,
          &MainWindow::onViewRight);

  m_viewIsoAction = new QAction(tr("Vue isométrique"), this);
  m_viewIsoAction->setShortcut(Qt::Key_0);
  connect(m_viewIsoAction, &QAction::triggered, this,
          &MainWindow::onViewIsometric);

  // === Tool Actions ===
  m_toolGroup = new QActionGroup(this);
  m_toolGroup->setExclusive(true);
  connect(m_toolGroup, &QActionGroup::triggered, this,
          &MainWindow::onToolSelected);

  m_selectAction = new QAction(tr("Sélection"), this);
  m_selectAction->setCheckable(true);
  m_selectAction->setChecked(true);
  m_selectAction->setShortcut(Qt::Key_Space);
  m_selectAction->setData(0);
  m_toolGroup->addAction(m_selectAction);

  m_pushPullAction = new QAction(tr("Pousser/Tirer"), this);
  m_pushPullAction->setCheckable(true);
  m_pushPullAction->setShortcut(Qt::Key_P);
  m_pushPullAction->setData(1);
  m_toolGroup->addAction(m_pushPullAction);

  m_lineAction = new QAction(tr("Ligne"), this);
  m_lineAction->setCheckable(true);
  m_lineAction->setShortcut(Qt::Key_L);
  m_lineAction->setData(2);
  m_toolGroup->addAction(m_lineAction);

  m_rectangleAction = new QAction(tr("Rectangle"), this);
  m_rectangleAction->setCheckable(true);
  m_rectangleAction->setShortcut(Qt::Key_R);
  m_rectangleAction->setData(3);
  m_toolGroup->addAction(m_rectangleAction);

  m_circleAction = new QAction(tr("Cercle"), this);
  m_circleAction->setCheckable(true);
  m_circleAction->setShortcut(Qt::Key_C);
  m_circleAction->setData(4);
  m_toolGroup->addAction(m_circleAction);

  m_arcAction = new QAction(tr("Arc"), this);
  m_arcAction->setCheckable(true);
  m_arcAction->setShortcut(Qt::Key_A);
  m_arcAction->setData(5);
  m_toolGroup->addAction(m_arcAction);
}

void MainWindow::setupMenus() {
  // Menu Fichier
  m_fileMenu = menuBar()->addMenu(tr("&Fichier"));
  m_fileMenu->addAction(m_newAction);
  m_fileMenu->addAction(m_openAction);
  m_fileMenu->addAction(m_saveAction);
  m_fileMenu->addSeparator();
  m_fileMenu->addAction(m_exportSTEPAction);
  m_fileMenu->addSeparator();
  m_fileMenu->addAction(m_exitAction);

  // Menu Edition
  m_editMenu = menuBar()->addMenu(tr("&Édition"));
  m_editMenu->addAction(tr("Annuler"), QKeySequence::Undo);
  m_editMenu->addAction(tr("Rétablir"), QKeySequence::Redo);
  m_editMenu->addSeparator();
  m_editMenu->addAction(tr("Supprimer"), QKeySequence::Delete);

  // Menu Vue
  m_viewMenu = menuBar()->addMenu(tr("&Vue"));
  m_viewMenu->addAction(m_fitAllAction);
  m_viewMenu->addSeparator();
  m_viewMenu->addAction(m_viewTopAction);
  m_viewMenu->addAction(m_viewFrontAction);
  m_viewMenu->addAction(m_viewRightAction);
  m_viewMenu->addAction(m_viewIsoAction);

  // Menu Outils
  m_toolsMenu = menuBar()->addMenu(tr("&Outils"));
  m_toolsMenu->addActions(m_toolGroup->actions());

  // Menu Aide
  m_helpMenu = menuBar()->addMenu(tr("&Aide"));
  QAction *aboutAction = m_helpMenu->addAction(tr("À propos..."));
  connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

void MainWindow::setupToolbars() {
  // Toolbar Fichier
  m_fileToolbar = addToolBar(tr("Fichier"));
  m_fileToolbar->setObjectName("FileToolbar");
  m_fileToolbar->addAction(m_newAction);
  m_fileToolbar->addAction(m_openAction);
  m_fileToolbar->addAction(m_saveAction);

  // Toolbar Vue
  m_viewToolbar = addToolBar(tr("Vue"));
  m_viewToolbar->setObjectName("ViewToolbar");
  m_viewToolbar->addAction(m_fitAllAction);
  m_viewToolbar->addSeparator();
  m_viewToolbar->addAction(m_viewTopAction);
  m_viewToolbar->addAction(m_viewFrontAction);
  m_viewToolbar->addAction(m_viewRightAction);
  m_viewToolbar->addAction(m_viewIsoAction);

  // Toolbar Modélisation
  m_modelingToolbar = addToolBar(tr("Modélisation"));
  m_modelingToolbar->setObjectName("ModelingToolbar");
  m_modelingToolbar->addActions(m_toolGroup->actions());
}

void MainWindow::setupDockWidgets() {
  // Panneau d'outils
  QDockWidget *toolDock = new QDockWidget(tr("Outils"), this);
  toolDock->setObjectName("ToolDock");
  m_toolPanel = new ToolPanel(toolDock);
  toolDock->setWidget(m_toolPanel);
  addDockWidget(Qt::LeftDockWidgetArea, toolDock);
}

void MainWindow::setupStatusBar() {
  m_statusBar = new StatusBar(this);
  setStatusBar(m_statusBar);
}

// === Slots ===

void MainWindow::onNewDocument() { m_viewer->newDocument(); }

void MainWindow::onOpenDocument() {
  QString filename = QFileDialog::getOpenFileName(
      this, tr("Ouvrir un fichier"), QString(),
      tr("Fichiers STEP (*.step *.stp);;Fichiers IGES (*.iges *.igs);;Tous les "
         "fichiers (*)"));

  if (!filename.isEmpty()) {
    m_viewer->loadDocument(filename);
  }
}

void MainWindow::onSaveDocument() {
  QString filename = QFileDialog::getSaveFileName(
      this, tr("Enregistrer le fichier"), QString(),
      tr("Fichiers STEP (*.step);;Fichiers IGES (*.iges)"));

  if (!filename.isEmpty()) {
    m_viewer->saveDocument(filename);
  }
}

void MainWindow::onExportSTEP() {
  QString filename =
      QFileDialog::getSaveFileName(this, tr("Exporter en STEP"), QString(),
                                   tr("Fichiers STEP (*.step *.stp)"));

  if (!filename.isEmpty()) {
    m_viewer->exportSTEP(filename);
  }
}

void MainWindow::onToolSelected(QAction *action) {
  int toolId = action->data().toInt();
  m_viewer->setCurrentTool(toolId);
  m_statusBar->showMessage(tr("Outil: %1").arg(action->text()), 2000);
}

void MainWindow::onViewFitAll() { m_viewer->viewFitAll(); }

void MainWindow::onViewTop() {
  m_viewer->setViewDirection(OcctViewer::ViewDirection::Top);
}

void MainWindow::onViewFront() {
  m_viewer->setViewDirection(OcctViewer::ViewDirection::Front);
}

void MainWindow::onViewRight() {
  m_viewer->setViewDirection(OcctViewer::ViewDirection::Right);
}

void MainWindow::onViewIsometric() {
  m_viewer->setViewDirection(OcctViewer::ViewDirection::Isometric);
}

void MainWindow::onAbout() {
  QMessageBox::about(this, tr("À propos d'OpenEasyCad"),
                     tr("<h2>OpenEasyCad 1.0</h2>"
                        "<p>Application de modélisation 3D style SketchUp</p>"
                        "<p>Basée sur OpenCASCADE et Qt6</p>"
                        "<p>© 2025</p>"));
}
