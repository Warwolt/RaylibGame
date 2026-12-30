#pragma once

#include <raylib.h>

#include <optional>
#include <utility>
#include <vector>

struct LineSegment {
	Vector2 start;
	Vector2 end;
};

struct Intersection {
	Vector2 position;
	LineSegment first_collider;
	LineSegment second_collider;
};

struct Collision {
	Vector2 position; // where the collision occured
	Vector2 travel; // distance travelled before collision
	Vector2 remainder; //
	Vector2 normal; // pointing away from collided surface
};

std::optional<Intersection> segment_segment_intersection(LineSegment first, LineSegment second);
std::vector<Intersection> segment_rectangle_intersections(LineSegment segment, Rectangle rectangle);

std::optional<Collision> collide_with_obstacle(Rectangle source, Vector2 delta, Rectangle obstacle);
std::optional<Collision> move_and_collide(Rectangle* source, Vector2 delta, Rectangle obstacle);
