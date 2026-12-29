#pragma once

#include <raylib.h>

#include <optional>
#include <utility>
#include <vector>

struct LineSegment {
	Vector2 start;
	Vector2 end;
};

struct CollisionInfo {
	Vector2 travel; // distance travelled before collision
};

std::optional<Vector2> segment_segment_intersection(LineSegment lhs, LineSegment rhs);
std::vector<Vector2> segment_rectangle_intersections(LineSegment segment, Rectangle rectangle);

CollisionInfo collide_with_obstacle(Rectangle source, Vector2 delta, Rectangle obstacle);
