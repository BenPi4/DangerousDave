#include "systems.h"
#include "ecs.h"
#include "entities.h"
#include "level.h"
#include "queries.h"

#include <algorithm>
#include <cmath>

namespace dave
{
	// Gameplay tuning (pixels, seconds)
	namespace
	{
		constexpr float WalkSpeed    = 85;
		constexpr float JumpSpeed    = 280;
		constexpr float ClimbSpeed   = 60;
		constexpr float FlySpeed     = 80;
		constexpr float BulletSpeed  = 260;
		constexpr float FuelPerSec   = 7;
		constexpr float DeathTime    = 1.5f;
		constexpr float RespawnSafe  = 2.0f;
		constexpr float CameraEdge   = 90;
		constexpr float CameraSpeed  = 900;
	}

	Queries Q;

	void initSystems()
	{
		Q.player      = makeQuery<PlayerInput, Position, Velocity, Collider, Facing, Sprite>();
		Q.state       = makeQuery<GameState>();
		Q.camera      = makeQuery<Camera>();
		Q.camTarget   = makeQuery<CameraTarget, Position>();
		Q.gravity     = makeQuery<Velocity, Gravity>();
		Q.enemyPath   = makeQuery<Position, PathMovement, Sprite>();
		Q.shooter     = makeQuery<Position, Shooter, Enemy>();
		Q.tileBody    = makeQuery<Position, Velocity, Collider, TileBody>();
		Q.moving      = makeQuery<Position, Velocity>();
		Q.solid       = makeQuery<Position, Collider, Solid>();
		Q.climbable   = makeQuery<Position, Collider, Climbable>();
		Q.collectible = makeQuery<Position, Collider, Collectible>();
		Q.pickup      = makeQuery<Position, Collider, Pickup>();
		Q.enemy       = makeQuery<Position, Collider, Enemy>();
		Q.projectile  = makeQuery<Position, Collider, Projectile>();
		Q.lethal      = makeQuery<Position, Collider, Lethal>();
		Q.door        = makeQuery<Position, Collider, ExitDoor>();
		Q.dying       = makeQuery<Dying>();
		Q.lifetime    = makeQuery<Lifetime>();
		Q.invulnerable= makeQuery<Invulnerable>();
		Q.animation   = makeQuery<Animation, Sprite>();
		Q.destroy     = makeQuery<Destroy>();
		Q.jetpack     = makeQuery<Jetpack>();
		Q.render      = makeQuery<Position, Sprite>();
	}

	GameState* gameState()
	{
		GameState* gs = nullptr;
		forEach(Q.state, [&](Entity e) { gs = &get<GameState>(e); });
		return gs;
	}

	bool findPlayer(Entity& out)
	{
		bool found = false;
		forEach(Q.player, [&](Entity e) { out = e; found = true; });
		return found;
	}

	GamePhase currentPhase()
	{
		const GameState* gs = gameState();
		return gs ? gs->phase : GamePhase::Start;
	}

	// ---------------------------------------------------------------- input

	void InputSystem::update()
	{
		const bool* k = SDL_GetKeyboardState(nullptr);
		forEach(Q.player, [&](Entity e) {
			PlayerInput& in = get<PlayerInput>(e);
			in.left  = k[SDL_SCANCODE_LEFT]  || k[SDL_SCANCODE_A];
			in.right = k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D];
			in.up    = k[SDL_SCANCODE_UP]    || k[SDL_SCANCODE_W];
			in.down  = k[SDL_SCANCODE_DOWN]  || k[SDL_SCANCODE_S];

			// jump repeats while held (like the original); fire and jetpack react to a new press
			in.jump = in.up || k[SDL_SCANCODE_SPACE];

			const bool fireKey = k[SDL_SCANCODE_LCTRL] || k[SDL_SCANCODE_RCTRL] || k[SDL_SCANCODE_Z];
			const bool jetKey  = k[SDL_SCANCODE_LALT]  || k[SDL_SCANCODE_RALT]  || k[SDL_SCANCODE_X];
			in.fire    = fireKey && !in.fireHeld;
			in.jetpack = jetKey  && !in.jetpackHeld;
			in.fireHeld    = fireKey;
			in.jetpackHeld = jetKey;
		});
	}

	void GameFlowSystem::update()
	{
		GameState* gs = gameState();
		if (!gs)
			return;

		const bool* k = SDL_GetKeyboardState(nullptr);
		const bool enter = k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER];
		const bool pressed = enter && !gs->enterHeld;
		gs->enterHeld = enter;
		if (!pressed)
			return;

		if (gs->phase == GamePhase::Start) {
			gs->phase = GamePhase::Playing;
		} else if (gs->phase == GamePhase::Won || gs->phase == GamePhase::GameOver) {
			clearWorld();
			loadLevel();
			if ((gs = gameState())) {
				gs->phase = GamePhase::Playing;
				gs->enterHeld = true;	// the new game state must not see this press again
			}
		}
	}

	// ------------------------------------------------------- player movement

	void PlayerControlSystem::update(float dt)
	{
		forEach(Q.player, [&](Entity e) {
			if (has<Dying>(e))
				return;

			const PlayerInput& in = get<PlayerInput>(e);
			Velocity& v = get<Velocity>(e);
			Facing&   f = get<Facing>(e);

			const int dir = (in.right ? 1 : 0) - (in.left ? 1 : 0);
			if (dir != 0)
				f.dir = dir;
			v.dx = dir * WalkSpeed;

			// jetpack on / off
			if (in.jetpack && has<Jetpack>(e)) {
				if (has<JetpackActive>(e)) {
					drop<JetpackActive>(e);
				} else if (get<Jetpack>(e).fuel > 0) {
					put(e, JetpackActive{});
					drop<Climbing>(e);
					v.dy = 0;
				}
			}
			if (has<JetpackActive>(e)) {
				v.dy = ((in.down ? 1 : 0) - (in.up ? 1 : 0)) * FlySpeed;
				return;
			}

			// ladders: a thin probe in the middle of the body (a bit below the feet)
			const Box body = boxOf(e);
			const Box probe{body.centerX() - 3, body.y, 6, body.h + 2};
			bool  onLadder = false;
			float ladderX  = 0;
			float ladderTop = 1e9f;
			forEach(Q.climbable, [&](Entity l) {
				const Box lb = boxOf(l);
				if (probe.x < lb.right() && lb.x < probe.right()) {
					ladderTop = std::min(ladderTop, lb.y);
					if (probe.overlaps(lb)) {
						onLadder = true;
						ladderX = lb.centerX();
					}
				}
			});

			if (has<Climbing>(e)) {
				if (!onLadder) {
					drop<Climbing>(e);
				} else {
					v.dx = dir * WalkSpeed * 0.7f;
					v.dy = ((in.down ? 1 : 0) - (in.up ? 1 : 0)) * ClimbSpeed;
					// can't climb above the top of the ladder
					if (body.bottom() + v.dy * dt < ladderTop)
						v.dy = (ladderTop - body.bottom()) / dt;
					return;
				}
			}

			// grab the ladder
			if (onLadder && (in.up || in.down) && !(in.up && body.bottom() <= ladderTop + 1)) {
				put(e, Climbing{});
				drop<Grounded>(e);
				const Collider& c = get<Collider>(e);
				get<Position>(e).x = ladderX - c.ox - c.w / 2;
				v.dx = 0;
				v.dy = 0;
				return;
			}

			// jump
			if (in.jump && has<Grounded>(e)) {
				v.dy = -JumpSpeed;
				drop<Grounded>(e);
			}
		});
	}

	void JetpackSystem::update(float dt)
	{
		forEach(Q.jetpack, [&](Entity e) {
			if (!has<JetpackActive>(e))
				return;
			Jetpack& j = get<Jetpack>(e);
			j.fuel -= FuelPerSec * dt;
			if (j.fuel <= 0) {
				j.fuel = 0;
				drop<JetpackActive>(e);
			}
		});
	}

	void GravitySystem::update(float dt)
	{
		forEach(Q.gravity, [&](Entity e) {
			if (has<Climbing>(e) || has<JetpackActive>(e))
				return;
			Velocity& v = get<Velocity>(e);
			const Gravity& g = get<Gravity>(e);
			v.dy = std::min(v.dy + g.accel * dt, g.maxFall);
		});
	}

	// ------------------------------------------------------------- enemies

	void EnemyPathSystem::update(float dt)
	{
		forEach(Q.enemyPath, [&](Entity e) {
			PathMovement& pm = get<PathMovement>(e);
			if (pm.count < 2)
				return;
			Position& p = get<Position>(e);
			const float dx = pm.xs[pm.target] - p.x;
			const float dy = pm.ys[pm.target] - p.y;
			const float dist = std::sqrt(dx * dx + dy * dy);
			const float step = pm.speed * dt;
			if (dist <= step) {
				p.x = pm.xs[pm.target];
				p.y = pm.ys[pm.target];
				pm.target = (pm.target + 1) % pm.count;
			} else {
				p.x += dx / dist * step;
				p.y += dy / dist * step;
			}
			if (std::fabs(dx) > 0.5f)
				get<Sprite>(e).flipX = dx < 0;
		});
	}

	void ShootingSystem::update(float dt)
	{
		Entity player{};
		const bool hasPlayer = findPlayer(player) && !has<Dying>(player);

		// the player: one bullet at a time, like the original
		if (hasPlayer && get<PlayerInput>(player).fire && has<HasGun>(player)) {
			int bullets = 0;
			forEach(Q.projectile, [&](Entity b) {
				if (get<Projectile>(b).fromPlayer && !has<Destroy>(b))
					++bullets;
			});
			if (bullets == 0) {
				const Position p = get<Position>(player);	// copy: creating entities may move the store
				const int dir = get<Facing>(player).dir;
				createBullet(p.x + 3 + dir * 10, p.y + 5, dir, true, BulletSpeed);
			}
		}

		// enemies shoot when the player is at the same height and close enough
		if (!hasPlayer)
			return;
		const Box pb = boxOf(player);
		forEach(Q.shooter, [&](Entity e) {
			Shooter& s = get<Shooter>(e);
			s.timer -= dt;
			if (s.timer > 0)
				return;
			const Box eb = boxOf(e);
			const float dx = pb.centerX() - eb.centerX();
			const float dy = pb.centerY() - eb.centerY();
			if (std::fabs(dy) > 8 || std::fabs(dx) > s.range)
				return;
			const int dir = dx < 0 ? -1 : 1;
			const float speed = s.bulletSpeed;
			s.timer = s.cooldown;
			createBullet(eb.centerX() - 9 + dir * 10, eb.centerY() - 9, dir, false, speed);
		});
	}

	// ------------------------------------------------------------- physics

	void PhysicsSystem::update(float dt)
	{
		forEach(Q.tileBody, [&](Entity e) {
			if (has<Destroy>(e))
				return;
			Position& p = get<Position>(e);
			Velocity& v = get<Velocity>(e);
			const Collider& c = get<Collider>(e);

			// horizontal move, then push out of walls
			p.x += v.dx * dt;
			bool hitWall = false;
			forEach(Q.solid, [&](Entity s) {
				const Box sb = boxOf(s);
				if (!boxOf(e).overlaps(sb))
					return;
				hitWall = true;
				if (v.dx > 0)
					p.x = sb.x - c.ox - c.w;
				else if (v.dx < 0)
					p.x = sb.right() - c.ox;
			});
			if (hitWall && has<Projectile>(e)) {
				put(e, Destroy{});
				return;
			}

			// vertical move, then land on floors / bump into ceilings
			p.y += v.dy * dt;
			bool landed = false;
			forEach(Q.solid, [&](Entity s) {
				const Box sb = boxOf(s);
				if (!boxOf(e).overlaps(sb))
					return;
				if (v.dy > 0) {
					p.y = sb.y - c.oy - c.h;
					landed = true;
				} else if (v.dy < 0) {
					p.y = sb.bottom() - c.oy;
				}
				v.dy = 0;
			});

			if (has<PlayerInput>(e)) {
				if (landed)
					put(e, Grounded{});
				else
					drop<Grounded>(e);
			}
		});
	}

	void MovementSystem::update(float dt)
	{
		forEach(Q.moving, [&](Entity e) {
			if (has<TileBody>(e))
				return;		// moved by PhysicsSystem
			Position& p = get<Position>(e);
			const Velocity& v = get<Velocity>(e);
			p.x += v.dx * dt;
			p.y += v.dy * dt;
		});
	}

	// ------------------------------------------------------ pickups & combat

	void PickupSystem::update()
	{
		Entity player{};
		GameState* gs = gameState();
		if (!gs || !findPlayer(player) || has<Dying>(player))
			return;
		const Box pb = boxOf(player);

		forEach(Q.collectible, [&](Entity e) {
			if (has<Destroy>(e) || !pb.overlaps(boxOf(e)))
				return;
			gs->score += get<Collectible>(e).points;
			if (has<Trophy>(e))
				put(player, HasTrophy{});
			put(e, Destroy{});
		});

		forEach(Q.pickup, [&](Entity e) {
			if (has<Destroy>(e) || !pb.overlaps(boxOf(e)))
				return;
			switch (get<Pickup>(e).type) {
				case PickupType::Gun:       put(player, HasGun{}); break;
				case PickupType::Jetpack:   put(player, Jetpack{}); break;	// full tank
				case PickupType::ExtraLife: ++gs->lives; break;
			}
			put(e, Destroy{});
		});
	}

	namespace
	{
		void killPlayer(Entity e)
		{
			put(e, Dying{DeathTime});
			drop<JetpackActive>(e);
			drop<Climbing>(e);
			drop<Grounded>(e);
			drop<TileBody>(e);		// falls off the screen while dying
			get<Velocity>(e) = {0, -220};
		}
	}

	void CombatSystem::update()
	{
		GameState* gs = gameState();
		if (!gs)
			return;

		// player bullets hit enemies
		struct Boom { float x, y; };
		Boom booms[8];
		int  boomCount = 0;
		forEach(Q.projectile, [&](Entity b) {
			if (has<Destroy>(b) || !get<Projectile>(b).fromPlayer)
				return;
			const Box bb = boxOf(b);
			forEach(Q.enemy, [&](Entity en) {
				if (has<Destroy>(en) || has<Destroy>(b) || !bb.overlaps(boxOf(en)))
					return;
				gs->score += get<Enemy>(en).points;
				if (boomCount < 8) {
					const Box eb = boxOf(en);
					booms[boomCount++] = {eb.centerX() - 9, eb.centerY() - 9};
				}
				put(en, Destroy{});
				put(b, Destroy{});
			});
		});
		for (int i = 0; i < boomCount; ++i)
			createExplosion(booms[i].x, booms[i].y);

		// things that kill the player
		Entity player{};
		if (!findPlayer(player) || has<Dying>(player) || has<Invulnerable>(player))
			return;
		const Box pb = boxOf(player);
		bool dead = false;
		forEach(Q.lethal, [&](Entity e) { dead = dead || pb.overlaps(boxOf(e)); });
		forEach(Q.enemy, [&](Entity e) {
			dead = dead || (!has<Destroy>(e) && pb.overlaps(boxOf(e)));
		});
		forEach(Q.projectile, [&](Entity b) {
			if (has<Destroy>(b) || get<Projectile>(b).fromPlayer || !pb.overlaps(boxOf(b)))
				return;
			put(b, Destroy{});
			dead = true;
		});
		if (dead)
			killPlayer(player);
	}

	void ExitSystem::update()
	{
		Entity player{};
		GameState* gs = gameState();
		if (!gs || !findPlayer(player) || has<Dying>(player) || !has<HasTrophy>(player))
			return;
		const Box pb = boxOf(player);
		forEach(Q.door, [&](Entity d) {
			if (pb.overlaps(boxOf(d)))
				gs->phase = GamePhase::Won;
		});
	}

	void DeathSystem::update(float dt)
	{
		GameState* gs = gameState();
		if (!gs)
			return;
		forEach(Q.dying, [&](Entity e) {
			Dying& d = get<Dying>(e);
			d.timer -= dt;
			if (d.timer > 0)
				return;

			--gs->lives;
			if (gs->lives <= 0) {
				gs->lives = 0;
				gs->phase = GamePhase::GameOver;
				get<Sprite>(e).visible = false;
				return;
			}

			// respawn at the start of the level (keeps score and items)
			drop<Dying>(e);
			put(e, TileBody{});
			put(e, Invulnerable{RespawnSafe});
			get<Position>(e) = {gs->spawnX, gs->spawnY};
			get<Velocity>(e) = {0, 0};
			if (has<Facing>(e))
				get<Facing>(e).dir = 1;
		});
	}

	void LifetimeSystem::update(float dt)
	{
		forEach(Q.lifetime, [&](Entity e) {
			Lifetime& l = get<Lifetime>(e);
			l.remaining -= dt;
			if (l.remaining <= 0)
				put(e, Destroy{});
		});
		forEach(Q.invulnerable, [&](Entity e) {
			Invulnerable& inv = get<Invulnerable>(e);
			inv.timer -= dt;
			if (inv.timer <= 0)
				drop<Invulnerable>(e);
		});
	}

	// ------------------------------------------------------------ animation

	void AnimationSystem::update(float dt)
	{
		forEach(Q.animation, [&](Entity e) {
			Animation& a = get<Animation>(e);
			a.timer += dt;
			const float loop = a.frameTime * a.count;
			while (a.timer >= loop)
				a.timer -= loop;
			a.current = int(a.timer / a.frameTime) % a.count;
			get<Sprite>(e).frame = a.frames[a.current];
		});
	}

	void PlayerAnimSystem::update(float dt)
	{
		forEach(Q.player, [&](Entity e) {
			Sprite& s = get<Sprite>(e);
			if (has<Dying>(e)) {
				s.frame = frames::HeroStand;
				s.angle += 720 * dt;
				s.red = true;
				return;
			}
			s.angle = 0;
			s.red = false;
			s.visible = true;

			const Velocity& v = get<Velocity>(e);
			const int walkFrame = has<Animation>(e) ? s.frame : frames::HeroStand;	// set by AnimationSystem
			s.flipX = get<Facing>(e).dir < 0;

			if (has<Climbing>(e)) {
				const bool moving = v.dx != 0 || v.dy != 0;
				s.frame = moving ? walkFrame : frames::HeroStand;
				if (moving && v.dy != 0 && has<Animation>(e))
					s.flipX = get<Animation>(e).timer > get<Animation>(e).frameTime;
			} else if (has<JetpackActive>(e) || !has<Grounded>(e)) {
				s.frame = frames::HeroStep;
			} else if (v.dx != 0) {
				s.frame = walkFrame;
			} else {
				s.frame = frames::HeroStand;
			}

			if (has<Invulnerable>(e))	// blink
				s.visible = int(get<Invulnerable>(e).timer * 12) % 2 == 0;
		});
	}

	void CameraSystem::update(float dt)
	{
		float targetX = -1;
		forEach(Q.camTarget, [&](Entity e) { targetX = get<Position>(e).x + 12; });
		if (targetX < 0)
			return;

		forEach(Q.camera, [&](Entity e) {
			Camera& cam = get<Camera>(e);
			const float maxX = std::max(0.0f, cam.levelW - cam.viewW);
			while (targetX - cam.targetX > cam.viewW - CameraEdge && cam.targetX < maxX)
				cam.targetX = std::min(cam.targetX + cam.viewW / 2, maxX);
			while (targetX - cam.targetX < CameraEdge && cam.targetX > 0)
				cam.targetX = std::max(cam.targetX - cam.viewW / 2, 0.0f);

			const float step = CameraSpeed * dt;
			if (std::fabs(cam.targetX - cam.x) <= step)
				cam.x = cam.targetX;
			else
				cam.x += cam.targetX > cam.x ? step : -step;
		});
	}

	void CleanupSystem::update()
	{
		forEach(Q.destroy, [](Entity e) { World::destroyEntity(e); });
		flushQueries();
	}
}
