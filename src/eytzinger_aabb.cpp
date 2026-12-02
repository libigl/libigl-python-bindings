#include "default_types.h"
#include <nanobind/nanobind.h>
#include <nanobind/eigen/dense.h>
#include <nanobind/stl/tuple.h>

namespace nb = nanobind;
using namespace nb::literals;

#include <igl/eytzinger_aabb.h>
#include <stdexcept>

void bind_eytzinger_aabb(nb::module_ &m)
{
  m.def("eytzinger_aabb", [](
    const nb::DRef<const Eigen::MatrixXN> &PB1,
    const nb::DRef<const Eigen::MatrixXN> &PB2)
  {
    if(PB1.rows()!=PB2.rows() || PB1.cols()!=PB2.cols() || PB1.cols()==0 ||
       !PB1.allFinite() || !PB2.allFinite() || (PB1.array()>PB2.array()).any())
      throw std::invalid_argument("Expected matching finite, ordered box corners");
    // The C++ builder indexes a complete tree using signed 32-bit integers.
    if(PB1.rows()>(Integer(1)<<29))
      throw std::invalid_argument("Too many boxes for an Eytzinger tree");
    Eigen::MatrixXN B1,B2;
    Eigen::VectorXI leaf;
    igl::eytzinger_aabb(PB1,PB2,B1,B2,leaf);
    for(Eigen::Index i=0;i<leaf.size();++i)
      if(leaf(i)==-2) { B1.row(i).setZero(); B2.row(i).setZero(); }
    return std::make_tuple(std::move(B1),std::move(B2),std::move(leaf));
  }, "PB1"_a, "PB2"_a,
R"(Build an array-based Eytzinger AABB tree.

@param[in] PB1,PB2  #P by dim minimum and maximum primitive box corners
@return (B1, B2, leaf): tree box arrays and int64 primitive indices; -1 denotes
  an internal node and -2 empty padding. Rebuild after geometry/topology changes.)");
}
