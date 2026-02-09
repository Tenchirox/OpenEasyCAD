#ifndef TOOLPANEL_H
#define TOOLPANEL_H

#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

/**
 * @brief Panneau d'outils latéral
 */
class ToolPanel : public QWidget {
  Q_OBJECT

public:
  explicit ToolPanel(QWidget *parent = nullptr);

signals:
  void snapToVertexToggled(bool enabled);
  void snapToEdgeToggled(bool enabled);
  void snapToMidpointToggled(bool enabled);
  void gridSizeChanged(double size);

private:
  void setupUI();

  QVBoxLayout *m_mainLayout;

  // Snap Options
  QGroupBox *m_snapGroup;
  QCheckBox *m_snapVertexCheck;
  QCheckBox *m_snapEdgeCheck;
  QCheckBox *m_snapMidpointCheck;
  QCheckBox *m_snapCenterCheck;

  // Grid Options
  QGroupBox *m_gridGroup;
  QCheckBox *m_showGridCheck;
  QDoubleSpinBox *m_gridSizeSpin;
};

#endif // TOOLPANEL_H
