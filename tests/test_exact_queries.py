"""Exercise exact query bindings, array contracts, and reusable preprocessing."""

import numpy as np
import pytest
import igl
from igl import predicates as pred


def tetrahedron(dtype=np.float64):
    vertices = np.array(
        [[0, 0, 0], np.array([1, 0, 0], dtype=np.float64), [0, 1, 0], [0, 0, 1]],
        dtype=dtype,
    )
    faces = np.array([[0, 1, 3], [0, 2, 1], [0, 3, 2], [1, 2, 3]], dtype=np.int64)
    return vertices, faces


def tree(vertices, faces):
    return igl.eytzinger_aabb(*igl.box_simplices(vertices, faces))


@pytest.mark.parametrize("dtype", [np.float32, np.float64])
@pytest.mark.parametrize("layout", ["C", "F", "strided"])
def test_signed_distance_features(dtype, layout):
    """Preserve exact signs and feature support with both cache overloads and layouts."""
    vertices, faces = tetrahedron(dtype)
    points = np.array(
        [
            [0.125, 0.125, 0.125],
            [0.25, 0.25, -1],
            np.array([0.5, -1, -1], dtype=np.float64),
            [-1, -1, -1],
            [0, 0, 0],
        ],
        dtype=dtype,
    )
    if layout == "strided":
        vertices = np.repeat(vertices, 2, axis=1)[:, ::2]
        points = np.repeat(points, 2, axis=1)[:, ::2]
        faces = np.repeat(faces, 2, axis=1)[:, ::2]
    else:
        vertices, points, faces = (
            np.array(x, order=layout) for x in [vertices, points, faces]
        )
    faces = faces.astype(np.int32)
    vertices.flags.writeable = points.flags.writeable = faces.flags.writeable = False
    boxes = tree(vertices, faces)
    neighbors = igl.triangle_triangle_adjacency(faces)
    exposure = pred.exact_mesh_feature_exposure(vertices, faces, *neighbors)
    expected_signs = [-1, 1, 1, 1, 0]
    expected_distance = [-0.125, 1, np.sqrt(2), np.sqrt(3), 0]
    previous = None
    for data in [neighbors, (exposure,)]:
        distance, indices, bary = pred.approximate_signed_distance_exact_sign(
            points, vertices, faces, *boxes, *data
        )
        np.testing.assert_equal(distance.dtype, np.float64)
        np.testing.assert_equal(indices.dtype, np.int64)
        np.testing.assert_equal(bary.dtype, np.float64)
        np.testing.assert_array_equal(np.sign(distance), expected_signs)
        np.testing.assert_array_equal(np.count_nonzero(bary, axis=1), [3, 3, 2, 1, 1])
        np.testing.assert_array_equal(bary >= 0, True)
        np.testing.assert_allclose(distance, expected_distance)
        np.testing.assert_array_equal(np.signbit(distance[-1]), False)
        closest = np.einsum("ij,ijk->ik", bary, vertices[faces[indices]])
        np.testing.assert_allclose(
            np.linalg.norm(points - closest, axis=1), np.abs(distance)
        )
        if previous is not None:
            for actual, expected in zip((distance, indices, bary), previous):
                np.testing.assert_array_equal(actual, expected)
        previous = distance, indices, bary
        for point, index, weights, signed in zip(points, indices, bary, distance):
            np.testing.assert_equal(
                pred.exact_point_mesh_closest_triangle(point, vertices, faces, *boxes),
                index,
            )
            unsigned, face, support = pred.point_mesh_closest_point(
                point, vertices, faces, *boxes
            )
            np.testing.assert_equal(face, index)
            np.testing.assert_array_equal(support, weights)
            np.testing.assert_allclose(unsigned, abs(signed))
            location = pred.exact_point_mesh_classify(
                point, vertices, faces, index, *data
            )
            np.testing.assert_equal(location.value, int(np.sign(signed)))
    # Exposure accessors return copies; inspecting/editing these cannot corrupt the cache.
    labels = exposure.edges
    labels[:] = 42
    np.testing.assert_array_equal(exposure.edges, 1)
    np.testing.assert_array_equal(exposure.vertices, 1)


def test_point_triangle_features_and_ties():
    """Distinguish exact vertices, open edges, faces, and shared-feature ties."""
    a, b, c = np.array([[0.0, 0, 0], [1, 0, 0], [0, 1, 0]])
    cases = [
        ([-1, -1, 0], pred.ClosestPointFeature.VERTEX, 0),
        ([0.5, -1, 0], pred.ClosestPointFeature.EDGE, 0),
        ([0.25, 0.25, 1], pred.ClosestPointFeature.FACE, 0),
    ]
    for point, expected, feature_id in cases:
        point = np.asarray(point, dtype=np.float64)
        feature, index = pred.exact_point_triangle_closest_feature(point, a, b, c)
        np.testing.assert_equal(feature, expected)
        np.testing.assert_equal(index, feature_id)
    np.testing.assert_equal(
        pred.exact_point_triangle_squared_distance_compare(
            np.array([0, 0, 1], dtype=np.float64), a, b, c, a, c, b
        ),
        0,
    )
    np.testing.assert_equal(
        pred.exact_point_triangle_squared_distance_compare(
            np.array([0, 0, 1], dtype=np.float64), a, b, c, a + 3, b + 3, c + 3
        ),
        -1,
    )
    np.testing.assert_equal(
        pred.exact_point_triangle_squared_distance_compare(
            np.array([0, 0, 1], dtype=np.float64), a + 3, b + 3, c + 3, a, b, c
        ),
        1,
    )
    feature, index = pred.exact_point_triangle_closest_feature(
        np.array([2, 1, 0], dtype=np.float64), a, b, b
    )
    np.testing.assert_equal((feature, index), (pred.ClosestPointFeature.VERTEX, 1))
    vertices, faces = tetrahedron()
    boxes = tree(vertices, faces)
    # Two adjacent triangles share the closest open edge: smallest face wins.
    np.testing.assert_equal(
        pred.exact_point_mesh_closest_triangle(
            np.array([0.5, -1, -1], dtype=np.float64), vertices, faces, *boxes
        ),
        0,
    )


def test_ray_predicates_exact_fallback_and_order():
    """Keep exact ray hits and order when the rounded determinant vanishes."""
    epsilon = 2.0**-52
    near = np.array([[0, 0, 1], [1, 1 + epsilon, 1], [1 - epsilon, 1, 1]])
    far = near + [0, 0, 1]
    origin, direction = np.array([0.0, 0, 0]), np.array([0.0, 0, 1])
    np.testing.assert_equal(
        pred.exact_ray_triangle_intersect(origin, direction, *near),
        pred.RayTriangleIntersection.HIT,
    )
    np.testing.assert_equal(
        pred.exact_ray_triangle_intersect(
            np.array([0, 0, 1], dtype=np.float64),
            np.array([1, 0, 0], dtype=np.float64),
            *near,
        ),
        pred.RayTriangleIntersection.COPLANAR,
    )
    np.testing.assert_equal(
        pred.exact_ray_triangle_intersect(origin, -direction, *near),
        pred.RayTriangleIntersection.NONE,
    )
    np.testing.assert_equal(
        pred.exact_ray_triangle_hit_compare(origin, direction, *near, *far), -1
    )
    np.testing.assert_equal(
        pred.exact_ray_triangle_hit_compare(origin, direction, *far, *near), 1
    )
    np.testing.assert_equal(
        pred.exact_ray_triangle_hit_compare(origin, direction, *near, *near[::-1]), 0
    )
    vertices = np.vstack((far, near))
    faces = np.arange(6, dtype=np.int64).reshape(2, 3)
    boxes = tree(vertices, faces)
    for prebuilt in [(), boxes]:
        np.testing.assert_equal(
            pred.exact_ray_mesh_intersect(
                origin, direction, vertices, faces, *prebuilt
            ),
            1,
        )
        hits = pred.exact_ray_mesh_intersect_all(
            origin, direction, vertices, faces, *prebuilt
        )
        np.testing.assert_equal(hits.dtype, np.int64)
        np.testing.assert_array_equal(hits, [1, 0])
        np.testing.assert_equal(
            pred.exact_ray_mesh_intersect(
                origin, -direction, vertices, faces, *prebuilt
            ),
            -1,
        )
        np.testing.assert_equal(
            pred.exact_ray_mesh_intersect_all(
                origin, -direction, vertices, faces, *prebuilt
            ).size,
            0,
        )
    # A direction smaller than the origin's ULP must not disappear.
    high = float(2**60)
    np.testing.assert_equal(
        pred.exact_ray_triangle_intersect(
            np.array([0, 0, high], dtype=np.float64),
            direction,
            np.array([-1, -1, high + 256], dtype=np.float64),
            np.array([1, -1, high + 256], dtype=np.float64),
            np.array([0, 1, high + 256], dtype=np.float64),
        ),
        pred.RayTriangleIntersection.HIT,
    )


def test_ray_tree_callbacks():
    """Run Python leaf predicates through the core traversal and propagate errors."""
    vertices = np.array(
        [[0.0, 0, 1], [1, 0, 1], [0, 1, 1], [0, 0, 2], [1, 0, 2], [0, 1, 2]]
    )
    faces = np.arange(6, dtype=np.int64).reshape(2, 3)
    boxes = tree(vertices, faces)
    visited = []

    def hit(index):
        visited.append(index)
        return True

    for first, expected in [(False, [0, 1]), (True, [0])]:
        ids = igl.eytzinger_aabb_ray_intersection(
            np.array([0.25, 0.25, 0], dtype=np.float64),
            np.array([0, 0, 1], dtype=np.float64),
            hit,
            lambda i, j: i < j,
            *boxes,
            first=first,
        )
        np.testing.assert_array_equal(ids, expected)
    np.testing.assert_array_equal(sorted(set(visited)), [0, 1])

    def broken(index):
        raise ValueError("callback failure")

    with pytest.raises(ValueError, match="callback failure"):
        igl.eytzinger_aabb_ray_intersection(
            np.array([0.25, 0.25, 0], dtype=np.float64),
            np.array([0, 0, 1], dtype=np.float64),
            broken,
            lambda i, j: i < j,
            *boxes,
        )


@pytest.mark.parametrize("side", [-1, 1])
def test_signed_distance_underflow(side):
    """Retain exact inside/on/outside signs below the smallest representable distance."""
    scale, tilt = 2.0**-1000, 2.0**-40
    vertices = np.array(
        [[0.0, 0, 0], [scale, side * scale * tilt, 0], [0, 0, scale], [0, -scale, 0]]
    )
    faces = np.array([[0, 2, 1], [0, 1, 3], [0, 3, 2], [1, 2, 3]], dtype=np.int64)
    points = np.array([[scale * tilt, 0, scale / 4], [0, 0, 0]])
    boxes, neighbors = tree(vertices, faces), igl.triangle_triangle_adjacency(faces)
    exposure = pred.exact_mesh_feature_exposure(vertices, faces, *neighbors)
    for data in [neighbors, (exposure,)]:
        distance, indices, bary = pred.approximate_signed_distance_exact_sign(
            points, vertices, faces, *boxes, *data
        )
        np.testing.assert_array_equal(distance, [-side * np.nextafter(0.0, 1.0), 0.0])
        np.testing.assert_equal(np.signbit(distance[1]), False)
        np.testing.assert_equal(indices[0], 0)
        np.testing.assert_array_equal(bary[0] > 0, True)


def test_barycentric_underflow():
    """Keep all exact open-face weights positive when one would round to zero."""
    magnitude, tiny = 2.0**140, 2.0**-140
    vertices = np.array([[0.0, 0, 0], [magnitude, tiny, 0], [0, magnitude, tiny]])
    faces = np.array([[0, 1, 2]], dtype=np.int64)
    distance, index, bary = pred.point_mesh_closest_point(
        np.array([0, tiny, 0], dtype=np.float64),
        vertices,
        faces,
        *tree(vertices, faces),
    )
    np.testing.assert_equal(index, 0)
    np.testing.assert_array_equal(bary > 0, True)
    np.testing.assert_equal(bary[1], np.nextafter(0.0, 1.0))
    np.testing.assert_allclose(distance / 2.0**-420, 1)


@pytest.mark.parametrize("cached", [False, True])
def test_batch_empty_parallel_and_errors(cached):
    """Return empty batches, match repeated queries, and propagate worker exceptions."""
    vertices, faces = tetrahedron()
    boxes, neighbors = tree(vertices, faces), igl.triangle_triangle_adjacency(faces)
    data = (
        (pred.exact_mesh_feature_exposure(vertices, faces, *neighbors),)
        if cached
        else neighbors
    )

    def evaluate(points):
        return pred.approximate_signed_distance_exact_sign(
            points, vertices, faces, *boxes, *data
        )

    outputs = evaluate(np.empty((0, 3)))
    for actual, shape in zip(outputs, [(0,), (0,), (0, 3)]):
        np.testing.assert_equal(actual.shape, shape)
    points = np.tile([[0.125, 0.125, 0.125]], (10000, 1))
    for actual, single in zip(evaluate(points), evaluate(points[:1])):
        np.testing.assert_array_equal(actual, np.repeat(single, 10000, axis=0))
    points[-1, 0] = np.nan
    with pytest.raises(ValueError):
        evaluate(points)
    with pytest.raises(ValueError):
        evaluate(np.empty((2, 2)))


def test_invalid_shapes_indices_and_empty_tree():
    """Reject malformed arrays safely and preserve empty-tree return contracts."""
    vertices, faces = tetrahedron()
    with pytest.raises(IndexError):
        igl.box_simplices(vertices, np.array([[0, 1, 9]], dtype=np.int64))
    with pytest.raises(ValueError):
        igl.eytzinger_aabb(np.zeros((2, 3)), np.ones((1, 3)))
    with pytest.raises(ValueError):
        igl.eytzinger_aabb(np.ones((1, 3)), np.zeros((1, 3)))
    empty_v, empty_f = np.empty((0, 3)), np.empty((0, 3), dtype=np.int64)
    boxes = tree(empty_v, empty_f)
    np.testing.assert_equal(
        pred.exact_point_mesh_closest_triangle(
            np.array([0, 0, 0], dtype=np.float64), empty_v, empty_f, *boxes
        ),
        -1,
    )
    with pytest.raises(ValueError):
        pred.point_mesh_closest_point(
            np.array([0, 0, 0], dtype=np.float64), empty_v, empty_f, *boxes
        )
    np.testing.assert_equal(
        pred.exact_ray_mesh_intersect(
            np.array([0, 0, 0], dtype=np.float64),
            np.array([0, 0, 1], dtype=np.float64),
            empty_v,
            empty_f,
        ),
        -1,
    )
    with pytest.raises(TypeError):
        pred.exact_point_triangle_closest_feature(
            np.array([0, 0], dtype=np.float64), *vertices[:3]
        )
