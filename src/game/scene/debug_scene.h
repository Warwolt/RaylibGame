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
#include <variant>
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

struct MouseClickEvent {
	std::optional<EntityID> target;
	Vector2 position;
};

struct Event {
	std::variant<MouseClickEvent> value;

	inline MouseClickEvent* mouse_click_event() {
		return std::get_if<MouseClickEvent>(&this->value);
	}
};

struct PhysicsBody {
	Vector2 position;
	Rectangle rectangle;
};

struct MouseGrabState {
	EntityID entity_id;
	Vector2 relative_position;
	Vector2 global_position;
};

class DebugScene {
public:
	void initialize(Game* game);
	void deinitialize(Game* game);

	void update(Game* game);
	void render(const Game& game) const;

private:
	EntityComponentMap<PhysicsBody> m_bodies;
	EntityComponentMap<InteractionState> m_interaction_states;
	RingBuffer<Event, 10> m_events;

	std::optional<MouseGrabState> m_mouse_grab;
	std::vector<LineSegment> m_grab_deltas;
	std::vector<LineSegment> m_constrained_grab_deltas;
	std::vector<Vector2> m_intersections; // FIXME: remove, don't need it no more
};
