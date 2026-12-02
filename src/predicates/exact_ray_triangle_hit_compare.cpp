#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/predicates/exact_ray_triangle_hit_compare.h>

void bind_exact_ray_triangle_hit_compare(nb::module_ &m)
{
  m.def("exact_ray_triangle_hit_compare", [](const Eigen::Vector3d &source,const Eigen::Vector3d &dir,const Eigen::Vector3d &A1,const Eigen::Vector3d &B1,const Eigen::Vector3d &C1,const Eigen::Vector3d &A2,const Eigen::Vector3d &B2,const Eigen::Vector3d &C2)
  {
    return igl::predicates::exact_ray_triangle_hit_compare(source,dir,A1,B1,C1,A2,B2,C2);
  }, "source"_a,"dir"_a,"A1"_a,"B1"_a,"C1"_a,"A2"_a,"B2"_a,"C2"_a, R"(Compare two exact transverse hit parameters along the same ray.

Both triangles must be hit transversally. Inputs are finite 3-vectors, converted
to float64 (float32 promotes exactly). Return -1 if the first hit is nearer,
0 for an exact tie, or +1 if farther. Extreme exponent spans can raise
an exception. No rounded hit parameters are compared.)");
}
