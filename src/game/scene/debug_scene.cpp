#include "game/scene/debug_scene.h"

#include "game/game.h"

#include <raymath.h>

#include "core/debug/assert.h"
#include "core/debug/logging.h"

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
		if (InteractionState* state = try_get_component_ptr(&m_interactions, entity_id)) {
			state->is_hovered = is_hovered;
		}
	}
}

void DebugScene::render(const Game& game) const {
	for (const auto& [entity_id, rectangle] : m_rectangles) {
		const bool is_hovered = try_get_component(m_interactions, entity_id).value_or(InteractionState()).is_hovered;
		const Color color = is_hovered ? YELLOW : GREEN;
		Raylib_DrawRectangleLinesEx(rectangle, 1.0f, color);
	}
}
