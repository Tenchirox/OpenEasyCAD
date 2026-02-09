#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QAction>
#include <QActionGroup>
#include <QMainWindow>
#include <QMenu>
#include <QToolBar>

class OcctViewer;
class ToolPanel;
class StatusBar;

class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget *parent = nullptr);
  ~MainWindow() override;

private slots:
  void onNewDocument();
  void onOpenDocument();
  void onSaveDocument();
  void onExportSTEP();
  void onToolSelected(QAction *action);
  void onViewFitAll();
  void onViewTop();
  void onViewFront();
  void onViewRight();
  void onViewIsometric();
  void onAbout();

private:
  void setupMenus();
  void setupToolbars();
  void setupDockWidgets();
  void setupStatusBar();
  void createActions();

  // Viewer
  OcctViewer *m_viewer;

  // Dock widgets
  ToolPanel *m_toolPanel;
  StatusBar *m_statusBar;

  // Menus
  QMenu *m_fileMenu;
  QMenu *m_editMenu;
  QMenu *m_viewMenu;
  QMenu *m_toolsMenu;
  QMenu *m_helpMenu;

  // Toolbars
  QToolBar *m_fileToolbar;
  QToolBar *m_viewToolbar;
  QToolBar *m_modelingToolbar;

  // Actions - File
  QAction *m_newAction;
  QAction *m_openAction;
  QAction *m_saveAction;
  QAction *m_exportSTEPAction;
  QAction *m_exitAction;

  // Actions - View
  QAction *m_fitAllAction;
  QAction *m_viewTopAction;
  QAction *m_viewFrontAction;
  QAction *m_viewRightAction;
  QAction *m_viewIsoAction;

  // Actions - Tools
  QAction *m_selectAction;
  QAction *m_pushPullAction;
  QAction *m_lineAction;
  QAction *m_rectangleAction;
  QAction *m_circleAction;
  QAction *m_arcAction;
  QActionGroup *m_toolGroup;
};

#endif // MAINWINDOW_H
