#pragma once
#include <SDL3/SDL.h>
#include "components.h"

namespace dave
{
	// Screen size in game pixels (the window scales it up)
	constexpr int VIEW_W   = 20 * TILE;		// 20 tiles visible
	constexpr int HUD_H    = TILE;			// top bar
	constexpr int STATUS_H = TILE;			// bottom message bar
	constexpr int VIEW_H   = HUD_H + 11 * TILE + STATUS_H;
	constexpr int SCALE    = 3;

	// Loads the sprite sheets from <basePath>res/. Returns false on error.
	bool loadTextures(SDL_Renderer* ren, const char* basePath);
	void freeTextures();
}
