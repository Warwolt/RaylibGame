#include "game/scene/debug_scene.h"

#include "game/game.h"

#include <raymath.h>

#include "core/debug/assert.h"
#include "core/debug/logging.h"

#include <algorithm>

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

namespace util {

	template <typename Container, typename Function>
	bool any_of(Container container, Function fn) {
		return std::any_of(container.begin(), container.end(), fn);
	}

} // namespace util

void DebugScene::initialize(Game* /*game*/) {
	m_rectangles = {
		{ EntityID { 1 }, Rectangle { 100, 100, 50, 50 } },
		{ EntityID { 2 }, Rectangle { 200, 50, 50, 50 } },
	};
	m_interactions = {
		{ EntityID { 1 }, InteractionState {} },
		{ EntityID { 2 }, InteractionState {} },
	};
}

void DebugScene::deinitialize(Game* /*game*/) {
}

void DebugScene::update(Game* game) {
	/* Quit */
	if (game->input.action_pressed(InputAction::ACTION_UI_BACK)) {
		game->scenes.queue_pop_scene();
	}

	/* Rectangle interaction */
	for (auto& [entity_id, rectangle] : m_rectangles) {
		const bool is_hovered = Raylib_CheckCollisionPointRec(game->input.mouse_position, rectangle);
		if (InteractionState* interaction = try_get_component_ptr(&m_interactions, entity_id)) {
			interaction->is_hovered = is_hovered;
		}
	}

	/* Update mouse cursor */
	const std::vector<EntityID> interactive_rectangles = get_entity_intersection(m_interactions, m_rectangles);
	const bool any_rectangle_hovered = util::any_of(interactive_rectangles, [&](EntityID entity_id) {
		return try_get_component(m_interactions, entity_id)->is_hovered;
	});
	const MouseCursor cursor = any_rectangle_hovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT;
	Raylib_SetMouseCursor(cursor);
}

void DebugScene::render(const Game& /*game*/) const {
	for (const auto& [entity_id, rectangle] : m_rectangles) {
		const InteractionState interaction = try_get_component(m_interactions, entity_id).value_or(InteractionState());
		const Color color = interaction.is_hovered ? YELLOW : GREEN;
		Raylib_DrawRectangleLinesEx(rectangle, 1.0f, color);
	}
}
