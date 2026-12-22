#pragma once

#include <raylib.h>

#include <optional>
#include <vector>

struct LineSegment {
	Vector2 start;
	Vector2 end;
};

std::vector<LineSegment> rectangle_line_segments(Rectangle rectangle);

std::optional<Vector2> segment_segment_intersection(LineSegment lhs, LineSegment rhs);
std::vector<Vector2> segment_rectangle_intersections(LineSegment segment, Rectangle rectangle);
