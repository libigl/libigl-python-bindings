#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/box_simplices.h>
#include <stdexcept>

void bind_box_simplices(nb::module_ &m)
{
  m.def("box_simplices", [](
    const nb::DRef<const Eigen::MatrixXN> &V,
    const nb::DRef<const Eigen::MatrixXI> &F)
  {
    if(V.cols()==0 || F.cols()==0 || !V.allFinite())
      throw std::invalid_argument("Expected finite vertex coordinates and nonempty simplex columns");
    if(F.size() && (F.minCoeff()<0 || F.maxCoeff()>=V.rows()))
      throw std::out_of_range("Invalid simplex vertex index");
    Eigen::MatrixXN B1,B2;
    igl::box_simplices(V,F,B1,B2);
    return std::make_tuple(std::move(B1),std::move(B2));
  }, "V"_a, "F"_a,
R"(Compute one bounding box per simplex.

@param[in] V  #V by dim finite vertex coordinates
@param[in] F  #F by simplex-size vertex indices
@return (B1, B2): #F by dim minimum and maximum corners. Pass these to
  eytzinger_aabb to build a reusable tree.)");
}
