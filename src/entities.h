#pragma once
#include "components.h"

// Functions that create the game's entities. Positions are in level pixels.
namespace dave
{
	// Frame numbers inside the sprite sheets
	namespace frames
	{
		// tiles.png (18x18, 20 per row)
		constexpr int GrassLeft = 1, Grass = 2, GrassRight = 3, Brick = 6;
		constexpr int LadderTop = 51, Ladder = 71;
		constexpr int WaterTop = 33, Water = 53, Spikes = 68;
		constexpr int DoorTop = 130, Door = 150;
		constexpr int CoinA = 151, CoinB = 152, Gem = 67, Key = 27, Heart = 44;
		constexpr int Digit0 = 160;
		// characters.png (24x24, 9 per row)
		constexpr int HeroStand = 0, HeroStep = 1;
		constexpr int TrophyA = 13, TrophyB = 14;
		// items.png (18x18, 8 per row)
		constexpr int Gun = 0, JetpackItem = 1, Bullet = 2, FlameA = 3, FlameB = 4;
		constexpr int Spark = 5, Boom1 = 5, Boom2 = 6, Boom3 = 7;
	}

	Entity createPlayer(float x, float y);
	Entity createSolidTile(float x, float y, int frame);
	Entity createWater(float x, float y, float animOffset);
	Entity createSpikes(float x, float y);
	Entity createLadder(float x, float y, bool top);
	Entity createDoor(float x, float y);				// (x, y) = the door's lower tile
	Entity createTreasure(float x, float y, int frame, int points, bool sparkle);
	Entity createTrophy(float x, float y);
	Entity createPickup(float x, float y, PickupType type);
	Entity createEnemy(EnemyType type, const float* xs, const float* ys, int count);
	Entity createBullet(float x, float y, int dir, bool fromPlayer, float speed);
	Entity createExplosion(float x, float y);
	Entity createGameState(float spawnX, float spawnY);
	Entity createCamera(float levelWidth);
}
