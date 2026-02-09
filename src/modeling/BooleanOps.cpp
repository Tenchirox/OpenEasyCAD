#include "BooleanOps.h"

#include <BRepAlgoAPI_Common.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <ShapeUpgrade_UnifySameDomain.hxx>

TopoDS_Shape BooleanOps::fuse(const TopoDS_Shape &shape1,
                              const TopoDS_Shape &shape2) {
  try {
    BRepAlgoAPI_Fuse fuser(shape1, shape2);
    if (fuser.IsDone()) {
      return fuser.Shape();
    }
  } catch (...) {
  }
  return TopoDS_Shape();
}

TopoDS_Shape BooleanOps::cut(const TopoDS_Shape &shape1,
                             const TopoDS_Shape &shape2) {
  try {
    BRepAlgoAPI_Cut cutter(shape1, shape2);
    if (cutter.IsDone()) {
      return cutter.Shape();
    }
  } catch (...) {
  }
  return TopoDS_Shape();
}

TopoDS_Shape BooleanOps::common(const TopoDS_Shape &shape1,
                                const TopoDS_Shape &shape2) {
  try {
    BRepAlgoAPI_Common sectioner(shape1, shape2);
    if (sectioner.IsDone()) {
      return sectioner.Shape();
    }
  } catch (...) {
  }
  return TopoDS_Shape();
}

TopoDS_Shape BooleanOps::cleanup(const TopoDS_Shape &shape) {
  try {
    ShapeUpgrade_UnifySameDomain unifier(shape);
    unifier.Build();
    if (!unifier.Shape().IsNull()) {
      return unifier.Shape();
    }
  } catch (...) {
  }
  return shape;
}
