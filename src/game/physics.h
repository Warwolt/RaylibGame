#pragma once

#include <raylib.h>

#include <optional>
#include <utility>
#include <vector>

struct LineSegment {
	Vector2 start;
	Vector2 end;
};

std::optional<Vector2> segment_segment_intersection(LineSegment lhs, LineSegment rhs);
std::vector<Vector2> segment_rectangle_intersections(LineSegment segment, Rectangle rectangle);

// FIXME: rename to move_and_collide ? rect2 -> obstacle
Rectangle resolve_collision(Rectangle rect1, Vector2 delta, Rectangle rect2);
