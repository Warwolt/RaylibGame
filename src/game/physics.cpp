#include "game/physics.h"

#include <raymath.h>

static Vector2 rect_top_left(Rectangle rect) {
	return { rect.x, rect.y };
}

static Vector2 rect_top_right(Rectangle rect) {
	return { rect.x + rect.width, rect.y };
}

static Vector2 rect_bottom_left(Rectangle rect) {
	return { rect.x, rect.y + rect.height };
}

static Vector2 rect_bottom_right(Rectangle rect) {
	return { rect.x + rect.width, rect.y + rect.height };
}

static Vector2 Vector2Orthogonal(Vector2 v) {
	return Vector2 { -v.y, v.x };
}

std::vector<LineSegment> rectangle_line_segments(Rectangle rect) {
	const Vector2 top_left = rect_top_left(rect);
	const Vector2 top_right = rect_top_right(rect);
	const Vector2 bottom_left = rect_bottom_left(rect);
	const Vector2 bottom_right = rect_bottom_right(rect);
	return {
		LineSegment { top_left, top_right }, // top
		LineSegment { top_left, bottom_left }, // left
		LineSegment { bottom_left, bottom_right }, // bottom
		LineSegment { top_right, bottom_right }, // right
	};
}

std::optional<Vector2> segment_segment_intersection(LineSegment a, LineSegment b) {
	const Vector2 delta_a = a.end - a.start;
	const Vector2 delta_b = b.end - b.start;
	const Vector2 delta_a_orthogonal = Vector2Orthogonal(delta_a);
	const Vector2 delta_b_orthogonal = Vector2Orthogonal(delta_b);
	const Vector2 delta_ab = b.start - a.start;
	const Vector2 delta_ba = a.start - b.start;

	// Check if segments are parallel
	if (Vector2DotProduct(delta_a, delta_b_orthogonal) == 0) {
		return {};
	}

	// Compute segment parameter values t and u
	const float t = Vector2DotProduct(delta_ab, delta_b_orthogonal) / Vector2DotProduct(delta_a, delta_b_orthogonal);
	const float u = Vector2DotProduct(delta_ba, delta_a_orthogonal) / Vector2DotProduct(delta_b, delta_a_orthogonal);

	// Segments intersect if parameters t and u are both in range [0, 1]
	const bool t_in_range = 0.0f <= t && t <= 1.0f;
	const bool u_in_range = 0.0f <= u && u <= 1.0f;
	if (!t_in_range || !u_in_range) {
		return {};
	}

	// Return point of intersection
	return a.start + t * delta_a;
}

std::vector<Vector2> segment_rectangle_intersections(LineSegment segment, Rectangle rectangle) {
	std::vector<Vector2> intersections;
	for (LineSegment rect_side : rectangle_line_segments(rectangle)) {
		if (std::optional<Vector2> intersection = segment_segment_intersection(segment, rect_side)) {
			intersections.push_back(intersection.value());
		}
	}
	return intersections;
}

std::pair<Rectangle, Rectangle> resolve_collision(Rectangle rect1, Vector2 delta1, Rectangle rect2, Vector2 delta2) {
	const Vector2 rect1_top_left = rect_top_left(rect1);
	const Vector2 rect1_top_righ = rect_top_right(rect1);
	const Vector2 rect1_bottom_left = rect_bottom_left(rect1);
	const Vector2 rect1_bottom_right = rect_bottom_right(rect1);
	const std::vector<LineSegment> rect1_corner_extrusions = {
		{ .start = rect1_top_left, .end = rect1_top_left + delta1 },
		{ .start = rect1_top_righ, .end = rect1_top_righ + delta1 },
		{ .start = rect1_bottom_left, .end = rect1_bottom_left + delta1 },
		{ .start = rect1_bottom_right, .end = rect1_bottom_right + delta1 },
	};
	Vector2 collided_delta1 = delta1;
	for (LineSegment rect1_corner_extrusion : rect1_corner_extrusions) {
		std::vector<Vector2> intersections = segment_rectangle_intersections(rect1_corner_extrusion, rect2);
		for (Vector2 intersection : intersections) {
			const Vector2 delta = intersection - rect1_corner_extrusion.start;
			if (Vector2LengthSqr(delta) < Vector2LengthSqr(collided_delta1)) {
				collided_delta1 = delta;
			}
		}
	}

	return std::make_pair(rect1 + collided_delta1, rect2);
}
