# libigl Python Bindings
[![PyPI version](https://badge.fury.io/py/libigl.svg)](https://pypi.org/project/libigl/)

This repository contains the source code for the python bindings for the C++
[libigl](https://github.com/libigl/libigl) library written using
[nanobind](https://nanobind.readthedocs.io/en/latest/). Functions allow NumPy
arrays as input and output for dense matrices and vectors and SciPy sparse
matrices for sparse matrices. 

## Installation

```
python -m pip install libigl
```

### Pyodide (WebAssembly)

Wheels for Pyodide 314.0 (Python 3.14, `wasm32`) are built and tested alongside
the native wheels. In Pyodide, install the development release with:

```python
import micropip
await micropip.install("libigl", pre=True)
import igl
```

These wheels include `igl.embree`, `igl.copyleft.cgal`, and type stubs for all
modules. Geometry processing runs without worker threads. CGAL uses Boost
exact arithmetic and its round-to-nearest interval implementation; Embree uses
WebAssembly SIMD. Stubs are generated from the compiled modules inside Pyodide
before the wheel is tested and published.

## Signed-distance precision

`igl.signed_distance(P, V, F, ...)` uses single precision when both `P` and `V`
are NumPy `float32` arrays. Its distance, closest-point, and normal outputs then
have dtype `float32`; face indices remain `int64`. Float64 inputs and mixed
float32/float64 inputs use double precision. Other functions retain their
existing precision behavior. The fast-winding-number method internally uses
single precision regardless of the input dtype.

```python
S, I, C, N = igl.signed_distance(
    P.astype(np.float32), V.astype(np.float32), F,
    igl.SIGNED_DISTANCE_TYPE_PSEUDONORMAL,
)
```

## Documentation

| :warning: WARNING           |
|:----------------------------|
| The [python-binding documentation](https://libigl.github.io/libigl-python-bindings/) is perennially out of date and will likely be removed/changed. |

* A tutorial on how to use the bindings can be found [here](https://libigl.github.io/libigl-python-bindings/tutorials/)
* A function reference can be found [here](https://libigl.github.io/libigl-python-bindings/igl_docs/)

## Getting the current version of libigl within python code

Since version 2.5.4.dev0, the `igl.__version__` attribute has been removed. To
get the version of the libigl package you're using within your python code, you
can use the following code:

```
import importlib.metadata
libigl_version = importlib.metadata.version('libigl')
```

The version of libigl is defined in the [pyproject.toml](./pyproject.toml) file.


## Compiling and modifying the bindings

According to the [scikit-build-core documentation](https://scikit-build-core.readthedocs.io/en/latest/configuration.html#editable-installs), the way to make an editable (incremental) build is to:

 1. Preinstall the dependencies (at the top of pyproject.toml 
 2. Then use this very long command:

```
CMAKE_BUILD_PARALLEL_LEVEL=10  python -m pip install --no-build-isolation --config-settings=editable.rebuild=true -Cbuild-dir=build -ve.
```

The `CMAKE_BUILD_PARALLEL_LEVEL=10` will invoke with 10 parallel build threads.

### Adding a missing binding

Bindings are fairly mechanical to write. For example, suppose we didn't have a
binding for the c++ function `igl::moments`. The first step would be to look at
the corresponding `.h` header file in the C++ libigl library:
[moments.h](https://github.com/libigl/libigl/blob/main/include/igl/moments.h).

Then we would create the [src/moments.cpp](src/moments.cpp) file in this project
which uses `Eigen::MatrixXN` for numeric types and `Eigen::MatrixXI` for integer
types. Typically this requires a simple wrapper around the function matching
its signature to these types and some boilerplate `void bind_moments(...` code which adds the function to the python module.

Simply adding this `.cpp` file will be enough to add the bindings on the next
build.

If submitting a pull request with a new binding, please also add an execution
test in `tests/test_all.py` to ensure the binding can at least be called as
expected.


### Packaging a wheel from an existing build

If you already have a compiled build directory, you can package it into a
`.whl` without recompiling and install that wheel into other virtual
environments on the same machine:

```
python -m pip wheel --no-build-isolation --no-deps -Cbuild-dir=build -w wheelhouse .
pip install wheelhouse/libigl-*.whl
```

The `--no-deps` flag skips bundling numpy/scipy (the target environment must
have them already). No compiler or CMake is required in the target environment.

## Testing cibuildwheel locally

To build and test the Pyodide wheel on Linux or macOS, use Python 3.14 and
Node.js 24:

```sh
python -m pip install cibuildwheel==4.3.5
python -m cibuildwheel --platform pyodide --output-dir wheelhouse
```

Install whichever version of Python from the [official website](https://www.python.org/downloads/) and then run:

    
    /Library/Frameworks/Python.framework/Versions/3.11/bin/python3.11 -m venv venv-official-3.11
    source venv-official-3.11/bin/activate
    python -m pip install cibuildwheel
    CIBW_BUILD="cp311-*" python -m cibuildwheel --output-dir wheelhouse --platform macos

## Downloading all the artifacts

A successful [.github/workflows/wheels.yml](.github/workflows/wheels.yml) run will a lot of `.whl` files. To download these all at once, you can use the following command:

    mkdir wheelhouse
    cd wheelhouse
    gh run download [runid]

Then these can be uploaded to pypi using:

    for f in wheelhouse/*/*.whl wheelhouse/*/*.tar.gz; do
        python3 -m twine upload --repository pypi "$f" || echo "Skipping failed upload: $f"
    done

## Acknowledgements

The original python bindings were generated and maintained by
[@teseoch](https://github.com/teseoch),
[@KarlLeell](https://github.com/KarlLeell),
[@fwilliams](https://github.com/fwilliams),
[@skoch9](https://github.com/skoch9), and
[@danielepanozzo](https://github.com/danielepanozzo)

The modern python bindings (since 2.5.4.dev0) can largely be blamed on
[@alecjacobson](https://github.com/alecjacobson).

## Exact ray and closest-point queries

The `igl.predicates` module exposes exact ray hit classification/order and
closest-feature selection. Signed distances retain an exact inside/on/outside
sign; their magnitudes and positive barycentric values are approximate.
For a closed, embedded, outward-oriented, vertex-manifold triangle mesh with
nondegenerate faces:

```python
import igl
from igl import predicates

# V: (#V, 3) vertices; F: (#F, 3) triangle indices; P: (#P, 3) query points.
B1, B2, leaf = igl.eytzinger_aabb(*igl.box_simplices(V, F))
TT, TTi = igl.triangle_triangle_adjacency(F)
exposure = predicates.exact_mesh_feature_exposure(V, F, TT, TTi)
S, I, bary = predicates.approximate_signed_distance_exact_sign(
    P, V, F, B1, B2, leaf, exposure)
# The uncached overload takes TT, TTi in place of exposure.
```

`S < 0` means inside, `S > 0` outside, and `S == 0` exactly on the surface.
`I` selects a triangle containing an exact globally closest point, with the
lowest triangle index winning an exact tie. One, two, or three positive entries
in a row of `bary` identify its exact vertex, open edge, or open face. This
support and the sign of `S` survive underflow. Reconstruct approximate closest
coordinates with `np.einsum('ij,ijk->ik', bary, V[F[I]])`.

Reuse the tree and exposure for later batches; rebuild both after changing the
mesh. Coordinates use float64 (float32 inputs promote exactly); indices use
int64. Global mesh validity and cache freshness are caller preconditions.
Exact arithmetic follows the C++ predicates' finite-input, exponent-range,
round-to-nearest, and gradual-underflow contract. Extreme exponent spans can
raise an exception; distance magnitudes may overflow. The batch wrapper releases
the GIL and retains C++ parallelism; inputs must stay unchanged during a call.

For unsigned queries, `predicates.point_mesh_closest_point(q, V, F, B1, B2, leaf)`
returns `(distance, I, bary)` and supports degenerate triangles. The lower-level
`exact_point_triangle_closest_feature`,
`exact_point_triangle_squared_distance_compare`,
`exact_point_mesh_closest_triangle`, and `exact_point_mesh_classify` functions
are also available.

`predicates.exact_ray_mesh_intersect(source, dir, V, F, B1, B2, leaf)` returns the
first transverse hit's triangle index, or `-1`. Use `exact_ray_mesh_intersect_all`
for an int64 array of all hit indices in exact near-to-far order. Omitting the
tree builds one per call. Coplanar triangles are ignored and equal-distance
hit order is unspecified. `exact_ray_triangle_intersect` and
`exact_ray_triangle_hit_compare` expose the underlying predicates; the core
`igl.eytzinger_aabb_ray_intersection` accepts Python predicate callbacks.
