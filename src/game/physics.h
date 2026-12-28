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
Vector2 clamp_delta_to_obstacle(Rectangle source, Vector2 delta, Rectangle obstacle);

// Rectangle move_and_collide(Rectangle rectangle, Vector2 delta, Rectangle obstacle);
