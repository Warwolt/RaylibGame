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
	m_interactions = {
		{ rectangle_1, InteractionState {} },
		{ rectangle_2, InteractionState {} },
	};
	m_debug_names = {
		{ rectangle_1, "Rectangle 1" },
		{ rectangle_2, "Rectangle 2" },
	};
}

void DebugScene::deinitialize(Game* /*game*/) {
}

void DebugScene::update(Game* game) {
	/* Quit */
	if (game->input.action_pressed(InputAction::ACTION_UI_BACK)) {
		game->scenes.queue_pop_scene();
	}

	/* Mouse interactions */
	for (auto& [entity_id, rectangle] : m_rectangles) {
		const bool entity_is_hovered = Raylib_CheckCollisionPointRec(game->input.mouse_position, rectangle);
		if (InteractionState* interaction = try_get_component_ptr(&m_interactions, entity_id)) {
			interaction->is_hovered = entity_is_hovered;
		}

		if (entity_is_hovered && game->input.left_mouse_button_pressed()) {
			m_entity_events.push_back(EntityEvent { EntityClickedEvent { .entity_id = entity_id } });
		}
	}

	/* Update mouse cursor */
	const std::vector<EntityID> interactive_rectangles = get_entity_intersection(m_interactions, m_rectangles);
	const bool any_rectangle_hovered = util::any_of(interactive_rectangles, [&](EntityID entity_id) {
		return try_get_component(m_interactions, entity_id)->is_hovered;
	});
	const MouseCursor cursor = any_rectangle_hovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT;
	Raylib_SetMouseCursor(cursor);

	/* Handle entity events */
	for (EntityEvent event : m_entity_events) {
		if (EntityClickedEvent* click_event = event.clicked_event()) {
			const std::optional<std::string> maybe_name = try_get_component(m_debug_names, click_event->entity_id);
			const std::string debug_name = maybe_name.value_or(std::to_string(click_event->entity_id.value));
			LOG_INFO("Clicked \"%s\"", debug_name.c_str());
		}
	}
	m_entity_events.clear();
}

void DebugScene::render(const Game& /*game*/) const {
	for (const auto& [entity_id, rectangle] : m_rectangles) {
		const InteractionState interaction = try_get_component(m_interactions, entity_id).value_or(InteractionState());
		const Color color = interaction.is_hovered ? YELLOW : GREEN;
		Raylib_DrawRectangleLinesEx(rectangle, 1.0f, color);
	}
}
