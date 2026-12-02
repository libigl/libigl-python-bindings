#include "default_types.h"
#include <igl/predicates/exact_ray_mesh_intersect.h>
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <limits>
#include <stdexcept>

namespace nb = nanobind;
using namespace nb::literals;

namespace pyigl
{
  template<bool All,typename... Tree>
  auto exact_ray_mesh_intersect(
    const Eigen::Vector3d &source,const Eigen::Vector3d &dir,
    const nb::DRef<const Eigen::MatrixXN> &V,const nb::DRef<const Eigen::MatrixXI> &F,
    const Tree &...tree)
  {
    if(F.rows()>std::numeric_limits<int>::max() || V.rows()>std::numeric_limits<int>::max())
      throw std::invalid_argument("Ray mesh indices must fit in a signed 32-bit integer");
    if constexpr(sizeof...(Tree)==0)
    {
      // The convenience C++ overload builds simplex boxes before checking indices.
      if(V.cols()!=3 || F.cols()!=3 || !V.allFinite())
        throw std::invalid_argument("Expected finite 3D vertices and triangular faces");
      if(F.size() && (F.minCoeff()<0 || F.maxCoeff()>=V.rows()))
        throw std::out_of_range("Invalid triangle vertex index");
    }
    if constexpr(All)
    {
      std::vector<int> hits;
      igl::predicates::exact_ray_mesh_intersect_all(source,dir,V,F,tree...,hits);
      Eigen::VectorXI ids(hits.size());
      for(std::size_t i=0;i<hits.size();++i) ids(i)=hits[i];
      return ids;
    }else
    {
      int id=-1;
      igl::predicates::exact_ray_mesh_intersect(source,dir,V,F,tree...,id);
      return id;
    }
  }
}

void bind_exact_ray_mesh_intersect(nb::module_ &m)
{
  using Boxes=nb::DRef<const Eigen::MatrixXN>;
  using Leaves=nb::DRef<const Eigen::VectorXI>;
  const char *first_doc=R"(Return the first exactly selected transverse ray hit, or -1 on a miss.

source and dir define the exact ray source + t*dir, t >= 0. V,F are finite
3D vertices and valid triangular indices. Coordinates convert to float64;
float32 promotes exactly. Coplanar triangles are ignored. Triangle selection
and ordering are exact, without constructing rounded hit parameters.

The overload with B1,B2,leaf reuses a tree built by box_simplices and
eytzinger_aabb; bounds must be conservative and contain every face exactly
once. Rebuild after mesh edits. Without tree arguments a tree is built per
call. Extreme exponent spans may raise an exception. Ray mesh indices must
fit in signed 32-bit integers. Equal-distance hit ordering is unspecified.)";
  const char *all_doc=R"(Return all transverse ray hits as an int64 array sorted in exact near-to-far order.

The inputs and numerical/tree contract match exact_ray_mesh_intersect.
Misses return an empty array. Coplanar triangles are ignored; shared-feature
hits may return multiple triangle ids. Equal-distance hit ordering is
unspecified. No approximate hit locations or parameters are returned.)";
  m.def("exact_ray_mesh_intersect", &pyigl::exact_ray_mesh_intersect<false>,
    "source"_a,"dir"_a,"V"_a,"F"_a,first_doc);
  m.def("exact_ray_mesh_intersect", &pyigl::exact_ray_mesh_intersect<false,Boxes,Boxes,Leaves>,
    "source"_a,"dir"_a,"V"_a,"F"_a,"B1"_a,"B2"_a,"leaf"_a,first_doc);
  m.def("exact_ray_mesh_intersect_all", &pyigl::exact_ray_mesh_intersect<true>,
    "source"_a,"dir"_a,"V"_a,"F"_a,all_doc);
  m.def("exact_ray_mesh_intersect_all", &pyigl::exact_ray_mesh_intersect<true,Boxes,Boxes,Leaves>,
    "source"_a,"dir"_a,"V"_a,"F"_a,"B1"_a,"B2"_a,"leaf"_a,all_doc);
}
