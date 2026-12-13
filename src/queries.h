#pragma once
#include "components.h"

// The queries used by the systems (created once in initSystems)
namespace dave
{
	struct Queries {
		int player, state, camera, camTarget, gravity, enemyPath, shooter;
		int tileBody, moving, solid, climbable, collectible, pickup, enemy;
		int projectile, lethal, door, dying, lifetime, invulnerable, animation;
		int destroy, jetpack, render;
	};
	extern Queries Q;

	// Singletons / shortcuts
	GameState* gameState();				// nullptr if there is no game-state entity
	bool       findPlayer(Entity& out);
	GamePhase  currentPhase();
}
