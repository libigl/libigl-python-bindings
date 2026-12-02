#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/predicates/exact_mesh_feature_exposure.h>

void bind_exact_mesh_feature_exposure(nb::module_ &m)
{
  using Exposure=igl::predicates::MeshFeatureExposure;
  using Label=igl::predicates::FeatureExposure;
  nb::enum_<Label>(m,"FeatureExposure")
    .value("EXPOSED_TO_INSIDE",Label::EXPOSED_TO_INSIDE)
    .value("FLAT",Label::FLAT)
    .value("EXPOSED_TO_OUTSIDE",Label::EXPOSED_TO_OUTSIDE)
    .value("UNREACHABLE",Label::UNREACHABLE);
  nb::class_<Exposure>(m,"MeshFeatureExposure",
    "Reusable exact feature labels; rebuild after changing mesh coordinates, topology, or orientation.")
    .def_prop_ro("edges",[](const Exposure &e) { return e.edges; },
      "Copy of the #F by 3 edge labels (-1 inside, 0 flat, 1 outside, 2 unreachable).")
    .def_prop_ro("vertices",[](const Exposure &e) { return e.vertices; },
      "Copy of the #V vertex labels; unreferenced vertices are unreachable.");
  m.def("exact_mesh_feature_exposure", [](
    const nb::DRef<const Eigen::MatrixXN> &V,
    const nb::DRef<const Eigen::MatrixXI> &F,
    const nb::DRef<const Eigen::MatrixXI> &TT,
    const nb::DRef<const Eigen::MatrixXI> &TTi)
  {
    Exposure exposure;
    igl::predicates::exact_mesh_feature_exposure(V,F,TT,TTi,exposure);
    return exposure;
  }, "V"_a,"F"_a,"TT"_a,"TTi"_a,nb::call_guard<nb::gil_scoped_release>(),
R"(Cache exact inside/outside exposure of open edges and vertices.

V,F must describe an embedded, closed, vertex-manifold triangle mesh with
nondegenerate faces oriented out of the solid. Use triangle_triangle_adjacency
for TT,TTi; edge i joins corners i and (i+1)%3. Global validity is a precondition.
Rebuild the returned MeshFeatureExposure after changing geometry or topology.
Coordinates convert to float64; indices convert to int64. Arithmetic has
Shewchuk orient3d's range and rounding assumptions.)");
}
