# Dangerous Dave – Level 1 (ECS demo)

One full level of Dangerous Dave, built on the course's **bagel** ECS engine with SDL3 (no sound).

## Controls
| Key | Action |
|---|---|
| Left / Right | walk |
| Up / Space | jump, or climb up a ladder |
| Down | climb down |
| Ctrl or Z | fire (once you have the gun) |
| Alt or X | jetpack on/off (once you have the jetpack) |
| Enter | start, or restart after winning or losing |
| Esc | quit |

## Gameplay
Collect the **trophy** and go through the **door**. You have 3 lives. When you die, you go back to the start but keep your score and items.

- **Enemies (3 types):** bat (flies a looping path, 150 points), spiker (patrols the floor, 200), saucer (flies and shoots at you, 300). Touching an enemy or its bullet kills you. Shoot them with the gun.
- **Bonuses:** coins (50), gems (150), key (300), trophy (1000), gun, jetpack (limited fuel, shown in the HUD), extra-life heart.
- **Hazards:** water and spikes.
- The camera scrolls half a screen at a time, as in the original game.

## Code structure (`src/`)
| File | Contents |
|---|---|
| `bagel.h` | the course ECS engine (unchanged) |
| `components.h` | all components, each with its storage type (Dense / Sparse / Tag) |
| `ecs.h/.cpp` | small helpers on top of `bagel::World` |
| `entities.h/.cpp` | one factory function per entity type |
| `level.h/.cpp` | level map and enemy paths |
| `systems.h/.cpp` | gameplay systems |
| `render.h/.cpp` | render system and HUD |
| `main.cpp` | SDL setup and the main loop (system order) |
