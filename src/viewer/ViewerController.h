#ifndef VIEWERCONTROLLER_H
#define VIEWERCONTROLLER_H

#include <AIS_ViewController.hxx>

/**
 * @brief Contrôleur de caméra personnalisé (extension future)
 *
 * Cette classe peut être étendue pour des comportements de navigation avancés
 * comme l'inertie de caméra, les animations, etc.
 */
class ViewerController : public AIS_ViewController {
public:
  ViewerController() = default;
  ~ViewerController() override = default;
};

#endif // VIEWERCONTROLLER_H
