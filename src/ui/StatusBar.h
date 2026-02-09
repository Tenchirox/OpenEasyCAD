#ifndef STATUSBAR_H
#define STATUSBAR_H

#include <QLabel>
#include <QStatusBar>

/**
 * @brief Barre d'état enrichie avec coordonnées et informations de snap
 */
class StatusBar : public QStatusBar {
  Q_OBJECT

public:
  explicit StatusBar(QWidget *parent = nullptr);

public slots:
  void updateCursorPosition(double x, double y, double z);
  void updateSnapPoint(const QString &snapType, double x, double y, double z);
  void setToolInfo(const QString &toolName);

private:
  QLabel *m_coordLabel;
  QLabel *m_snapLabel;
  QLabel *m_toolLabel;
};

#endif // STATUSBAR_H
