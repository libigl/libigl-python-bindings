#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/predicates/exact_point_mesh_closest_triangle.h>

void bind_exact_point_mesh_closest_triangle(nb::module_ &m)
{
  m.def("exact_point_mesh_closest_triangle", [](
    const Eigen::Vector3d &query,const nb::DRef<const Eigen::MatrixXN> &V,
    const nb::DRef<const Eigen::MatrixXI> &F,
    const nb::DRef<const Eigen::MatrixXN> &B1,const nb::DRef<const Eigen::MatrixXN> &B2,
    const nb::DRef<const Eigen::VectorXI> &leaf)
  {
    return igl::predicates::exact_point_mesh_closest_triangle(query,V,F,B1,B2,leaf);
  }, "query"_a,"V"_a,"F"_a,"B1"_a,"B2"_a,"leaf"_a,
R"(Return the index of a triangle containing an exact globally closest point.

Build B1,B2,leaf with box_simplices and eytzinger_aabb. The tree must contain
every triangle exactly once with conservative bounds. Rebuild after mesh edits.
Degenerate triangles are supported. Exact ties choose the lowest triangle id;
an empty tree returns -1. Finite coordinates convert to float64; indices to
int64. Extreme exponent spans may raise an exception.)");
}
