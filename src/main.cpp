// Dangerous Dave - one level, built on the bagel ECS engine and SDL3
#include <iostream>
#include <SDL3/SDL.h>

#include "level.h"
#include "queries.h"
#include "render.h"
#include "systems.h"

using namespace dave;

int main(int, char**)
{
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		std::cout << SDL_GetError() << std::endl;
		return 1;
	}

	SDL_Window*   win = nullptr;
	SDL_Renderer* ren = nullptr;
	if (!SDL_CreateWindowAndRenderer("Dangerous Dave", VIEW_W * SCALE, VIEW_H * SCALE, 0, &win, &ren)) {
		std::cout << SDL_GetError() << std::endl;
		return 1;
	}
	SDL_SetRenderLogicalPresentation(ren, VIEW_W, VIEW_H, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
	SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
	SDL_SetRenderVSync(ren, 1);

	if (!loadTextures(ren, SDL_GetBasePath()))
		return 1;

	initSystems();
	loadLevel();

	Uint64 before = SDL_GetTicks();
	bool quit = false;
	while (!quit) {
		SDL_Event ev;
		while (SDL_PollEvent(&ev)) {
			if (ev.type == SDL_EVENT_QUIT ||
			    (ev.type == SDL_EVENT_KEY_DOWN && ev.key.scancode == SDL_SCANCODE_ESCAPE))
				quit = true;
		}

		const Uint64 now = SDL_GetTicks();
		float dt = (now - before) / 1000.0f;
		before = now;
		if (dt > 1.0f / 30)
			dt = 1.0f / 30;		// keeps collisions stable after a hiccup

		InputSystem::update();
		GameFlowSystem::update();

		if (currentPhase() == GamePhase::Playing) {
			PlayerControlSystem::update(dt);
			JetpackSystem::update(dt);
			GravitySystem::update(dt);
			EnemyPathSystem::update(dt);
			ShootingSystem::update(dt);
			PhysicsSystem::update(dt);
			MovementSystem::update(dt);
			PickupSystem::update();
			CombatSystem::update();
			ExitSystem::update();
			DeathSystem::update(dt);
			LifetimeSystem::update(dt);
		}
		AnimationSystem::update(dt);
		PlayerAnimSystem::update(dt);
		CameraSystem::update(dt);
		CleanupSystem::update();

		RenderSystem::update(ren);

		// ~60 FPS if vsync is off
		const Uint64 frameTime = SDL_GetTicks() - now;
		if (frameTime < 16)
			SDL_Delay(Uint32(16 - frameTime));
	}

	freeTextures();
	SDL_DestroyRenderer(ren);
	SDL_DestroyWindow(win);
	SDL_Quit();
	return 0;
}
