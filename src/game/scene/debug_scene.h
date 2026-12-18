#pragma once

struct Game;

#include "core/container/ring_buffer.h"
#include "game/physics.h"

#include <raylib.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

struct EntityID {
	size_t value;
	bool operator==(const EntityID& other) const = default;
};

template <>
struct std::hash<EntityID> {
	size_t operator()(const EntityID& id) const noexcept {
		return std::hash<size_t>()(id.value);
	}
};

struct InteractionState {
	bool is_hovered = false;
};

template <typename T>
using EntityComponentMap = std::unordered_map<EntityID, T>;

struct EntityClickedEvent {
	EntityID entity_id;
};

class DebugScene {
public:
	void initialize(Game* game);
	void deinitialize(Game* game);

	void update(Game* game);
	void render(const Game& game) const;

private:
	EntityComponentMap<Rectangle> m_rectangles;
	EntityComponentMap<InteractionState> m_interactions;
	EntityComponentMap<std::string> m_debug_names;

	RingBuffer<EntityClickedEvent> m_click_events = { 10 };
};
