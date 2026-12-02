#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/predicates/approximate_signed_distance_exact_sign.h>

void bind_approximate_signed_distance_exact_sign(nb::module_ &m)
{
  const char *doc=R"(Compute approximate signed distances with exact closest-feature selection and sign.

Return (S, I, bary): float64 #P distances, int64 #P triangle indices, and float64
#P by 3 barycentrics. I identifies a triangle containing an exact globally
closest point; exact ties choose the lowest triangle id. The zero pattern of
bary identifies the exact closest vertex/open edge/open face (1/2/3 positive
weights). Its positive values and distance magnitudes are approximate.
Reconstruct approximate closest coordinates with
np.einsum('ij,ijk->ik', bary, V[F[I]]).

S is negative inside, positive outside, and +0.0 exactly on the surface.
Nonzero distances and active barycentric weights that underflow are replaced by
the smallest positive float64 value, retaining the exact sign/zero pattern.
Barycentrics need not sum to exactly one; distances can overflow.

P is #P by 3. V,F must form a nonempty, embedded, closed, outward-oriented,
vertex-manifold triangle mesh with nondegenerate faces. Build B1,B2,leaf with
box_simplices and eytzinger_aabb. Supply either array adjacency TT,TTi from
triangle_triangle_adjacency or a MeshFeatureExposure cache. Rebuild tree and
cache after mesh edits; global mesh validity and cache freshness are caller
preconditions. Empty P returns empty arrays. Finite inputs convert to float64
coordinates and int64 indices; extreme exponent spans may raise an exception.
The GIL is released; batches of at least 10,000 queries use libigl parallel_for.
Do not mutate inputs/cache during evaluation.)";
  m.def("approximate_signed_distance_exact_sign", [](
    const nb::DRef<const Eigen::MatrixXN> &P,
    const nb::DRef<const Eigen::MatrixXN> &V,const nb::DRef<const Eigen::MatrixXI> &F,
    const nb::DRef<const Eigen::MatrixXN> &B1,const nb::DRef<const Eigen::MatrixXN> &B2,
    const nb::DRef<const Eigen::VectorXI> &leaf,const igl::predicates::MeshFeatureExposure &exposure)
  {
    Eigen::VectorXN S;
    Eigen::VectorXI I;
    Eigen::MatrixXN bary;
    igl::predicates::approximate_signed_distance_exact_sign(P,V,F,B1,B2,leaf,exposure,S,I,bary);
    return std::make_tuple(std::move(S),std::move(I),std::move(bary));
  }, "P"_a,"V"_a,"F"_a,"B1"_a,"B2"_a,"leaf"_a,"exposure"_a,
    nb::call_guard<nb::gil_scoped_release>(),doc);
  m.def("approximate_signed_distance_exact_sign", [](
    const nb::DRef<const Eigen::MatrixXN> &P,
    const nb::DRef<const Eigen::MatrixXN> &V,const nb::DRef<const Eigen::MatrixXI> &F,
    const nb::DRef<const Eigen::MatrixXN> &B1,const nb::DRef<const Eigen::MatrixXN> &B2,
    const nb::DRef<const Eigen::VectorXI> &leaf,
    const nb::DRef<const Eigen::MatrixXI> &TT,const nb::DRef<const Eigen::MatrixXI> &TTi)
  {
    Eigen::VectorXN S;
    Eigen::VectorXI I;
    Eigen::MatrixXN bary;
    igl::predicates::approximate_signed_distance_exact_sign(P,V,F,B1,B2,leaf,TT,TTi,S,I,bary);
    return std::make_tuple(std::move(S),std::move(I),std::move(bary));
  }, "P"_a,"V"_a,"F"_a,"B1"_a,"B2"_a,"leaf"_a,"TT"_a,"TTi"_a,
    nb::call_guard<nb::gil_scoped_release>(),doc);
}
