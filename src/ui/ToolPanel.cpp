#include "ToolPanel.h"

ToolPanel::ToolPanel(QWidget *parent) : QWidget(parent) { setupUI(); }

void ToolPanel::setupUI() {
  m_mainLayout = new QVBoxLayout(this);
  m_mainLayout->setContentsMargins(8, 8, 8, 8);
  m_mainLayout->setSpacing(12);

  // === Groupe Magnétisme (Snap) ===
  m_snapGroup = new QGroupBox(tr("Magnétisme"), this);
  QVBoxLayout *snapLayout = new QVBoxLayout(m_snapGroup);

  m_snapVertexCheck = new QCheckBox(tr("Sommets"), m_snapGroup);
  m_snapVertexCheck->setChecked(true);
  connect(m_snapVertexCheck, &QCheckBox::toggled, this,
          &ToolPanel::snapToVertexToggled);
  snapLayout->addWidget(m_snapVertexCheck);

  m_snapEdgeCheck = new QCheckBox(tr("Arêtes"), m_snapGroup);
  m_snapEdgeCheck->setChecked(true);
  connect(m_snapEdgeCheck, &QCheckBox::toggled, this,
          &ToolPanel::snapToEdgeToggled);
  snapLayout->addWidget(m_snapEdgeCheck);

  m_snapMidpointCheck = new QCheckBox(tr("Milieux"), m_snapGroup);
  m_snapMidpointCheck->setChecked(true);
  connect(m_snapMidpointCheck, &QCheckBox::toggled, this,
          &ToolPanel::snapToMidpointToggled);
  snapLayout->addWidget(m_snapMidpointCheck);

  m_snapCenterCheck = new QCheckBox(tr("Centres"), m_snapGroup);
  m_snapCenterCheck->setChecked(true);
  snapLayout->addWidget(m_snapCenterCheck);

  m_mainLayout->addWidget(m_snapGroup);

  // === Groupe Grille ===
  m_gridGroup = new QGroupBox(tr("Grille"), this);
  QVBoxLayout *gridLayout = new QVBoxLayout(m_gridGroup);

  m_showGridCheck = new QCheckBox(tr("Afficher la grille"), m_gridGroup);
  m_showGridCheck->setChecked(true);
  gridLayout->addWidget(m_showGridCheck);

  QHBoxLayout *sizeLayout = new QHBoxLayout();
  QLabel *sizeLabel = new QLabel(tr("Taille:"), m_gridGroup);
  m_gridSizeSpin = new QDoubleSpinBox(m_gridGroup);
  m_gridSizeSpin->setRange(1.0, 1000.0);
  m_gridSizeSpin->setValue(10.0);
  m_gridSizeSpin->setSuffix(" mm");
  connect(m_gridSizeSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
          this, &ToolPanel::gridSizeChanged);
  sizeLayout->addWidget(sizeLabel);
  sizeLayout->addWidget(m_gridSizeSpin);
  gridLayout->addLayout(sizeLayout);

  m_mainLayout->addWidget(m_gridGroup);

  // Spacer
  m_mainLayout->addStretch();

  // Style
  setStyleSheet(R"(
        QGroupBox {
            font-weight: bold;
            border: 1px solid #555555;
            border-radius: 6px;
            margin-top: 12px;
            padding-top: 8px;
            background-color: #3a3a3a;
            color: #ffffff;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 8px;
            color: #4a90d9;
        }
        QCheckBox {
            color: #e0e0e0;
            padding: 4px;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
        }
        QDoubleSpinBox {
            background-color: #2b2b2b;
            color: #ffffff;
            border: 1px solid #555555;
            border-radius: 4px;
            padding: 4px;
        }
        QLabel {
            color: #e0e0e0;
        }
    )");
}
