#ifndef BOOLEANOPS_H
#define BOOLEANOPS_H

#include <TopoDS_Shape.hxx>

/**
 * @brief Utilitaires pour les opérations booléennes
 */
class BooleanOps {
public:
  /**
   * @brief Fusion de deux shapes (Union)
   */
  static TopoDS_Shape fuse(const TopoDS_Shape &shape1,
                           const TopoDS_Shape &shape2);

  /**
   * @brief Soustraction (Différence) shape1 - shape2
   */
  static TopoDS_Shape cut(const TopoDS_Shape &shape1,
                          const TopoDS_Shape &shape2);

  /**
   * @brief Intersection de deux shapes
   */
  static TopoDS_Shape common(const TopoDS_Shape &shape1,
                             const TopoDS_Shape &shape2);

  /**
   * @brief Nettoie la topologie (unifie faces/arêtes coplanaires)
   */
  static TopoDS_Shape cleanup(const TopoDS_Shape &shape);
};

#endif // BOOLEANOPS_H
