#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/predicates/exact_point_triangle_squared_distance_compare.h>

void bind_exact_point_triangle_squared_distance_compare(nb::module_ &m)
{
  m.def("exact_point_triangle_squared_distance_compare", [](const Eigen::Vector3d &query,const Eigen::Vector3d &a1,const Eigen::Vector3d &b1,const Eigen::Vector3d &c1,const Eigen::Vector3d &a2,const Eigen::Vector3d &b2,const Eigen::Vector3d &c2)
  {
    return igl::predicates::exact_point_triangle_squared_distance_compare(query,a1,b1,c1,a2,b2,c2);
  }, "query"_a,"a1"_a,"b1"_a,"c1"_a,"a2"_a,"b2"_a,"c2"_a, R"(Compare the exact distances from a point to two closed triangles.

Degenerate triangles are supported. Inputs are finite 3-vectors, converted to
float64 (float32 promotes exactly). Return -1 if the first triangle is closer,
0 for an exact tie, or +1 if farther. Extreme exponent spans can raise
an exception; no approximate closest point is constructed.)");
}
