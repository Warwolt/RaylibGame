#include "game/scene/debug_scene.h"

#include "game/game.h"

#include <raymath.h>

#include "core/debug/assert.h"
#include "core/debug/logging.h"

#include <algorithm>

namespace util {

	template <typename Container, typename Function>
	bool any_of(Container container, Function fn) {
		return std::any_of(container.begin(), container.end(), fn);
	}

} // namespace util

template <typename T>
T* try_get_component_ptr(EntityComponentMap<T>* components, EntityID id) {
	if (auto it = components->find(id); it != components->end()) {
		return &it->second;
	}
	return nullptr;
}

template <typename T>
std::optional<T> try_get_component(const EntityComponentMap<T>& components, EntityID id) {
	if (auto it = components.find(id); it != components.end()) {
		return it->second;
	}
	return std::nullopt;
}

template <typename T, typename U>
std::vector<EntityID> get_entity_intersection(const EntityComponentMap<T>& lhs, const EntityComponentMap<U>& rhs) {
	std::vector<EntityID> intersection;
	for (auto& [entity_id, component] : lhs) {
		if (rhs.find(entity_id) != rhs.end()) {
			intersection.push_back(entity_id);
		}
	}
	return intersection;
}

constexpr EntityID rectangle_1 = EntityID(1);
constexpr EntityID rectangle_2 = EntityID(2);

void DebugScene::initialize(Game* /*game*/) {
	m_bodies = {
		{ rectangle_1, PhysicsBody { .position = Vector2 { 100, 100 }, .shape = Rectangle { 0, 0, 50, 50 } } },
		{ rectangle_2, PhysicsBody { .position = Vector2 { 200, 50 }, .shape = Rectangle { 0, 0, 50, 50 } } },
	};
	m_interaction_states = {
		{ rectangle_1, InteractionState {} },
		{ rectangle_2, InteractionState {} },
	};
}

void DebugScene::deinitialize(Game* /*game*/) {
}

void DebugScene::update(Game* game) {
	/* Handle input */
	{
		/* Quit */
		if (game->input.action_pressed(InputAction::ACTION_UI_BACK)) {
			game->scenes.queue_pop_scene();
		}

		/* Entity hover state */
		for (auto& [entity_id, body] : m_bodies) {
			if (InteractionState* state = try_get_component_ptr(&m_interaction_states, entity_id)) {
				state->is_hovered = Raylib_CheckCollisionPointRec(game->input.mouse_position, body.shape + body.position);
			}
		}

		/* Emit mouse click event */
		if (game->input.left_mouse_button_pressed()) {
			std::optional<EntityID> target;
			for (auto& [entity_id, state] : m_interaction_states) {
				if (state.is_hovered) {
					target = entity_id;
					break;
				}
			}
			m_events.push_back(
				Event {
					MouseClickEvent {
						.target = target,
						.position = game->input.mouse_position,
					},
				}
			);
		}
	}

	/* Handle events */
	{
		const auto on_mouse_click = [&](MouseClickEvent event) {
			if (!m_mouse_grab.has_value()) {
				/* Grab clicked entity */
				if (event.target.has_value()) {
					const EntityID clicked_entity = event.target.value();
					if (std::optional<PhysicsBody> body = try_get_component(m_bodies, clicked_entity)) {
						m_mouse_grab = MouseGrabState {
							.entity_id = clicked_entity,
							.relative_position = event.position - body->position,
							.global_position = event.position,
						};
					}
				}
			} else {
				/* Release grabbed entity */
				m_mouse_grab = {};
			}
		};

		for (Event event : m_events) {
			if (MouseClickEvent* click_event = event.mouse_click_event()) {
				on_mouse_click(*click_event);
			}
		}
		m_events.clear();
	}

	/* Update */
	{
		/* Move grabbed entity */
		if (m_mouse_grab.has_value()) {
			if (PhysicsBody* body = try_get_component_ptr(&m_bodies, m_mouse_grab->entity_id)) {
				body->position = game->input.mouse_position - m_mouse_grab->relative_position;
			}
		}
	}
}

void DebugScene::render(const Game& game) const {
	/* Draw bodies */
	for (const auto& [entity_id, body] : m_bodies) {
		Raylib_DrawRectangleLinesEx(body.shape + body.position, 1.0f, GREEN);
	}

	/* Draw delta lines */
	if (m_mouse_grab.has_value()) {
		const PhysicsBody body = try_get_component(m_bodies, m_mouse_grab->entity_id).value();
		const Vector2 delta = m_mouse_grab->global_position - game.input.mouse_position;
		const Vector2 top_left = body.position + Vector2 { 0, 0 };
		const Vector2 top_right = body.position + Vector2 { body.shape.width, 0 };
		const Vector2 bottom_left = body.position + Vector2 { 0, body.shape.height };
		const Vector2 bottom_right = body.position + Vector2 { body.shape.width, body.shape.height };
		Raylib_DrawLineV(top_left, top_left + delta, YELLOW);
		Raylib_DrawLineV(top_right, top_right + delta, YELLOW);
		Raylib_DrawLineV(bottom_left, bottom_left + delta, YELLOW);
		Raylib_DrawLineV(bottom_right, bottom_right + delta, YELLOW);
	}
}
