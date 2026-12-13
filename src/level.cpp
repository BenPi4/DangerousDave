#include "level.h"
#include "entities.h"
#include "ecs.h"

namespace dave
{
	namespace
	{
		// Level map, one character per tile:
		//  # brick   = ground   [ - ] platform   H ladder   w water   ^ spikes
		//  c coin    g gem      k key   T trophy   G gun   J jetpack   h extra life
		//  D door    P player start
		const char* MAP[LEVEL_ROWS] = {
			"################################################################",
			"#                                                              #",
			"#                             h                   g            #",
			"#                                             ##      T  H     #",
			"#              H     g   G                    ##    [---]H     #",
			"#              H[---------]            k      ##         H     #",
			"#              H                     [--]     ##         H     #",
			"#              H                              ##         H     #",
			"#              H                  [-]         ##         H     #",
			"# P c c  ^ c   H     c c               c c  J ##         H ccD #",
			"#============ww================ww================wwwww=========#",
		};

		// Enemies: type + path points (in tiles)
		struct EnemyDef {
			EnemyType type;
			int       count;
			float     cols[MaxPathPoints];
			float     rows[MaxPathPoints];
		};
		const EnemyDef ENEMIES[] = {
			{ EnemyType::Bat,    4, { 28, 32, 33, 28 }, { 4, 3, 6, 7 } },
			{ EnemyType::Bat,    4, { 36, 43, 43, 37 }, { 2, 2, 5, 3 } },
			{ EnemyType::Spiker, 2, { 38, 44 },         { 9, 9 } },
			{ EnemyType::Saucer, 4, { 49, 60, 60, 49 }, { 1, 1, 5, 5 } },
			{ EnemyType::Spiker, 2, { 54, 59 },         { 9, 9 } },
		};

		// 24px characters stand centered on their tile
		float charX(float col) { return col * TILE - 3; }
		float charY(float row) { return (row + 1) * TILE - 24; }
	}

	void loadLevel()
	{
		float spawnX = charX(2), spawnY = charY(9);

		for (int r = 0; r < LEVEL_ROWS; ++r) {
			for (int c = 0; c < LEVEL_COLS; ++c) {
				const float x = float(c * TILE), y = float(r * TILE);
				switch (MAP[r][c]) {
					case '#': createSolidTile(x, y, frames::Brick); break;
					case '=': createSolidTile(x, y, frames::Grass); break;
					case '[': createSolidTile(x, y, frames::GrassLeft); break;
					case '-': createSolidTile(x, y, frames::Grass); break;
					case ']': createSolidTile(x, y, frames::GrassRight); break;
					case 'H': createLadder(x, y, MAP[r - 1][c] != 'H'); break;
					case 'w': createWater(x, y, c * 0.2f); break;
					case '^': createSpikes(x, y); break;
					case 'c': createTreasure(x, y, frames::CoinA, 50, true); break;
					case 'g': createTreasure(x, y, frames::Gem, 150, false); break;
					case 'k': createTreasure(x, y, frames::Key, 300, false); break;
					case 'T': createTrophy(charX(float(c)), charY(float(r))); break;
					case 'G': createPickup(x, y, PickupType::Gun); break;
					case 'J': createPickup(x, y, PickupType::Jetpack); break;
					case 'h': createPickup(x, y, PickupType::ExtraLife); break;
					case 'D': createDoor(x, y); break;
					case 'P': spawnX = charX(float(c)); spawnY = charY(float(r)); break;
					default: break;
				}
			}
		}

		for (const EnemyDef& d : ENEMIES) {
			float xs[MaxPathPoints], ys[MaxPathPoints];
			for (int i = 0; i < d.count; ++i) {
				xs[i] = charX(d.cols[i]);
				ys[i] = d.type == EnemyType::Spiker ? charY(d.rows[i]) : d.rows[i] * TILE;
			}
			createEnemy(d.type, xs, ys, d.count);
		}

		createPlayer(spawnX, spawnY);
		createGameState(spawnX, spawnY);
		createCamera(float(LEVEL_COLS * TILE));
	}

	void clearWorld()
	{
		for (int i = 0; i < World::numEntities(); ++i) {
			Entity e{static_cast<bagel::EntityId>(i)};
			if (alive(e))
				World::destroyEntity(e);
		}
		flushQueries();
	}
}
