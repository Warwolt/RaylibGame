#include "game/physics.h"

#include "test/snapshots.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <raylib.h>
#include <raymath.h>

#include <ostream>

static void PrintTo(const Rectangle& rectangle, std::ostream* os) {
	*os << "Rectangle { x = " << rectangle.x << ", y = " << rectangle.y << ", width = " << rectangle.width
		<< ", height = " << rectangle.height << " }";
}

constexpr int SCREEN_WIDTH = 200;
constexpr int SCREEN_HEIGHT = 200;
constexpr Vector2 SCREEN_SIZE = { SCREEN_WIDTH, SCREEN_HEIGHT };

template <typename T>
static std::vector<T> to_vector(const std::optional<T>& value) {
	return value.has_value() ? std::vector<T> { *value } : std::vector<T> {};
}

template <typename T>
static std::vector<T> operator+(const std::vector<T>& lhs, const std::vector<T>& rhs) {
	std::vector<T> result;
	result.reserve(lhs.size() + rhs.size());
	result.insert(result.end(), lhs.begin(), lhs.end());
	result.insert(result.end(), rhs.begin(), rhs.end());
	return result;
}

static Image render_segment_segment_intersections(std::vector<LineSegment> segments, std::vector<Vector2> intersections) {
	return snapshots::render_image(SCREEN_SIZE, [&]() {
		// Draw segments
		for (LineSegment segment : segments) {
			Raylib_DrawLineV(segment.start, segment.end, GREEN);
		}

		// Draw intersections
		for (Vector2 intersection : intersections) {
			Raylib_DrawCircleV(intersection, 3.0f, RED);
		}
	});
}

static Image render_segment_rectangle_intersections(LineSegment segment, Rectangle rectangle, std::vector<Vector2> intersections) {
	return snapshots::render_image(SCREEN_SIZE, [&]() {
		// Draw segment and rectangle
		Raylib_DrawLineV(segment.start, segment.end, GREEN);
		Raylib_DrawRectangleLinesEx(rectangle, 1.0f, GREEN);

		// Draw intersections
		for (Vector2 intersection : intersections) {
			Raylib_DrawCircleV(intersection, 3.0f, RED);
		}
	});
}

static Image render_rectangles(std::vector<Rectangle> rectangles) {
	return snapshots::render_image(SCREEN_SIZE, [&]() {
		for (size_t i = 0; i < rectangles.size(); i++) {
			// Draw rectangle
			const Rectangle rectangle = rectangles[i];
			Raylib_DrawRectangleLinesEx(rectangle, 1.0f, GREEN);
		}
	});
}

static Image render_displaced_rectangles(std::vector<Rectangle> rectangles, std::vector<Vector2> deltas) {
	return snapshots::render_image(SCREEN_SIZE, [&]() {
		/* Render rectangles */
		for (Rectangle rectangle : rectangles) {
			Raylib_DrawRectangleLinesEx(rectangle, 1.0f, GREEN);
		}

		/* Render displacement vectors */
		for (size_t i = 0; i < rectangles.size(); i++) {
			const Rectangle rectangle = rectangles[i];
			if (i < deltas.size() && deltas[i] != Vector2 { 0, 0 }) {
				// Line
				const Vector2 delta = deltas[i];
				const Vector2 start = { rectangle.x + rectangle.width / 2, rectangle.y + rectangle.height / 2 };
				const Vector2 end = start + delta;
				Raylib_DrawLineV(start, end, YELLOW);

				// Arrow head
				const float arrow_size = 6.0f;
				const Vector2 direction = Vector2Normalize(delta);
				const Vector2 perpendicular = { direction.y, -direction.x };
				const Vector2 base = end - Vector2Scale(direction, arrow_size);
				const Vector2 left = base + Vector2Scale(perpendicular, arrow_size / 2);
				const Vector2 right = base - Vector2Scale(perpendicular, arrow_size / 2);
				Raylib_DrawTriangle(end, left, right, YELLOW);

				// Displaced rectangle
				Raylib_DrawRectangleLinesEx(rectangle + delta, 1.0f, YELLOW);
			}
		}
	});
}

class PhysicsSnapshotTests : public ::testing::Test {
public:
	static void SetUpTestSuite() {
		Raylib_SetTraceLogLevel(LOG_WARNING);
		Raylib_SetConfigFlags(FLAG_WINDOW_HIDDEN);
		Raylib_InitWindow(1, 1, "Snapshot Test");
	}

	static void TearDownTestSuite() {
		Raylib_CloseWindow();
	}
};

#pragma region Intersections

TEST_F(PhysicsSnapshotTests, Intersections_SegmentSegment_ParallellSegments_NoIntersections) {
	const LineSegment segment_a = { .start = { 50, 50 }, .end = { 150, 150 } };
	const LineSegment segment_b = { .start = { 70, 50 }, .end = { 170, 150 } };

	const std::optional<Vector2> intersection = segment_segment_intersection(segment_a, segment_b);
	const Image image = render_segment_segment_intersections({ segment_a, segment_b }, to_vector(intersection));

	EXPECT_EQ(intersection, std::nullopt);
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentSegment_CrossingLines_OneIntersection) {
	const LineSegment segment_a = { .start = { 50, 50 }, .end = { 150, 150 } };
	const LineSegment segment_b = { .start = { 150, 50 }, .end = { 50, 150 } };

	const std::optional<Vector2> intersection = segment_segment_intersection(segment_a, segment_b);
	const Image image = render_segment_segment_intersections({ segment_a, segment_b }, to_vector(intersection));

	EXPECT_EQ(intersection, Vector2(100, 100));
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentSegment_Triangle_ThreeIntersections) {
	const LineSegment segment_a = { .start = { 50, 50 }, .end = { 150, 150 } };
	const LineSegment segment_b = { .start = { 150, 50 }, .end = { 50, 150 } };
	const LineSegment segment_c = { .start = { 50, 75 }, .end = { 150, 75 } };

	const std::optional<Vector2> intersection1 = segment_segment_intersection(segment_a, segment_b);
	const std::optional<Vector2> intersection2 = segment_segment_intersection(segment_a, segment_c);
	const std::optional<Vector2> intersection3 = segment_segment_intersection(segment_b, segment_c);
	const std::vector<Vector2> intersections = to_vector(intersection1) + to_vector(intersection2) + to_vector(intersection3);
	const Image image = render_segment_segment_intersections({ segment_a, segment_b, segment_c }, intersections);

	EXPECT_EQ(intersection1, Vector2(100, 100));
	EXPECT_EQ(intersection2, Vector2(75, 75));
	EXPECT_EQ(intersection3, Vector2(125, 75));
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentRectangle_Separated_NoIntersections) {
	const LineSegment segment = { .start = { 56, 100 }, .end = { 98, 100 } };
	const Rectangle rectangle = { .x = 105, .y = 80, .width = 40, .height = 40 };

	const std::vector<Vector2> intersections = segment_rectangle_intersections(segment, rectangle);
	const Image image = render_segment_rectangle_intersections(segment, rectangle, intersections);

	EXPECT_TRUE(intersections.empty());
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentRectangle_CrossingLeftSide_OneIntersection) {
	const LineSegment segment = { .start = { 84, 100 }, .end = { 126, 100 } };
	const Rectangle rectangle = { .x = 105, .y = 80, .width = 40, .height = 40 };

	const std::vector<Vector2> intersections = segment_rectangle_intersections(segment, rectangle);
	const Image image = render_segment_rectangle_intersections(segment, rectangle, intersections);

	const std::vector<Vector2> expected_intersections = { Vector2 { 105, 100 } };
	EXPECT_EQ(intersections, expected_intersections);
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentRectangle_DiagonalCrossing_TwoIntersections) {
	using namespace testing;
	const LineSegment segment = { .start = { 98, 101 }, .end = { 126, 73 } };
	const Rectangle rectangle = { .x = 105, .y = 80, .width = 40, .height = 40 };

	const std::vector<Vector2> intersections = segment_rectangle_intersections(segment, rectangle);
	const Image image = render_segment_rectangle_intersections(segment, rectangle, intersections);

	const std::vector<Vector2> expected_intersections = { Vector2 { 105, 94 }, Vector2 { 119, 80 } };
	EXPECT_THAT(intersections, UnorderedElementsAreArray(expected_intersections));
	EXPECT_SNAPSHOT_EQ(image);
}

#pragma endregion

#pragma region Collisions

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_NoMovement_NoChangeInPosition) {
	const Rectangle rectangle_a = { .x = 20, .y = 75, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 130, .y = 75, .width = 50, .height = 50 };
	const Vector2 delta = Vector2 { 0, 0 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_a, delta, rectangle_b);
	const Rectangle moved_rectangle_a = rectangle_a + collision.travel;
	const Image before_image = render_rectangles({ rectangle_a, rectangle_b });
	const Image after_image = render_rectangles({ moved_rectangle_a, rectangle_b });

	EXPECT_EQ(moved_rectangle_a, rectangle_a);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_MoveWithoutCollision_MoveFullAmount_Right) {
	const Rectangle rectangle_a = { .x = 20, .y = 75, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 130, .y = 75, .width = 50, .height = 50 };
	const Vector2 delta = { 55, 0 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_a, delta, rectangle_b);
	const Rectangle moved_rectangle_a = rectangle_a + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_a, rectangle_b }, { delta });
	const Image after_image = render_rectangles({ moved_rectangle_a, rectangle_b });

	const Rectangle expected_rectangle_a = { .x = 20 + delta.x, .y = 75 + delta.y, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_a, expected_rectangle_a);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_MoveWithoutCollision_MoveFullAmount_Left) {
	const Rectangle rectangle_a = { .x = 20, .y = 75, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 130, .y = 75, .width = 50, .height = 50 };
	const Vector2 delta = { -55, 0 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_b, delta, rectangle_a);
	const Rectangle moved_rectangle_b = rectangle_b + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_b, rectangle_a }, { delta });
	const Image after_image = render_rectangles({ rectangle_a, moved_rectangle_b });

	const Rectangle expected_rectangle_b = { .x = 130 + delta.x, .y = 75 + delta.y, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_b, expected_rectangle_b);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_MoveWithoutCollision_MoveFullAmount_Down) {
	const Rectangle rectangle_a = { .x = 75, .y = 20, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 75, .y = 130, .width = 50, .height = 50 };
	const Vector2 delta = { 0, 55 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_a, delta, rectangle_b);
	const Rectangle moved_rectangle_a = rectangle_a + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_a, rectangle_b }, { delta });
	const Image after_image = render_rectangles({ moved_rectangle_a, rectangle_b });

	const Rectangle expected_rectangle_a = { .x = 75 + delta.x, .y = 20 + delta.y, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_a, expected_rectangle_a);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_MoveWithoutCollision_MoveFullAmount_Up) {
	const Rectangle rectangle_a = { .x = 75, .y = 20, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 75, .y = 130, .width = 50, .height = 50 };
	const Vector2 delta = { 0, -55 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_b, delta, rectangle_a);
	const Rectangle moved_rectangle_b = rectangle_b + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_b, rectangle_a }, { delta });
	const Image after_image = render_rectangles({ rectangle_a, moved_rectangle_b });

	const Rectangle expected_rectangle_b = { .x = 75 + delta.x, .y = 130 + delta.y, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_b, expected_rectangle_b);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_MoveWithCollision_StopBeforeCollision_Right) {
	const Rectangle rectangle_a = { .x = 20, .y = 75, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 130, .y = 75, .width = 50, .height = 50 };
	const Vector2 delta = { 80, 0 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_a, delta, rectangle_b);
	const Rectangle moved_rectangle_a = rectangle_a + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_a, rectangle_b }, { delta });
	const Image after_image = render_rectangles({ moved_rectangle_a, rectangle_b });

	const Rectangle expected_rectangle_a = { .x = 80, .y = 75, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_a, expected_rectangle_a);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_MoveWithCollision_StopBeforeCollision_Left) {
	const Rectangle rectangle_a = { .x = 20, .y = 75, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 130, .y = 75, .width = 50, .height = 50 };
	const Vector2 delta = { -80, 0 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_b, delta, rectangle_a);
	const Rectangle moved_rectangle_b = rectangle_b + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_b, rectangle_a }, { delta });
	const Image after_image = render_rectangles({ rectangle_a, moved_rectangle_b });

	const Rectangle expected_rectangle_b = { .x = 70, .y = 75, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_b, expected_rectangle_b);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_MoveWithCollision_StopBeforeCollision_Down) {
	const Rectangle rectangle_a = { .x = 75, .y = 20, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 75, .y = 130, .width = 50, .height = 50 };
	const Vector2 delta = { 0, 80 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_a, delta, rectangle_b);
	const Rectangle moved_rectangle_a = rectangle_a + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_a, rectangle_b }, { delta });
	const Image after_image = render_rectangles({ moved_rectangle_a, rectangle_b });

	const Rectangle expected_rectangle_a = { .x = 75, .y = 80, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_a, expected_rectangle_a);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_MoveWithCollision_StopBeforeCollision_Up) {
	const Rectangle rectangle_a = { .x = 75, .y = 20, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 75, .y = 130, .width = 50, .height = 50 };
	const Vector2 delta = { 0, -80 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_b, delta, rectangle_a);
	const Rectangle moved_rectangle_b = rectangle_b + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_b, rectangle_a }, { delta });
	const Image after_image = render_rectangles({ rectangle_a, moved_rectangle_b });

	const Rectangle expected_rectangle_b = { .x = 75, .y = 70, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_b, expected_rectangle_b);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_SidesInContact_MoveAway_MoveFullAmount_Left) {
	const Rectangle rectangle_a = { .x = 80, .y = 75, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 130, .y = 75, .width = 50, .height = 50 };
	const Vector2 delta = { -55, 0 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_a, delta, rectangle_b);
	const Rectangle moved_rectangle_a = rectangle_a + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_a, rectangle_b }, { delta });
	const Image after_image = render_rectangles({ moved_rectangle_a, rectangle_b });

	const Rectangle expected_rectangle_a = { .x = 80 + delta.x, .y = 75 + delta.y, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_a, expected_rectangle_a);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_SidesInContact_MoveAway_MoveFullAmount_Right) {
	const Rectangle rectangle_a = { .x = 20, .y = 75, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 70, .y = 75, .width = 50, .height = 50 };
	const Vector2 delta = { 55, 0 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_b, delta, rectangle_a);
	const Rectangle moved_rectangle_b = rectangle_b + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_b, rectangle_a }, { delta });
	const Image after_image = render_rectangles({ rectangle_a, moved_rectangle_b });

	const Rectangle expected_rectangle_b = { .x = 70 + delta.x, .y = 75 + delta.y, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_b, expected_rectangle_b);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_SidesInContact_MoveAway_MoveFullAmount_Down) {
	const Rectangle rectangle_a = { .x = 75, .y = 20, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 75, .y = 70, .width = 50, .height = 50 };
	const Vector2 delta = { 0, 55 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_b, delta, rectangle_a);
	const Rectangle moved_rectangle_b = rectangle_b + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_b, rectangle_a }, { delta });
	const Image after_image = render_rectangles({ rectangle_a, moved_rectangle_b });

	const Rectangle expected_rectangle_b = { .x = 75 + delta.x, .y = 70 + delta.y, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_b, expected_rectangle_b);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_SidesInContact_MoveAway_MoveFullAmount_Up) {
	const Rectangle rectangle_a = { .x = 75, .y = 80, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 75, .y = 130, .width = 50, .height = 50 };
	const Vector2 delta = { 0, -55 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_a, delta, rectangle_b);
	const Rectangle moved_rectangle_a = rectangle_a + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_a, rectangle_b }, { delta });
	const Image after_image = render_rectangles({ moved_rectangle_a, rectangle_b });

	const Rectangle expected_rectangle_a = { .x = 75 + delta.x, .y = 80 + delta.y, .width = 50, .height = 50 };
	EXPECT_EQ(moved_rectangle_a, expected_rectangle_a);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_SidesInContact_MoveInwards_DoesNotMove_Right) {
	const Rectangle rectangle_a = { .x = 80, .y = 75, .width = 50, .height = 50 };
	const Rectangle rectangle_b = { .x = 130, .y = 75, .width = 50, .height = 50 };
	const Vector2 delta = { 30, 0 };

	const CollisionInfo collision = collide_with_obstacle(rectangle_a, delta, rectangle_b);
	const Rectangle moved_rectangle_a = rectangle_a + collision.travel;
	const Image before_image = render_displaced_rectangles({ rectangle_a, rectangle_b }, { delta });
	const Image after_image = render_rectangles({ moved_rectangle_a, rectangle_b });

	EXPECT_EQ(moved_rectangle_a, rectangle_a);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

#pragma endregion
