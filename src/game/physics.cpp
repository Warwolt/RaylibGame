#include "game/physics.h"

#include <raymath.h>

static Vector2 Vector2Orthogonal(Vector2 v) {
	return Vector2 { -v.y, v.x };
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

std::vector<Vector2> segment_rectangle_intersections(LineSegment segment, Rectangle rect) {
	std::vector<Vector2> intersections;

	const Vector2 top_left = { rect.x, rect.y };
	const Vector2 top_right = { rect.x + rect.width, rect.y };
	const Vector2 bottom_left = { rect.x, rect.y + rect.height };
	const Vector2 bottom_right = { rect.x + rect.width, rect.y + rect.height };

	const LineSegment top = { top_left, top_right };
	const LineSegment left = { top_left, bottom_left };
	const LineSegment bottom = { bottom_left, bottom_right };
	const LineSegment right = { top_right, bottom_right };

	const std::optional<Vector2> maybe_intersections[] = {
		segment_segment_intersection(segment, top),
		segment_segment_intersection(segment, left),
		segment_segment_intersection(segment, bottom),
		segment_segment_intersection(segment, right),
	};

	for (std::optional<Vector2> intersection : maybe_intersections) {
		if (intersection.has_value()) {
			intersections.push_back(intersection.value());
		}
	}

	return intersections;
}

std::optional<Collision> collide_with_obstacle(Rectangle source, Vector2 delta, Rectangle obstacle) {
	/* Compute collisions */
	const Vector2 source_center = {
		.x = source.x + source.width / 2,
		.y = source.y + source.height / 2,
	};
	const Vector2 obstacle_center = {
		.x = obstacle.x + obstacle.width / 2,
		.y = obstacle.y + obstacle.height / 2,

	};
	const Rectangle obstacle_source_minkowski_sum = {
		.x = obstacle.x - source.width / 2,
		.y = obstacle.y - source.height / 2,
		.width = obstacle.width + source.width,
		.height = obstacle.height + source.height,
	};
	const LineSegment delta_segment = { source_center, source_center + delta };
	const std::vector<Vector2> collisions = segment_rectangle_intersections(delta_segment, obstacle_source_minkowski_sum);

	/* Find closes collision */
	const float distance_before_sqr = Vector2DistanceSqr(source_center, obstacle_center);
	const float distance_after_sqr = Vector2DistanceSqr(source_center + delta, obstacle_center);
	const bool is_moving_towards_obstacle = distance_before_sqr > distance_after_sqr;
	std::optional<Vector2> closest_collision;
	float closest_collision_distance_sqr = 0.0f;
	for (Vector2 collision : collisions) {
		const float collision_distance_sqr = Vector2DistanceSqr(source_center, collision);
		const bool not_in_contact = collision_distance_sqr > 0;
		const bool should_collide = not_in_contact || is_moving_towards_obstacle; // if in contact, only allow moving away
		if (should_collide) {
			/* Compute closest collision */
			if (!closest_collision.has_value() || collision_distance_sqr < closest_collision_distance_sqr) {
				closest_collision_distance_sqr = collision_distance_sqr;
				closest_collision = collision;
			}
		}
	}

	/* Return collision */
	if (closest_collision.has_value()) {
		return Collision {
			.travel = closest_collision.value() - source_center,
		};
	} else {
		return {};
	}
}

std::optional<Collision> move_and_collide(Rectangle* source, Vector2 delta, Rectangle obstacle) {
	std::optional<Collision> collision = collide_with_obstacle(*source, delta, obstacle);
	*source = *source + (collision ? collision->travel : delta);
	return collision;
}
