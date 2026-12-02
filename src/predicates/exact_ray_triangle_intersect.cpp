#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/predicates/exact_ray_triangle_intersect.h>

void bind_exact_ray_triangle_intersect(nb::module_ &m)
{
  using Result=igl::predicates::RayTriangleIntersection;
  nb::enum_<Result>(m,"RayTriangleIntersection")
    .value("NONE",Result::None).value("HIT",Result::Hit).value("COPLANAR",Result::Coplanar);
  m.def("exact_ray_triangle_intersect", [](
    const Eigen::Vector3d &source,const Eigen::Vector3d &dir,
    const Eigen::Vector3d &A,const Eigen::Vector3d &B,const Eigen::Vector3d &C)
  {
    return igl::predicates::exact_ray_triangle_intersect(source,dir,A,B,C);
  }, "source"_a,"dir"_a,"A"_a,"B"_a,"C"_a,
R"(Classify the exact ray source + t*dir, t >= 0, against a triangle.

Return RayTriangleIntersection.HIT for transverse hits, including edge/vertex
hits and t=0; COPLANAR when the ray lies in the supporting plane (overlap is
not resolved); otherwise RayTriangleIntersection.NONE. Finite input
3-vectors convert to float64; float32 promotes exactly. Extreme exponent spans
can raise an exception. The ray is never rounded to a second endpoint.)");
}
