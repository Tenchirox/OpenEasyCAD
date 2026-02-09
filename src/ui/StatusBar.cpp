#include "StatusBar.h"

StatusBar::StatusBar(QWidget *parent) : QStatusBar(parent) {
  // Label des coordonnées
  m_coordLabel = new QLabel(tr("X: 0.00  Y: 0.00  Z: 0.00"), this);
  m_coordLabel->setMinimumWidth(250);
  addPermanentWidget(m_coordLabel);

  // Label du snap
  m_snapLabel = new QLabel(this);
  m_snapLabel->setMinimumWidth(150);
  addPermanentWidget(m_snapLabel);

  // Label de l'outil
  m_toolLabel = new QLabel(tr("Outil: Sélection"), this);
  m_toolLabel->setMinimumWidth(150);
  addPermanentWidget(m_toolLabel);

  // Style
  setStyleSheet(R"(
        QStatusBar {
            background-color: #2d2d2d;
            color: #b0b0b0;
            border-top: 1px solid #404040;
        }
        QLabel {
            color: #b0b0b0;
            padding: 2px 8px;
        }
    )");
}

void StatusBar::updateCursorPosition(double x, double y, double z) {
  m_coordLabel->setText(QString("X: %1  Y: %2  Z: %3")
                            .arg(x, 0, 'f', 2)
                            .arg(y, 0, 'f', 2)
                            .arg(z, 0, 'f', 2));
}

void StatusBar::updateSnapPoint(const QString &snapType, double x, double y,
                                double z) {
  if (snapType.isEmpty()) {
    m_snapLabel->clear();
  } else {
    m_snapLabel->setText(
        QString("<span style='color:#4a90d9'>● %1</span>").arg(snapType));
    m_snapLabel->setTextFormat(Qt::RichText);
  }
}

void StatusBar::setToolInfo(const QString &toolName) {
  m_toolLabel->setText(tr("Outil: %1").arg(toolName));
}
