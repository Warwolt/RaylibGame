#include "game/scene/debug_scene.h"

#include "game/game.h"

#include <raymath.h>

#include "core/debug/assert.h"
#include "core/debug/logging.h"

void DebugScene::initialize(Game* /*game*/) {
	m_rectangles = {
		{ 1, Rectangle { 100, 100, 50, 50 } },
		{ 2, Rectangle { 200, 50, 50, 50 } },
	};
	m_interaction = {
		{ 1, InteractionState {} },
		{ 2, InteractionState {} },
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
	for (auto& [id, rectangle] : m_rectangles) {
		const bool is_hovered = Raylib_CheckCollisionPointRec(game->input.mouse_position, rectangle);
		if (auto it = m_interaction.find(id); it != m_interaction.end()) {
			InteractionState& state = it->second;
			state.is_hovered = is_hovered;
		}
	}
}

void DebugScene::render(const Game& game) const {
	for (const auto& [id, rectangle] : m_rectangles) {
		bool is_hovered = false;
		if (auto it = m_interaction.find(id); it != m_interaction.end()) {
			const InteractionState& state = it->second;
			is_hovered = state.is_hovered;
		}

		const Color color = is_hovered ? YELLOW : GREEN;
		Raylib_DrawRectangleLinesEx(rectangle, 1.0f, color);
	}
}
