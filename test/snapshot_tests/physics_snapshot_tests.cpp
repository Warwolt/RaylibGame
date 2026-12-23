#include "game/physics.h"

#include "test/snapshots.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <raylib.h>
#include <raymath.h>

constexpr int SCREEN_WIDTH = 100;
constexpr int SCREEN_HEIGHT = 100;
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
		for (Rectangle rectangle : rectangles) {
			Raylib_DrawRectangleLinesEx(rectangle, 1.0f, GREEN);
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
	const LineSegment segment_a = { .start = { 0, 0 }, .end = { 100, 100 } };
	const LineSegment segment_b = { .start = { 20, 0 }, .end = { 120, 100 } };

	const std::optional<Vector2> intersection = segment_segment_intersection(segment_a, segment_b);
	const Image image = render_segment_segment_intersections({ segment_a, segment_b }, to_vector(intersection));

	EXPECT_EQ(intersection, std::nullopt);
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentSegment_CrossingLines_OneIntersection) {
	const LineSegment segment_a = { .start = { 0, 0 }, .end = { 100, 100 } };
	const LineSegment segment_b = { .start = { 100, 0 }, .end = { 0, 100 } };

	const std::optional<Vector2> intersection = segment_segment_intersection(segment_a, segment_b);
	const Image image = render_segment_segment_intersections({ segment_a, segment_b }, to_vector(intersection));

	EXPECT_EQ(intersection, Vector2(50, 50));
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentSegment_Triangle_ThreeIntersections) {
	const LineSegment segment_a = { .start = { 0, 0 }, .end = { 100, 100 } };
	const LineSegment segment_b = { .start = { 100, 0 }, .end = { 0, 100 } };
	const LineSegment segment_c = { .start = { 0, 25 }, .end = { 100, 25 } };

	const std::optional<Vector2> intersection1 = segment_segment_intersection(segment_a, segment_b);
	const std::optional<Vector2> intersection2 = segment_segment_intersection(segment_a, segment_c);
	const std::optional<Vector2> intersection3 = segment_segment_intersection(segment_b, segment_c);
	const std::vector<Vector2> intersections = to_vector(intersection1) + to_vector(intersection2) + to_vector(intersection3);
	const Image image = render_segment_segment_intersections({ segment_a, segment_b, segment_c }, intersections);

	EXPECT_EQ(intersection1, Vector2(50, 50));
	EXPECT_EQ(intersection2, Vector2(25, 25));
	EXPECT_EQ(intersection3, Vector2(75, 25));
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentRectangle_Separated_NoIntersections) {
	const LineSegment segment = { .start = { 6, 50 }, .end = { 48, 50 } };
	const Rectangle rectangle = { .x = 55, .y = 30, .width = 40, .height = 40 };

	const std::vector<Vector2> intersections = segment_rectangle_intersections(segment, rectangle);
	const Image image = render_segment_rectangle_intersections(segment, rectangle, intersections);

	EXPECT_TRUE(intersections.empty());
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentRectangle_CrossingLeftSide_OneIntersection) {
	const LineSegment segment = { .start = { 34, 50 }, .end = { 76, 50 } };
	const Rectangle rectangle = { .x = 55, .y = 30, .width = 40, .height = 40 };

	const std::vector<Vector2> intersections = segment_rectangle_intersections(segment, rectangle);
	const Image image = render_segment_rectangle_intersections(segment, rectangle, intersections);

	const std::vector<Vector2> expected_intersections = { Vector2 { 55, 50 } };
	EXPECT_EQ(intersections, expected_intersections);
	EXPECT_SNAPSHOT_EQ(image);
}

TEST_F(PhysicsSnapshotTests, Intersections_SegmentRectangle_DiagonalCrossing_TwoIntersections) {
	using namespace testing;
	const LineSegment segment = { .start = { 48, 51 }, .end = { 76, 23 } };
	const Rectangle rectangle = { .x = 55, .y = 30, .width = 40, .height = 40 };

	const std::vector<Vector2> intersections = segment_rectangle_intersections(segment, rectangle);
	const Image image = render_segment_rectangle_intersections(segment, rectangle, intersections);

	const std::vector<Vector2> expected_intersections = { Vector2 { 55, 44 }, Vector2 { 69, 30 } };
	EXPECT_THAT(intersections, UnorderedElementsAreArray(expected_intersections));
	EXPECT_SNAPSHOT_EQ(image);
}

#pragma endregion

#pragma region Collisions

TEST_F(PhysicsSnapshotTests, Collisions_TwoRectangles_NoDisplacement_NoChangeInPosition) {
	const Rectangle rectangle_a = { .x = 5, .y = 30, .width = 40, .height = 40 };
	const Rectangle rectangle_b = { .x = 55, .y = 30, .width = 40, .height = 40 };
	const Vector2 delta_a = { 0, 0 };
	const Vector2 delta_b = { 0, 0 };

	const auto& [moved_rectangle_a, moved_rectangle_b] = resolve_collision(rectangle_a, delta_a, rectangle_b, delta_b);
	const Image before_image = render_rectangles({ rectangle_a, rectangle_b });
	const Image after_image = render_rectangles({ moved_rectangle_a, moved_rectangle_b });

	EXPECT_EQ(rectangle_a, moved_rectangle_a);
	EXPECT_EQ(rectangle_b, moved_rectangle_b);
	EXPECT_SNAPSHOT_EQ(before_image);
	EXPECT_SNAPSHOT_EQ(after_image);
}

#pragma endregion
