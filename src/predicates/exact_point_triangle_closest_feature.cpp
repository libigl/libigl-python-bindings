#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/predicates/exact_point_triangle_closest_feature.h>

void bind_exact_point_triangle_closest_feature(nb::module_ &m)
{
  using Feature=igl::predicates::ClosestPointFeature;
  nb::enum_<Feature>(m,"ClosestPointFeature")
    .value("VERTEX",Feature::VERTEX).value("EDGE",Feature::EDGE).value("FACE",Feature::FACE);
  m.def("exact_point_triangle_closest_feature", [](
    const Eigen::Vector3d &query,const Eigen::Vector3d &a,
    const Eigen::Vector3d &b,const Eigen::Vector3d &c)
  {
    int id;
    const auto feature=igl::predicates::exact_point_triangle_closest_feature(query,a,b,c,id);
    return std::make_tuple(feature,id);
  }, "query"_a,"a"_a,"b"_a,"c"_a,
R"(Classify the exact closest point on a closed triangle.

Return (ClosestPointFeature, feature_id): corner i, open edge [i,(i+1)%3],
or face 0. Degenerate triangles prefer the first coincident vertex, then the
first open edge containing the closest point. Finite input 3-vectors convert to
float64; float32 values promote exactly. Extreme exponent spans can raise
an exception.)");
}
