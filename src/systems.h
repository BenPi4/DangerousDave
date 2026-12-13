#pragma once
#include <SDL3/SDL.h>

// All the systems of the game. Each system works on the entities of its queries.
namespace dave
{
	// Creates the queries of all the systems (once, at startup)
	void initSystems();

	// Reads the keyboard into PlayerInput (with key-press edges)
	struct InputSystem       { static void update(); };

	// Start screen / restart after winning or losing (ENTER)
	struct GameFlowSystem    { static void update(); };

	// Player movement: walk, jump, climb ladders, jetpack on/off
	struct PlayerControlSystem { static void update(float dt); };

	// Burns jetpack fuel while it is on
	struct JetpackSystem     { static void update(float dt); };

	// Falling speed (not while climbing or flying)
	struct GravitySystem     { static void update(float dt); };

	// Moves enemies toward the next point of their path
	struct EnemyPathSystem   { static void update(float dt); };

	// Player shoots on key (one bullet at a time); saucers shoot at the player
	struct ShootingSystem    { static void update(float dt); };

	// Moves TileBody entities and stops them at solid tiles (sets Grounded)
	struct PhysicsSystem     { static void update(float dt); };

	// Moves the other entities with a velocity (no collision)
	struct MovementSystem    { static void update(float dt); };

	// Player collects treasures, the trophy, the gun, the jetpack and extra lives
	struct PickupSystem      { static void update(); };

	// Bullets hit enemies; enemies, enemy bullets and hazards kill the player
	struct CombatSystem      { static void update(); };

	// Player with the trophy at the door wins the level
	struct ExitSystem        { static void update(); };

	// Player death animation, then respawn or game over
	struct DeathSystem       { static void update(float dt); };

	// Removes bullets / effects whose time is over, and ends invulnerability
	struct LifetimeSystem    { static void update(float dt); };

	// Advances frame animations
	struct AnimationSystem   { static void update(float dt); };

	// Chooses the player's frame from his state (walk, jump, climb, die...)
	struct PlayerAnimSystem  { static void update(float dt); };

	// Scrolls half a screen when the player gets near the edge
	struct CameraSystem      { static void update(float dt); };

	// Destroys entities marked with Destroy
	struct CleanupSystem     { static void update(); };

	// Draws the level, the entities and the HUD
	struct RenderSystem      { static void update(SDL_Renderer* ren); };
}
