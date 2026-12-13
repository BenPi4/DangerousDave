#pragma once

namespace dave
{
	constexpr int LEVEL_COLS = 64;
	constexpr int LEVEL_ROWS = 11;

	// Creates all the entities of level 1 (tiles, items, enemies, player, game state, camera)
	void loadLevel();

	// Destroys every entity (before restarting the level)
	void clearWorld();
}
