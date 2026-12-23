#pragma once

#include <raylib.h>

#include <optional>
#include <utility>
#include <vector>

struct LineSegment {
	Vector2 start;
	Vector2 end;
};

std::vector<LineSegment> rectangle_line_segments(Rectangle rectangle);

std::optional<Vector2> segment_segment_intersection(LineSegment lhs, LineSegment rhs);
std::vector<Vector2> segment_rectangle_intersections(LineSegment segment, Rectangle rectangle);

std::pair<Rectangle, Rectangle> resolve_collision(Rectangle rect1, Vector2 delta1, Rectangle rect2, Vector2 delta2);
