#include "render.h"
#include "systems.h"
#include "ecs.h"
#include "entities.h"
#include "queries.h"

#include <SDL3_image/SDL_image.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>

namespace dave
{
	namespace
	{
		struct SheetInfo {
			const char*  file;
			int          size;		// frame size (square)
			int          cols;		// frames per row
			SDL_Texture* tex;
		};
		SheetInfo sheets[SHEET_COUNT] = {
			{ "tiles.png",       18, 20, nullptr },
			{ "characters.png",  24,  9, nullptr },
			{ "items.png",       18,  8, nullptr },
			{ "backgrounds.png", 24,  8, nullptr },
		};

		// Draws one frame of a sheet; dstSize < 0 = natural size
		void drawFrame(SDL_Renderer* ren, int sheet, int frame, float x, float y,
		               bool flip = false, double angle = 0, float dstSize = -1)
		{
			const SheetInfo& s = sheets[sheet];
			const SDL_FRect src = { float((frame % s.cols) * s.size), float((frame / s.cols) * s.size),
			                        float(s.size), float(s.size) };
			const float size = dstSize > 0 ? dstSize : float(s.size);
			const SDL_FRect dst = { std::floor(x), std::floor(y), size, size };
			SDL_RenderTextureRotated(ren, s.tex, &src, &dst, angle, nullptr,
			                         flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
		}

		void fillRect(SDL_Renderer* ren, float x, float y, float w, float h,
		              Uint8 r, Uint8 g, Uint8 b, Uint8 a = 255)
		{
			SDL_SetRenderDrawColor(ren, r, g, b, a);
			const SDL_FRect rect = { x, y, w, h };
			SDL_RenderFillRect(ren, &rect);
		}

		// Text with SDL's built-in 8x8 font
		void text(SDL_Renderer* ren, const std::string& s, float y, float x = -1,
		          Uint8 r = 255, Uint8 g = 255, Uint8 b = 255)
		{
			if (x < 0)
				x = (VIEW_W - float(s.size()) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE) / 2;
			SDL_SetRenderDrawColor(ren, r, g, b, 255);
			SDL_RenderDebugText(ren, x, y, s.c_str());
		}

		void drawBackground(SDL_Renderer* ren, float camX)
		{
			const int BG = 24;
			const float off = std::fmod(camX * 0.5f, BG * 4.0f);	// parallax: half speed
			for (float x = -off; x < VIEW_W; x += BG) {
				const int col = int((x + off) / BG) % 4;
				for (int y = HUD_H; y < VIEW_H - STATUS_H; y += BG) {
					const int frame = (y < HUD_H + 4 * BG) ? 0 : (y < HUD_H + 5 * BG) ? 8 + col : 16;
					drawFrame(ren, SHEET_BG, frame, x, float(y));
				}
			}
		}

		void drawEntities(SDL_Renderer* ren, float camX)
		{
			for (int layer = 0; layer < LAYER_COUNT; ++layer) {
				forEach(Q.render, [&](Entity e) {
					const Sprite& s = get<Sprite>(e);
					if (s.layer != layer || !s.visible)
						return;
					const Position& p = get<Position>(e);
					const float x = p.x - camX;
					const float y = p.y + HUD_H;
					if (x < -24 || x > VIEW_W)
						return;

					// jetpack on the player's back (with a flame)
					if (has<JetpackActive>(e) && has<Facing>(e)) {
						const bool left = get<Facing>(e).dir < 0;
						const float packX = left ? x + 12 : x - 6;
						const int flame = (SDL_GetTicks() / 80) % 2 ? frames::FlameA : frames::FlameB;
						drawFrame(ren, SHEET_ITEMS, frames::JetpackItem, packX, y + 6, left);
						drawFrame(ren, SHEET_ITEMS, flame, packX, y + 17);
					}

					SDL_Texture* tex = sheets[s.sheet].tex;
					if (s.red)
						SDL_SetTextureColorMod(tex, 255, 90, 90);
					drawFrame(ren, s.sheet, s.frame, x, y, s.flipX, s.angle);
					if (s.red)
						SDL_SetTextureColorMod(tex, 255, 255, 255);
				});
			}
		}

		void drawIcon(SDL_Renderer* ren, int sheet, int frame, float x, bool on, float size = -1)
		{
			SDL_Texture* tex = sheets[sheet].tex;
			SDL_SetTextureAlphaMod(tex, on ? 255 : 60);
			drawFrame(ren, sheet, frame, x, 0, false, 0, size);
			SDL_SetTextureAlphaMod(tex, 255);
		}

		void drawHUD(SDL_Renderer* ren, const GameState& gs, Entity player, bool hasPlayer)
		{
			fillRect(ren, 0, 0, VIEW_W, HUD_H, 30, 30, 45);

			// score
			drawFrame(ren, SHEET_TILES, frames::CoinA, 2, 0);
			int div = 10000;
			for (int i = 0; i < 5; ++i, div /= 10)
				drawFrame(ren, SHEET_TILES, frames::Digit0 + (gs.score / div) % 10, 18 + i * 11.0f, 0);

			// level
			drawFrame(ren, SHEET_TILES, frames::Door, 86, 0);
			drawFrame(ren, SHEET_TILES, frames::Digit0 + 1, 102, 0);

			// trophy, gun, jetpack (+ fuel)
			const bool trophy = hasPlayer && has<HasTrophy>(player);
			const bool gun    = hasPlayer && has<HasGun>(player);
			const bool pack   = hasPlayer && has<Jetpack>(player);
			drawIcon(ren, SHEET_CHARS, frames::TrophyA, 140, trophy, 18);
			drawIcon(ren, SHEET_ITEMS, frames::Gun, 164, gun);
			drawIcon(ren, SHEET_ITEMS, frames::JetpackItem, 188, pack);
			fillRect(ren, 208, 6, 50, 6, 70, 70, 90);
			if (pack) {
				const Jetpack& j = get<Jetpack>(player);
				const float f = j.fuel / j.maxFuel;
				fillRect(ren, 208, 6, 50 * f, 6, f > 0.3f ? 90 : 230, f > 0.3f ? 220 : 80, 90);
			}

			// lives
			for (int i = 0; i < gs.lives && i < 5; ++i)
				drawFrame(ren, SHEET_TILES, frames::Heart, VIEW_W - 20 - i * 18.0f, 0);
		}

		void drawStatus(SDL_Renderer* ren, const GameState& gs, Entity player, bool hasPlayer)
		{
			const float barY = VIEW_H - STATUS_H;
			fillRect(ren, 0, barY, VIEW_W, STATUS_H, 30, 30, 45);
			const float textY = barY + 5;

			switch (gs.phase) {
				case GamePhase::Start:
					text(ren, "PRESS ENTER TO START", textY, -1, 255, 220, 80);
					break;
				case GamePhase::Playing:
					if (hasPlayer && has<HasTrophy>(player))
						text(ren, "GO THRU THE DOOR!", textY, -1, 120, 255, 120);
					else if (hasPlayer && has<JetpackActive>(player))
						text(ren, "JETPACK ON  (ALT / X)", textY);
					else
						text(ren, "GET THE TROPHY!", textY);
					break;
				case GamePhase::Won:
					text(ren, "LEVEL COMPLETE - ENTER: PLAY AGAIN", textY, -1, 120, 255, 120);
					break;
				case GamePhase::GameOver:
					text(ren, "GAME OVER - ENTER: TRY AGAIN", textY, -1, 255, 100, 100);
					break;
			}
		}

		// Box in the middle of the screen with a few lines of text
		void drawPanel(SDL_Renderer* ren, const char* const* lines, int count)
		{
			const float h = count * 12.0f + 12;
			const float y = (VIEW_H - h) / 2;
			fillRect(ren, 30, y, VIEW_W - 60, h, 0, 0, 0, 200);
			for (int i = 0; i < count; ++i)
				text(ren, lines[i], y + 8 + i * 12.0f, -1, i == 0 ? 255 : 230, i == 0 ? 220 : 230, i == 0 ? 80 : 230);
		}
	}

	bool loadTextures(SDL_Renderer* ren, const char* basePath)
	{
		for (SheetInfo& s : sheets) {
			const std::string path = std::string(basePath ? basePath : "") + "res/" + s.file;
			SDL_Surface* surf = IMG_Load(path.c_str());
			if (!surf) {
				std::cout << "Can't load " << path << ": " << SDL_GetError() << std::endl;
				return false;
			}
			s.tex = SDL_CreateTextureFromSurface(ren, surf);
			SDL_DestroySurface(surf);
			if (!s.tex) {
				std::cout << SDL_GetError() << std::endl;
				return false;
			}
			SDL_SetTextureScaleMode(s.tex, SDL_SCALEMODE_NEAREST);
		}
		return true;
	}

	void freeTextures()
	{
		for (SheetInfo& s : sheets) {
			if (s.tex)
				SDL_DestroyTexture(s.tex);
			s.tex = nullptr;
		}
	}

	void RenderSystem::update(SDL_Renderer* ren)
	{
		float camX = 0;
		forEach(Q.camera, [&](Entity e) { camX = std::floor(get<Camera>(e).x); });

		SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
		SDL_RenderClear(ren);

		drawBackground(ren, camX);
		drawEntities(ren, camX);

		const GameState* gs = gameState();
		Entity player{};
		const bool hasPlayer = findPlayer(player);
		if (gs) {
			drawHUD(ren, *gs, player, hasPlayer);
			drawStatus(ren, *gs, player, hasPlayer);

			if (gs->phase == GamePhase::Start) {
				const char* lines[] = {
					"DANGEROUS DAVE - LEVEL 1",
					"",
					"ARROWS  MOVE / JUMP / CLIMB",
					"CTRL/Z  FIRE (FIND THE GUN)",
					"ALT/X   JETPACK ON/OFF",
					"",
					"GET THE TROPHY, THEN THE DOOR",
				};
				drawPanel(ren, lines, 7);
			} else if (gs->phase == GamePhase::Won) {
				char score[40];
				std::snprintf(score, sizeof score, "SCORE: %d", gs->score);
				const char* lines[] = { "WELL DONE!", "", score };
				drawPanel(ren, lines, 3);
			} else if (gs->phase == GamePhase::GameOver) {
				char score[40];
				std::snprintf(score, sizeof score, "SCORE: %d", gs->score);
				const char* lines[] = { "GAME OVER", "", score };
				drawPanel(ren, lines, 3);
			}
		}

		SDL_RenderPresent(ren);
	}
}
