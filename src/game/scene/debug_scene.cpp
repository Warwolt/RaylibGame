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
	m_rectangles = {
		{ rectangle_1, Rectangle { 100, 100, 50, 50 } },
		{ rectangle_2, Rectangle { 200, 50, 50, 50 } },
	};
	m_interaction_states = {
		{ rectangle_1, InteractionState {} },
		{ rectangle_2, InteractionState {} },
	};
}

void DebugScene::deinitialize(Game* /*game*/) {
}

void DebugScene::update(Game* game) {
	/* Quit */
	if (game->input.action_pressed(InputAction::ACTION_UI_BACK)) {
		game->scenes.queue_pop_scene();
	}

	/* Rectangle hover */
	for (auto& [entity_id, rectangle] : m_rectangles) {
		if (InteractionState* state = try_get_component_ptr(&m_interaction_states, entity_id)) {
			state->is_hovered = Raylib_CheckCollisionPointRec(game->input.mouse_position, rectangle);
		}
	}

	/* Emit mouse click event */
	if (game->input.left_mouse_button_pressed()) {
		// FIXME: rewrite with a util::find (that returns an optional)
		std::optional<EntityID> target;
		for (auto& [entity_id, state] : m_interaction_states) {
			if (state.is_hovered) {
				target = entity_id;
				break;
			}
		}
		m_events.push_back(
			Event {
				.value =
					MouseClickEvent {
						.target = target,
						.position = game->input.mouse_position,
					},
			}
		);
	}

	/* Update mouse cursor */
	const std::vector<EntityID> interactive_rectangles = get_entity_intersection(m_interaction_states, m_rectangles);
	const bool any_rectangle_hovered = util::any_of(interactive_rectangles, [&](EntityID entity_id) {
		return try_get_component(m_interaction_states, entity_id)->is_hovered;
	});
	const MouseCursor cursor = any_rectangle_hovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT;
	Raylib_SetMouseCursor(cursor);

	/* Handle entity events */
	for (Event event : m_events) {
		if (MouseClickEvent* click_event = event.mouse_click_event()) {
			if (m_mouse_grab.has_value()) {
				m_mouse_grab = {};
			} else if (click_event->target.has_value()) {
				EntityID target = click_event->target.value();
				Vector2 grab_position = { 0, 0 };
				if (std::optional<Rectangle> rectangle = try_get_component(m_rectangles, target)) {
					grab_position.x = click_event->position.x - rectangle->x;
					grab_position.y = click_event->position.y - rectangle->y;
				}
				m_mouse_grab = MouseGrabState {
					.entity_id = target,
					.grab_position = grab_position,
				};
			}
		}
	}
	m_events.clear();

	/* Update entities */
	// grabbed entity follows mouse
	if (m_mouse_grab.has_value()) {
		if (Rectangle* rectangle = try_get_component_ptr(&m_rectangles, m_mouse_grab->entity_id)) {
			rectangle->x = game->input.mouse_position.x - m_mouse_grab->grab_position.x;
			rectangle->y = game->input.mouse_position.y - m_mouse_grab->grab_position.y;
		}
	}
}

void DebugScene::render(const Game& /*game*/) const {
	for (const auto& [entity_id, rectangle] : m_rectangles) {
		const InteractionState interaction = try_get_component(m_interaction_states, entity_id).value_or(InteractionState());
		const Color color = interaction.is_hovered ? YELLOW : GREEN;
		Raylib_DrawRectangleLinesEx(rectangle, 1.0f, color);
	}
}
