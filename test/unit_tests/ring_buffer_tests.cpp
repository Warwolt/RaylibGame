#include <gtest/gtest.h>

#include "core/container/ring_buffer.h"

TEST(RingBufferTests, InitiallyEmpty) {
	RingBuffer<int> buffer;

	EXPECT_TRUE(buffer.empty());
	EXPECT_EQ(buffer.capacity(), 0);
	EXPECT_EQ(buffer.size(), 0);
}

TEST(RingBufferTests, PushElement_WithZeroCapacity_ThrowsException) {
	RingBuffer<int> buffer;

	EXPECT_THROW(buffer.push_back(123), std::runtime_error);
}

TEST(RingBufferTests, PushElement_IncreasesSize) {
	RingBuffer<int> buffer = RingBuffer<int>(5);

	buffer.push_back(123);

	EXPECT_FALSE(buffer.empty());
	EXPECT_EQ(buffer.size(), 1);
}

TEST(RingBufferTests, PushElement_SizeEqualsCapacity_NothingPushed) {
	RingBuffer<int> buffer = RingBuffer<int>(2);

	buffer.push_back(11);
	buffer.push_back(22);
	buffer.push_back(33);

	EXPECT_EQ(buffer.size(), 2);
}

TEST(RingBufferTests, PopElement_DecreasesSize) {
	RingBuffer<int> buffer = RingBuffer<int>(5);

	buffer.push_back(123);
	buffer.pop_front();

	EXPECT_TRUE(buffer.empty());
	EXPECT_EQ(buffer.size(), 0);
}

TEST(RingBufferTests, PopElement_EmptyBuffer_NothingPopped) {
	RingBuffer<int> buffer = RingBuffer<int>(5);

	std::optional<int> value = buffer.pop_front();

	EXPECT_TRUE(buffer.empty());
	EXPECT_FALSE(value.has_value());
}

TEST(RingBufferTests, PopElement_AfterPushing_GetsValuesInOrder) {
	RingBuffer<int> buffer = RingBuffer<int>(5);

	buffer.push_back(11);
	buffer.push_back(22);
	buffer.push_back(33);

	EXPECT_EQ(buffer.pop_front(), 11);
	EXPECT_EQ(buffer.pop_front(), 22);
	EXPECT_EQ(buffer.pop_front(), 33);
}

TEST(RingBufferTests, Iterator_StartsFromLastPushedElement_EndsAtLastPushedElement) {
	RingBuffer<int> buffer = RingBuffer<int>(5);

	buffer.push_back(11);
	buffer.push_back(22);
	buffer.push_back(33);
	buffer.push_back(44);
	buffer.push_back(55);

	buffer.pop_front();

	buffer.push_back(66);

	std::vector<int> values;
	for (int value : buffer) {
		values.push_back(value);
	}

	EXPECT_EQ(values[0], 22);
	EXPECT_EQ(values[1], 33);
	EXPECT_EQ(values[2], 44);
	EXPECT_EQ(values[3], 55);
	EXPECT_EQ(values[4], 66);
}

TEST(RingBufferTests, Clear_RemovesElements_ResetsSize) {
	RingBuffer<int> buffer = RingBuffer<int>(5);

	buffer.push_back(11);
	buffer.push_back(22);
	buffer.push_back(33);
	buffer.clear();

	std::vector<int> values;
	for (int value : buffer) {
		values.push_back(value);
	}

	EXPECT_TRUE(values.empty());
	EXPECT_TRUE(buffer.empty());
	EXPECT_EQ(buffer.size(), 0);
}
