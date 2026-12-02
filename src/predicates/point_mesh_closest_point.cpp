#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/predicates/point_mesh_closest_point.h>

void bind_point_mesh_closest_point(nb::module_ &m)
{
  m.def("point_mesh_closest_point", [](
    const Eigen::Vector3d &query,const nb::DRef<const Eigen::MatrixXN> &V,
    const nb::DRef<const Eigen::MatrixXI> &F,
    const nb::DRef<const Eigen::MatrixXN> &B1,const nb::DRef<const Eigen::MatrixXN> &B2,
    const nb::DRef<const Eigen::VectorXI> &leaf)
  {
    Eigen::Index I;
    Eigen::Vector3d bary;
    const double distance=igl::predicates::point_mesh_closest_point(query,V,F,B1,B2,leaf,I,bary);
    return std::make_tuple(distance,I,bary);
  }, "query"_a,"V"_a,"F"_a,"B1"_a,"B2"_a,"leaf"_a,
R"(Find an exact closest feature and approximate distance and barycentrics.

Return (distance, I, bary). I identifies a triangle containing an exact closest
point, choosing the lowest id on exact ties. The zero pattern of bary identifies
its exact vertex/open-edge/open-face feature (1/2/3 positive weights).
Distance and positive weights are approximate float64 values; weights need not
sum to exactly one. Reconstruct approximate coordinates as bary @ V[F[I]].
Distance is evaluated independently of these rounded coordinates and can
underflow/overflow. Active weights that underflow are kept strictly positive.

Build the reusable B1,B2,leaf tree with box_simplices and eytzinger_aabb; rebuild
after mesh edits. Degenerate triangles are supported. An empty mesh/tree raises
ValueError. Coordinates must be finite; extreme exponent spans may raise an
exception. Inputs convert to float64 coordinates and int64 indices.)");
}
