#include "game/scene/debug_scene.h"

#include "game/game.h"

#include <raymath.h>

#include "core/debug/assert.h"
#include "core/debug/logging.h"

#include <algorithm>

Vector2 Vector2Slide(Vector2 vector, Vector2 normal) {
	return Vector2Subtract(vector, Vector2Scale(normal, Vector2DotProduct(vector, normal)));
}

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

struct RectangleCorners {
	Vector2 top_left;
	Vector2 top_right;
	Vector2 bottom_left;
	Vector2 bottom_right;
};

RectangleCorners rectangle_corners(Rectangle rect) {
	return {
		.top_left = Vector2 { rect.x + 0, rect.y + 0 },
		.top_right = Vector2 { rect.x + rect.width, rect.y + 0 },
		.bottom_left = Vector2 { rect.x + 0, rect.y + rect.height },
		.bottom_right = Vector2 { rect.x + rect.width, rect.y + rect.height },
	};
}

void DebugScene::initialize(Game* /*game*/) {
	const auto add_box_entity = [&](Vector2 position, Rectangle rectangle) {
		static EntityID entity_id = { 1 };
		const Rectangle centered_rectangle = {
			.x = std::round(rectangle.x - rectangle.width / 2),
			.y = std::round(rectangle.y - rectangle.height / 2),
			.width = rectangle.width,
			.height = rectangle.height,
		};
		m_bodies[entity_id] = PhysicsBody { .position = position, .rectangle = centered_rectangle };
		m_interaction_states[entity_id] = InteractionState {};
		entity_id.value++;
	};

	add_box_entity(Vector2 { 100, 100 }, Rectangle { 0, 0, 50, 50 });
	add_box_entity(Vector2 { 200, 50 }, Rectangle { 0, 0, 100, 50 });
	add_box_entity(Vector2 { 175, 150 }, Rectangle { 0, 0, 50, 50 });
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

		/* Queue mouse events */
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

	/* Update */
	{
		/* Entity hover state */
		for (auto& [entity_id, body] : m_bodies) {
			if (InteractionState* state = try_get_component_ptr(&m_interaction_states, entity_id)) {
				state->is_hovered = Raylib_CheckCollisionPointRec(game->input.mouse_position, body.rectangle + body.position);
			}
		}

		/* Update mouse grab */
		if (m_mouse_grab.has_value()) {
			if (PhysicsBody* grabbed_body = try_get_component_ptr(&m_bodies, m_mouse_grab->entity_id)) {
				/* Grabbed entity follows mouse */
				grabbed_body->position = game->input.mouse_position - m_mouse_grab->relative_position;
			}
		}

		/* Define event handlers */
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
				/* Move and collide grabbed entity */
				PhysicsBody* grabbed_body = try_get_component_ptr(&m_bodies, m_mouse_grab->entity_id);
				ASSERT(grabbed_body, "Grabbed body should exist");
				const Vector2 start_position = m_mouse_grab->global_position - m_mouse_grab->relative_position;
				const Rectangle source = grabbed_body->rectangle + start_position;
				const Vector2 delta = event.position - m_mouse_grab->global_position;
				std::optional<Collision> closest_collision;
				for (const auto& [entity_id, body] : m_bodies) {
					// don't collide with self
					if (entity_id == m_mouse_grab->entity_id) {
						continue;
					}

					const Rectangle obstacle = body.rectangle + body.position;
					const std::optional<Collision> collision = collide_with_obstacle(source, delta, obstacle);
					if (collision.has_value()) {
						if (Vector2LengthSqr(collision->travel) < Vector2LengthSqr(delta)) {
							closest_collision = collision;
						}
					}
				}

				/* Update position */
				if (closest_collision.has_value()) {
					/* Move up to collision */
					grabbed_body->position = start_position + closest_collision->travel;

					/* Slide remaining delta */
					// FIXME: make slide respect collisions
					//
					// We need a PhysicsSystem::move_and_collide(EntityID entity, Vector2 delta);
					grabbed_body->position += Vector2Slide(closest_collision->remainder, closest_collision->normal);
				} else {
					grabbed_body->position = start_position + delta;
				}
				/* Release grabbed entity */
				m_mouse_grab = {};
			}
		};

		/* Emit events */
		for (Event event : m_events) {
			if (MouseClickEvent* click_event = event.mouse_click_event()) {
				on_mouse_click(*click_event);
			}
		}
		m_events.clear();
	}
}

void DebugScene::render(const Game& game) const {
	/* Draw bodies */
	for (const auto& [entity_id, body] : m_bodies) {
		const bool is_grabbed = m_mouse_grab ? m_mouse_grab->entity_id == entity_id : false;
		Raylib_DrawRectangleLinesEx(body.rectangle + body.position, 1.0f, is_grabbed ? YELLOW : GREEN);
	}

	/* Draw delta line */
	if (m_mouse_grab.has_value()) {
		if (std::optional<PhysicsBody> body = try_get_component(m_bodies, m_mouse_grab->entity_id)) {
			const Vector2 travel = m_mouse_grab->global_position - game.input.mouse_position;
			const LineSegment line = { body->position, body->position + travel };
			Raylib_DrawLineV(line.start, line.end, YELLOW);
		}
	}
}
