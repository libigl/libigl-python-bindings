#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/eytzinger_aabb_ray_intersection.h>
#include <nanobind/stl/function.h>

void bind_eytzinger_aabb_ray_intersection(nb::module_ &m)
{
  m.def("eytzinger_aabb_ray_intersection", [](
    const Eigen::Vector3d &source,const Eigen::Vector3d &dir,
    const std::function<bool(int)> &hit,const std::function<bool(int,int)> &before,
    const nb::DRef<const Eigen::MatrixXN> &B1,
    const nb::DRef<const Eigen::MatrixXN> &B2,
    const nb::DRef<const Eigen::VectorXI> &leaf,bool first)
  {
    std::vector<int> hits;
    if(first) igl::eytzinger_aabb_ray_intersection<true>(source,dir,hit,before,B1,B2,leaf,hits);
    else igl::eytzinger_aabb_ray_intersection<false>(source,dir,hit,before,B1,B2,leaf,hits);
    Eigen::VectorXI ids(hits.size());
    for(std::size_t i=0;i<hits.size();++i) ids(i)=hits[i];
    return ids;
  }, "source"_a,"dir"_a,"hit"_a,"before"_a,"B1"_a,"B2"_a,"leaf"_a,"first"_a=false,
R"(Traverse a 3D Eytzinger tree with caller-provided intersection predicates.

hit(i) reports a primitive intersection; before(i,j) orders two intersected
primitives strictly near-to-far. Conservative floating-point box culling does
not determine hit order. Python callbacks run with the GIL held.

@param[in] source,dir  Ray origin and direction 3-vectors
@param[in] hit,before  Intersection and strict ordering callables
@param[in] B1,B2,leaf  Outputs of eytzinger_aabb
@param[in] first  Return at most the closest primitive when true
@return int64 array of hit primitive indices, sorted using before.)");
}
