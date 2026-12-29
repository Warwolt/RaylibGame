#pragma once

#include <raylib.h>

#include <optional>
#include <utility>
#include <vector>

struct LineSegment {
	Vector2 start;
	Vector2 end;
};

struct Collision {
	Vector2 travel; // distance travelled before collision
};

std::optional<Vector2> segment_segment_intersection(LineSegment lhs, LineSegment rhs);
std::vector<Vector2> segment_rectangle_intersections(LineSegment segment, Rectangle rectangle);

std::optional<Collision> collide_with_obstacle(Rectangle source, Vector2 delta, Rectangle obstacle);
std::optional<Collision> move_and_collide(Rectangle* source, Vector2 delta, Rectangle obstacle);
