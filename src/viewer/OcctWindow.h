#ifndef OCCTWINDOW_H
#define OCCTWINDOW_H

#include <Aspect_DisplayConnection.hxx>
#include <Aspect_Window.hxx>

#ifdef __linux__
#include <X11/Xlib.h>
#endif

/**
 * @brief Fenêtre native X11 pour OCCT intégrée dans Qt6
 *
 * Cette classe encapsule une fenêtre X11 native (XWindow) pour permettre
 * à OpenCASCADE de dessiner directement dans le tampon de la fenêtre.
 */
class OcctWindow : public Aspect_Window {
  DEFINE_STANDARD_RTTIEXT(OcctWindow, Aspect_Window)

public:
  /**
   * @brief Constructeur avec window ID Qt
   * @param theConnection Connexion au serveur d'affichage X11
   * @param theWinId Identifiant de fenêtre Qt (WId)
   */
  OcctWindow(const Handle(Aspect_DisplayConnection) & theConnection,
             const unsigned long theWinId);

  ~OcctWindow() override = default;

  // === Aspect_Window Interface ===

  Aspect_Drawable NativeHandle() const override;
  Aspect_Drawable NativeParentHandle() const override;
  Aspect_TypeOfResize DoResize() override;
  Standard_Boolean IsMapped() const override;
  Standard_Boolean DoMapping() const override;
  void Map() const override;
  void Unmap() const override;
  Aspect_FBConfig NativeFBConfig() const override { return nullptr; }

  void Position(Standard_Integer &theX1, Standard_Integer &theY1,
                Standard_Integer &theX2,
                Standard_Integer &theY2) const override;
  void Size(Standard_Integer &theWidth,
            Standard_Integer &theHeight) const override;
  Standard_Real Ratio() const override;

  /**
   * @brief Met à jour les dimensions de la fenêtre
   */
  void UpdateSize(int theWidth, int theHeight);

private:
  Handle(Aspect_DisplayConnection) m_connection;
  unsigned long m_winId;
  int m_width;
  int m_height;
};

DEFINE_STANDARD_HANDLE(OcctWindow, Aspect_Window)

#endif // OCCTWINDOW_H
