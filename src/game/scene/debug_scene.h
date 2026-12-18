#pragma once

struct Game;

#include "game/physics.h"

#include <raylib.h>

#include <optional>
#include <unordered_map>
#include <vector>

struct EntityID {
	size_t value;
};

struct InteractionState {
	bool is_hovered = false;
};

template <typename T>
using EntityComponentMap = std::unordered_map<decltype(EntityID::value), T>;

class DebugScene {
public:
	void initialize(Game* game);
	void deinitialize(Game* game);

	void update(Game* game);
	void render(const Game& game) const;

private:
	EntityComponentMap<Rectangle> m_rectangles;
	EntityComponentMap<InteractionState> m_interaction;
};
