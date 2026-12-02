#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/predicates/exact_point_mesh_classify.h>

void bind_exact_point_mesh_classify(nb::module_ &m)
{
  using Location=igl::predicates::PointMeshLocation;
  nb::enum_<Location>(m,"PointMeshLocation")
    .value("INSIDE",Location::INSIDE).value("ON_SURFACE",Location::ON_SURFACE)
    .value("OUTSIDE",Location::OUTSIDE);
  const char *doc=R"(Classify a point using a triangle containing an exact globally closest point.

Return PointMeshLocation.INSIDE, ON_SURFACE, or OUTSIDE. closest_triangle must
come from an exact closest-point search on this mesh. V,F must form an embedded,
closed, outward-oriented, vertex-manifold triangle mesh with nondegenerate
faces. Global validity is a precondition. Supply either array adjacency TT,TTi
or a current MeshFeatureExposure cache. Finite coordinates convert to float64;
indices convert to int64. Extreme exponent spans may raise an exception.)";
  m.def("exact_point_mesh_classify", [](
    const Eigen::Vector3d &query,const nb::DRef<const Eigen::MatrixXN> &V,
    const nb::DRef<const Eigen::MatrixXI> &F,Integer closest_triangle,
    const nb::DRef<const Eigen::MatrixXI> &TT,const nb::DRef<const Eigen::MatrixXI> &TTi)
  {
    return igl::predicates::exact_point_mesh_classify(query,V,F,closest_triangle,TT,TTi);
  }, "query"_a,"V"_a,"F"_a,"closest_triangle"_a,"TT"_a,"TTi"_a,doc);
  m.def("exact_point_mesh_classify", [](
    const Eigen::Vector3d &query,const nb::DRef<const Eigen::MatrixXN> &V,
    const nb::DRef<const Eigen::MatrixXI> &F,Integer closest_triangle,
    const igl::predicates::MeshFeatureExposure &exposure)
  {
    return igl::predicates::exact_point_mesh_classify(query,V,F,closest_triangle,exposure);
  }, "query"_a,"V"_a,"F"_a,"closest_triangle"_a,"exposure"_a,doc);
}
