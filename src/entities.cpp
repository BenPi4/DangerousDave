#include "entities.h"
#include "ecs.h"
#include <initializer_list>

namespace dave
{
	namespace
	{
		Animation makeAnim(std::initializer_list<int> fs, float frameTime, float startTimer = 0) {
			Animation a;
			a.count = 0;
			for (int f : fs)
				a.frames[a.count++] = f;
			a.frameTime = frameTime;
			a.timer = startTimer;
			return a;
		}
	}

	Entity createPlayer(float x, float y)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Velocity{});
		World::addComponent(e, Collider{14, 20, 5, 4});
		World::addComponent(e, Sprite{SHEET_CHARS, frames::HeroStand, LAYER_PLAYER});
		World::addComponent(e, makeAnim({frames::HeroStand, frames::HeroStep}, 0.12f));
		World::addComponent(e, Facing{1});
		World::addComponent(e, PlayerInput{});
		World::addComponent(e, Gravity{});
		World::addComponent(e, TileBody{});
		World::addComponent(e, CameraTarget{});
		return e;
	}

	Entity createSolidTile(float x, float y, int frame)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Collider{});
		World::addComponent(e, Sprite{SHEET_TILES, frame, LAYER_TILES});
		World::addComponent(e, Solid{});
		return e;
	}

	Entity createWater(float x, float y, float animOffset)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Collider{18, 12, 0, 6});
		World::addComponent(e, Sprite{SHEET_TILES, frames::WaterTop, LAYER_TILES});
		World::addComponent(e, makeAnim({frames::WaterTop, frames::Water}, 0.4f, animOffset));
		World::addComponent(e, Lethal{});
		return e;
	}

	Entity createSpikes(float x, float y)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Collider{12, 7, 3, 11});
		World::addComponent(e, Sprite{SHEET_TILES, frames::Spikes, LAYER_TILES});
		World::addComponent(e, Lethal{});
		return e;
	}

	Entity createLadder(float x, float y, bool top)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Collider{});
		World::addComponent(e, Sprite{SHEET_TILES, top ? frames::LadderTop : frames::Ladder, LAYER_DECOR});
		World::addComponent(e, Climbable{});
		return e;
	}

	Entity createDoor(float x, float y)
	{
		// upper half: only a picture
		Entity top = World::createEntity();
		World::addComponent(top, Position{x, y - TILE});
		World::addComponent(top, Sprite{SHEET_TILES, frames::DoorTop, LAYER_DECOR});

		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Collider{10, 18, 4, 0});
		World::addComponent(e, Sprite{SHEET_TILES, frames::Door, LAYER_DECOR});
		World::addComponent(e, ExitDoor{});
		return e;
	}

	Entity createTreasure(float x, float y, int frame, int points, bool sparkle)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Collider{12, 12, 3, 3});
		World::addComponent(e, Sprite{SHEET_TILES, frame, LAYER_ITEMS});
		World::addComponent(e, Collectible{points});
		if (sparkle)	// coins spin
			World::addComponent(e, makeAnim({frames::CoinA, frames::CoinB}, 0.25f, x * 0.01f));
		return e;
	}

	Entity createTrophy(float x, float y)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Collider{12, 18, 6, 4});
		World::addComponent(e, Sprite{SHEET_CHARS, frames::TrophyA, LAYER_ITEMS});
		World::addComponent(e, makeAnim({frames::TrophyA, frames::TrophyB}, 0.3f));
		World::addComponent(e, Collectible{1000});
		World::addComponent(e, Trophy{});
		return e;
	}

	Entity createPickup(float x, float y, PickupType type)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Collider{14, 14, 2, 2});
		switch (type) {
			case PickupType::Gun:
				World::addComponent(e, Sprite{SHEET_ITEMS, frames::Gun, LAYER_ITEMS});
				break;
			case PickupType::Jetpack:
				World::addComponent(e, Sprite{SHEET_ITEMS, frames::JetpackItem, LAYER_ITEMS});
				break;
			case PickupType::ExtraLife:
				World::addComponent(e, Sprite{SHEET_TILES, frames::Heart, LAYER_ITEMS});
				break;
		}
		World::addComponent(e, Pickup{type});
		return e;
	}

	Entity createEnemy(EnemyType type, const float* xs, const float* ys, int count)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{xs[0], ys[0]});

		PathMovement path;
		path.count  = count < MaxPathPoints ? count : MaxPathPoints;
		path.target = path.count > 1 ? 1 : 0;
		for (int i = 0; i < path.count; ++i) {
			path.xs[i] = xs[i];
			path.ys[i] = ys[i];
		}

		switch (type) {
			case EnemyType::Bat:		// flies around, 150 points
				path.speed = 55;
				World::addComponent(e, Collider{16, 12, 4, 6});
				World::addComponent(e, makeAnim({24, 25, 26, 25}, 0.1f));
				World::addComponent(e, Enemy{type, 150});
				break;
			case EnemyType::Spiker:		// walks on the floor, 200 points
				path.speed = 38;
				World::addComponent(e, Collider{16, 18, 4, 6});
				World::addComponent(e, makeAnim({15, 16, 17, 16}, 0.15f));
				World::addComponent(e, Enemy{type, 200});
				break;
			case EnemyType::Saucer:		// flies and shoots, 300 points
				path.speed = 40;
				World::addComponent(e, Collider{20, 16, 2, 6});
				World::addComponent(e, makeAnim({21, 22, 23, 22}, 0.2f));
				World::addComponent(e, Enemy{type, 300});
				World::addComponent(e, Shooter{});
				break;
		}
		World::addComponent(e, Sprite{SHEET_CHARS, get<Animation>(e).frames[0], LAYER_ENEMIES});
		World::addComponent(e, path);
		return e;
	}

	Entity createBullet(float x, float y, int dir, bool fromPlayer, float speed)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Velocity{dir * speed, 0});
		if (fromPlayer) {
			World::addComponent(e, Collider{8, 4, 5, 7});
			World::addComponent(e, Sprite{SHEET_ITEMS, frames::Bullet, LAYER_BULLETS, dir < 0});
		} else {
			World::addComponent(e, Collider{6, 6, 6, 6});
			World::addComponent(e, Sprite{SHEET_ITEMS, frames::Spark, LAYER_BULLETS});
		}
		World::addComponent(e, Projectile{fromPlayer});
		World::addComponent(e, Lifetime{2.0f});
		World::addComponent(e, TileBody{});
		return e;
	}

	Entity createExplosion(float x, float y)
	{
		Entity e = World::createEntity();
		World::addComponent(e, Position{x, y});
		World::addComponent(e, Sprite{SHEET_ITEMS, frames::Boom1, LAYER_EFFECTS});
		World::addComponent(e, makeAnim({frames::Boom1, frames::Boom2, frames::Boom3}, 0.12f));
		World::addComponent(e, Lifetime{0.36f});
		return e;
	}

	Entity createGameState(float spawnX, float spawnY)
	{
		Entity e = World::createEntity();
		GameState gs;
		gs.spawnX = spawnX;
		gs.spawnY = spawnY;
		World::addComponent(e, gs);
		return e;
	}

	Entity createCamera(float levelWidth)
	{
		Entity e = World::createEntity();
		Camera cam;
		cam.levelW = levelWidth;
		World::addComponent(e, cam);
		return e;
	}
}
