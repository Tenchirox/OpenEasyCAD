#ifndef SKETCHTOOL_H
#define SKETCHTOOL_H

#include <AIS_InteractiveContext.hxx>
#include <V3d_View.hxx>
#include <gp_Pnt.hxx>

// Undef X11 macros
#ifdef None
#undef None
#endif

#include <QObject>

class SketchPlane;

/**
 * @brief Classe de base abstraite pour les outils de sketch
 *
 * Définit l'interface commune pour tous les outils de dessin 2D.
 */
class SketchTool : public QObject {
  Q_OBJECT

public:
  enum class State {
    Idle,    // En attente du premier clic
    Drawing, // En cours de dessin
    Finished // Dessin terminé
  };

  explicit SketchTool(Handle(AIS_InteractiveContext) context,
                      SketchPlane *sketchPlane, QObject *parent = nullptr);
  virtual ~SketchTool() = default;

  // === Events from Viewer ===
  virtual void onMousePress(const gp_Pnt &point, int button) = 0;
  virtual void onMouseMove(const gp_Pnt &point) = 0;
  virtual void onMouseRelease(const gp_Pnt &point, int button) = 0;
  virtual void onKeyPress(int key) = 0;

  // === Tool Control ===
  virtual void activate();
  virtual void deactivate();
  virtual void cancel();
  virtual void reset();

  // === State ===
  State state() const { return m_state; }
  bool isActive() const { return m_active; }

  // === View ===
  void setView(Handle(V3d_View) view) { m_view = view; }

signals:
  void stateChanged(State state);
  void shapeCreated(const TopoDS_Shape &shape);
  void statusMessage(const QString &message);

protected:
  void setState(State state);
  gp_Pnt snapPoint(const gp_Pnt &point) const;
  void updateViewer();

  Handle(AIS_InteractiveContext) m_context;
  Handle(V3d_View) m_view;
  SketchPlane *m_sketchPlane;
  State m_state;
  bool m_active;
};

#endif // SKETCHTOOL_H
