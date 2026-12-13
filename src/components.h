#pragma once
#include "bagel.h"

// All the components of the game.
// Each component says which storage it uses (Dense / Sparse / Tagged) and why.
namespace dave
{
	using bagel::Entity;

	// General sizes
	constexpr int   TILE          = 18;   // tile size in game pixels
	constexpr int   MaxAnimFrames = 6;
	constexpr int   MaxPathPoints = 6;

	// Sprite sheets in res/
	enum Sheet { SHEET_TILES, SHEET_CHARS, SHEET_ITEMS, SHEET_BG, SHEET_COUNT };

	// Draw order (low first)
	enum Layer { LAYER_DECOR, LAYER_TILES, LAYER_ITEMS, LAYER_ENEMIES,
	             LAYER_BULLETS, LAYER_PLAYER, LAYER_EFFECTS, LAYER_COUNT };

	enum class PickupType { Gun, Jetpack, ExtraLife };
	enum class EnemyType  { Bat, Spiker, Saucer };
	enum class GamePhase  { Start, Playing, Won, GameOver };

	// Storage: Dense - almost every entity (tiles, items, actors) has a position.
	struct Position {
		float x = 0, y = 0;		// top-left corner of the sprite, in level pixels
	};

	// Storage: Sparse - only moving entities (player, bullets, dying player) have it.
	struct Velocity {
		float dx = 0, dy = 0;	// pixels per second
	};

	// Storage: Dense - nearly every entity collides with something.
	struct Collider {
		float w = TILE, h = TILE;	// box size
		float ox = 0, oy = 0;		// box offset from Position
	};

	// Storage: Dense - nearly every entity is drawn.
	struct Sprite {
		int   sheet   = SHEET_TILES;
		int   frame   = 0;
		int   layer   = LAYER_TILES;
		bool  flipX   = false;
		float angle   = 0;
		bool  visible = true;
		bool  red     = false;		// red tint (dying)
	};

	// Storage: Sparse - only a minority of entities animate (actors, coins, water).
	struct Animation {
		int   frames[MaxAnimFrames] = {};
		int   count     = 1;
		float frameTime = 0.15f;
		float timer     = 0;
		int   current   = 0;
	};

	// Storage: Sparse - only the player needs a facing direction (for shooting).
	struct Facing {
		int dir = 1;	// +1 right, -1 left
	};

	// Storage: Sparse - exactly one entity (the player) is controlled by the keyboard.
	struct PlayerInput {
		bool left = false, right = false, up = false, down = false;
		bool jump = false, fire = false, jetpack = false;			// pressed this frame
		bool jumpHeld = false, fireHeld = false, jetpackHeld = false;	// for edge detection
	};

	// Storage: Sparse - only the player falls.
	struct Gravity {
		float accel   = 650;
		float maxFall = 330;
	};

	// Storage: Tag - no data (moves with tile collision: the player and bullets).
	struct TileBody {};

	// Storage: Tag - no data (the player stands on a solid tile).
	struct Grounded {};

	// Storage: Tag - no data (wall / floor / platform tile).
	struct Solid {};

	// Storage: Tag - no data (touching it kills the player: water, spikes).
	struct Lethal {};

	// Storage: Sparse - only treasures (a small part of the level) are worth points.
	struct Collectible {
		int points = 50;
	};

	// Storage: Tag - no data (the level's trophy).
	struct Trophy {};

	// Storage: Sparse - only a few gear items per level.
	struct Pickup {
		PickupType type = PickupType::Gun;
	};

	// Storage: Tag - no data (the player holds the trophy).
	struct HasTrophy {};

	// Storage: Tag - no data (the player holds a gun).
	struct HasGun {};

	// Storage: Sparse - only the player, after picking up the jetpack.
	struct Jetpack {
		float fuel    = 100;
		float maxFuel = 100;
	};

	// Storage: Tag - no data (the jetpack is on).
	struct JetpackActive {};

	// Storage: Tag - no data (ladder tile).
	struct Climbable {};

	// Storage: Tag - no data (the player is on a ladder).
	struct Climbing {};

	// Storage: Tag - no data (one door per level).
	struct ExitDoor {};

	// Storage: Sparse - only a handful of enemies per level.
	struct Enemy {
		EnemyType type   = EnemyType::Bat;
		int       points = 100;
	};

	// Storage: Sparse - only enemies walk along a path.
	struct PathMovement {
		float xs[MaxPathPoints] = {};
		float ys[MaxPathPoints] = {};
		int   count  = 0;
		int   target = 0;
		float speed  = 40;
	};

	// Storage: Sparse - only shooting enemies.
	struct Shooter {
		float cooldown    = 1.6f;
		float timer       = 1.0f;
		float range       = 170;
		float bulletSpeed = 140;
	};

	// Storage: Sparse - very few bullets exist at once.
	struct Projectile {
		bool fromPlayer = true;
	};

	// Storage: Sparse - only bullets and effects have a limited life.
	struct Lifetime {
		float remaining = 1;
	};

	// Storage: Sparse - only the player while playing the death animation.
	struct Dying {
		float timer = 1.5f;
	};

	// Storage: Sparse - only the player, for a short time after respawn.
	struct Invulnerable {
		float timer = 2;
	};

	// Storage: Tag - no data (remove at the end of the frame).
	struct Destroy {};

	// Storage: Sparse - singleton (one game-state entity).
	struct GameState {
		GamePhase phase  = GamePhase::Start;
		int       score  = 0;
		int       lives  = 3;
		float     spawnX = 0, spawnY = 0;
		bool      enterHeld = false;	// Enter was down last frame (to detect a new press)
	};

	// Storage: Sparse - singleton (one camera entity).
	struct Camera {
		float x = 0, targetX = 0;
		float viewW  = 20 * TILE;
		float levelW = 20 * TILE;
	};

	// Storage: Tag - no data (the entity the camera follows).
	struct CameraTarget {};
}

// Storage type of each component (default in bagel is Dense)
#define DAVE_STORE(Comp, Store) \
	template <> struct bagel::StoreType<dave::Comp> { using Type = bagel::Store<dave::Comp>; };

DAVE_STORE(Position,      DenseStore)
DAVE_STORE(Velocity,      SparseStore)
DAVE_STORE(Collider,      DenseStore)
DAVE_STORE(Sprite,        DenseStore)
DAVE_STORE(Animation,     SparseStore)
DAVE_STORE(Facing,        SparseStore)
DAVE_STORE(PlayerInput,   SparseStore)
DAVE_STORE(Gravity,       SparseStore)
DAVE_STORE(TileBody,      TaggedStore)
DAVE_STORE(Grounded,      TaggedStore)
DAVE_STORE(Solid,         TaggedStore)
DAVE_STORE(Lethal,        TaggedStore)
DAVE_STORE(Collectible,   SparseStore)
DAVE_STORE(Trophy,        TaggedStore)
DAVE_STORE(Pickup,        SparseStore)
DAVE_STORE(HasTrophy,     TaggedStore)
DAVE_STORE(HasGun,        TaggedStore)
DAVE_STORE(Jetpack,       SparseStore)
DAVE_STORE(JetpackActive, TaggedStore)
DAVE_STORE(Climbable,     TaggedStore)
DAVE_STORE(Climbing,      TaggedStore)
DAVE_STORE(ExitDoor,      TaggedStore)
DAVE_STORE(Enemy,         SparseStore)
DAVE_STORE(PathMovement,  SparseStore)
DAVE_STORE(Shooter,       SparseStore)
DAVE_STORE(Projectile,    SparseStore)
DAVE_STORE(Lifetime,      SparseStore)
DAVE_STORE(Dying,         SparseStore)
DAVE_STORE(Invulnerable,  SparseStore)
DAVE_STORE(Destroy,       TaggedStore)
DAVE_STORE(GameState,     SparseStore)
DAVE_STORE(Camera,        SparseStore)
DAVE_STORE(CameraTarget,  TaggedStore)

#undef DAVE_STORE

// 33 components - must stay within bagel::MaxComponents (35)
