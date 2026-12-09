# Lee Go!

A Mario-style 2D platformer written in procedural C with [raylib](https://www.raylib.com/).

Lee is a BS Computer Science student who has not showered in days, a streak too long and risky to share. Amid side eyes and stares in the library, he has only one thing on his mind: a shower. He must cross three levels of obstacles and enemies to reach the dormitory bathrooms, where a hockey goalie stands guard. The game is lighthearted, comedic, and safe for work.

> Machine Problem for **CMSC 11 Fundamentals of Programming 1**, First Semester, AY 2026-2027.
> University of the Philippines Tacloban, College of Science

---

## Table of Contents

- [Gameplay](#gameplay)
- [Controls](#controls)
- [Tools and Technologies](#tools-and-technologies)
- [Getting Started](#getting-started)
- [Project Structure](#project-structure)
- [Documentation](#documentation)
- [Code Standards](#code-standards)
- [Development Workflow](#development-workflow)
- [Timeline](#timeline)
- [Status](#status)
- [Team](#team)
- [Credits](#credits)
- [Academic Integrity](#academic-integrity)

---

## Gameplay

**Goal:** collect the required item on each floor, defeat the Goalie on Floor 3, and reach the bath.

### Core mechanics

- **Movement and platforming:** Lee runs, jumps, and lands on platforms with gravity and tile collision.
- **Stomp attack:** As in Super Mario, Lee defeats enemies by jumping on them. Touching an enemy from the side or below hurts him.
- **Side-scrolling camera:** The camera follows Lee across maps wider than the screen.
- **Bubble popping:** Bubbles float around each map and pop when Lee touches them. They replace coins.

### Hearts, lives, and 1UP

| Concept | How it works |
| --- | --- |
| Hearts | Each hit from an enemy, hazard, or Goalie attack removes one heart. |
| Lives | Lee starts with 3 lives. When the hearts run out or Lee falls into a pit, he loses a life and respawns at the floor entrance with full hearts. Bubbles and items already collected stay collected. |
| 1UP | Pop **70 bubbles** to earn one extra life. The bubble count carries across the run. |
| Game Over | Losing every life ends the run. |

### Levels and items

Lee starts in the library and works his way to the dormitory.

| Level | Setting | Item | What it does |
| --- | --- | --- | --- |
| 1 | Library | Towel | Unlocks the glide ability for the rest of the game |
| 2 | Hallway | Toothpaste | Unlocks a projectile attack with a short cooldown |
| 3 | Bathrooms | Soap | The key to the bath, required to finish the game |

The Library has 74 bubbles, a towel, and a walker. Lee finds toothpaste and walkers in the Hallway. He carries the toothpaste into the Bathrooms, where he finds soap, the Goalie arena, and the bath exit.

### Enemies and obstacles

- **Walkers** patrol platforms. Stomp them or hit them with a projectile.
- **Spikes** are stationary hazards that cannot be stomped.
- **The Goalie** is the final boss. It moves forward and backward and fires projectiles along both axes. Learn the pattern and hit it until its hit points run out.

### High scores

Scores combine total completion time and total bubbles popped. Every run belongs to Lee, so there is no name entry.

---

## Controls

Gameplay is keyboard-only; menus also accept the mouse.

| Action | Key |
| --- | --- |
| Move left / right | Left and Right arrows (or A / D) |
| Run | Hold Left Shift while moving |
| Jump | Space (hold for a higher jump) |
| Stomp | Q while airborne |
| Grab or release a ladder | E |
| Climb up / down | Up and Down arrows (or W / S) |
| Glide (after the towel) | Hold Space while falling |
| Shoot (after the toothpaste) | X |
| Pause / resume | P or Esc |
| Mute / unmute | M |
| Restart the current floor | R while paused |
| Save and return to the menu | Q while paused |
| Menu navigation | Up / Down arrows and Enter, or left click |

The game plays music and sound effects. It runs silently if the audio device or the `Assets/music` folder is unavailable.

---

## Tools and Technologies

| Purpose | Tool |
| --- | --- |
| Language | C (procedural) |
| Graphics framework | raylib |
| Build system | CMake |
| Editor | Any editor |
| Version control | GitHub |
| Version management and Scrum board | Taiga.io |
| Deployment | Inno Setup |

---

## Getting Started

### Requirements

- A C compiler (MinGW-w64, MSVC, or GCC)
- CMake 3.22 or newer when building raylib from source (CMake 3.14 or newer with a compatible raylib already installed).
- raylib. CMake uses a local install when it finds one and downloads a compatible release otherwise.

### Build and run from source

1. Clone the repository.
2. Configure: `cmake -S . -B build`
3. Build: `cmake --build build --config Debug`
4. Run the executable. With the Visual Studio generator it is `build/Debug/CMSC11-Machine-Problem.exe`; with a single-config generator (Ninja, Makefiles) it is `build/CMSC11-Machine-Problem.exe`.

On launch, the console prompts for **New Game**, **Continue** (if a save exists), or **Quit**. New Game opens the window menu; Continue resumes the saved run. If the program is launched without console input (for example from a GUI shortcut), it skips the prompt and opens the window menu, keeping any save.

### Install from the installer

To make the Windows installer, run these steps from the repository root:

1. Build Release with `cmake --build build --config Release`. For a single-config generator, configure `build` with `-DCMAKE_BUILD_TYPE=Release` first.
2. Stage the game files with `cmake --install build --config Release --prefix release`. The install step also copies the MSVC runtime DLLs next to the executable.
3. Open `installer/lee_go.iss` in Inno Setup 6 and compile it to generate `dist/LeeGoSetup.exe`.

The installer writes to `Program Files\Lee Go!`, so it needs administrator rights. It bundles the runtime and game assets; a 64-bit Windows 10 or 11 machine needs only a working OpenGL 3.3 driver. Saves stay in `%LOCALAPPDATA%\Lee Go`.

---

## Project Structure

```
CMSC11-Machine-Problem/
├── CMakeLists.txt       build configuration
├── docs/                project management documents
├── src/                 .c source files
│   ├── main.c           entry point and main loop dispatch
│   ├── game.c           game state, frame order, HUD, save triggers
│   ├── player.c         movement, jumping, gliding, hearts, lives, items
│   ├── player_lee.c     Lee sprite animation
│   ├── enemy.c          walker patrol and stomp contact
│   ├── projectile.c     toothpaste shots and cooldowns
│   ├── goalie.c         boss patrol, volley, hit points
│   ├── bubble.c         bubble placement, popping, 1UP tracking
│   ├── level_loader.c   text map parser and validation
│   ├── stage1_library.c stage collision, entities, camera, render
│   ├── library_tiles.c  floor, shelf, pillar registry, fan
│   ├── library_hazards.c falling books and rolling balls
│   ├── library_pillars.c static library pillars
│   ├── level.c          generic rectangle collision helpers (unused)
│   ├── menu.c           window menu and best score
│   ├── input.c          console launcher and validated input
│   ├── paths.c          asset and level path resolution
│   └── save.c           save, continue, and high scores
├── include/             matching .h files
├── Assets/
│   ├── sprites/         pixel art
│   └── music/           loops, effects, and ATTRIBUTION.md
├── levels/              level1.txt, level2.txt, level3.txt
└── installer/           Inno Setup script
```

### Data files

| File | Contents |
| --- | --- |
| `lee_save.txt` | Current level, hearts, lives, bubbles popped, item flags, elapsed time |
| `lee_scores.txt` | Time and bubble total for each completed run |
| `level1.txt` to `level3.txt` | Text tile maps with enemy and bubble positions |

Save and score files live in `%LOCALAPPDATA%\Lee Go\` on Windows and `~/.lee-go/` elsewhere. They are not written beside the executable, so the installed game works without administrator access.

---

## Documentation

Project management documents live in `docs/`:

| File | Contents |
| --- | --- |
| `docs/proposal/` | Machine problem proposal, Markdown and PDF |
| `docs/playbook/` | How the team runs Scrum: roles, sprint plan, rules, Markdown and PDF |
| `docs/quick-guide/` | Day-to-day Taiga and GitHub routine, Markdown and PDF |
| `docs/reports/` | Status reports, newest first |

The living version is the [project wiki](https://tree.taiga.io/project/validity012-cmsc11-machine-problem/wiki/home), which carries gameplay, architecture, build, workflow, sprint, and team pages. Update the wiki when a decision changes. The files here are the submitted record.

---

## Code Standards

This project follows the course's procedural C rules:

- **snake_case** for all variables, arrays, and functions.
- **4-space indentation**, applied consistently.
- A **comment header before every function** stating its purpose, parameters (by value or by address), and return value.
- **No global variables.** All state lives in a single `game_t` variable in `main()` and is passed by address. Only `#define` and `const` constants are global.
- Pointers, structs, and arrays for game objects, with `->` for field access through pointers.
- `scanf` return values are always checked, and `flush_input_buffer()` clears stdin before later reads.
- Zero compiler warnings with `-Wall -Wextra`.

---

## Development Workflow

The team follows an agile, Scrum-based process. Work is tracked on Taiga (project: **CMSC11 Machine Problem**) and code lives on GitHub.

- **Board columns:** stories move New, Ready, In Progress, Ready for Test, Needs Info, Done. Tasks end at Closed, not Done.
- **Branches:** one branch per card, named `TG-<ref>-<short-description>`, for example `TG-28-tile-collision`. `main` must always compile.
- **Reviews:** every change is reviewed by a second member before it is merged.
- **Daily standup:** a short async post in the group chat. What I did, what I will do, what blocks me.

### Definition of Done

A card is done only when all of these are true:

- [ ] It compiles with zero errors and zero warnings (`-Wall -Wextra`)
- [ ] It follows snake_case, 4-space indentation, and has a comment header on every function
- [ ] It uses no global variables
- [ ] A second member reviewed it and can explain it
- [ ] The QA Lead ran the build and checked the story's "Done when" line
- [ ] It is merged to `main` and the build still runs

---

## Timeline

Three sprints, ending 10 December 2026. Each one ends with a build that runs.

| Sprint | Dates | Points | Focus |
| --- | --- | --- | --- |
| Greybox | Nov 12 to Nov 20 | 35 | raylib spike, game loop, player movement, tile collision, blockout, first art |
| Core Prototype | Nov 21 to Nov 26 | 26 | Console launcher, menus and HUD, Level 1 with bubbles and stomp, hearts and lives, installer clean-PC test |
| Final Build | Nov 23 to Dec 10 | 30 | Levels 2 and 3, glide and projectile, Goalie boss, ending scene and music, save and high scores, final installer, final report, defense practice |

Core Prototype and Final Build overlap from November 23 to 26 so boss and level work starts before the prototype demo. The defense rehearsal sits inside Final Build, and the defense date comes from the course schedule.

---

## Status

This checkout includes maps and state flow for all three floors, the Goalie fight, and the bath ending.

- [x] Proposal submitted
- [x] Main game loop, player movement, tile collision, and camera
- [x] Console launcher and window menu with Continue
- [x] Stage 1 bubble, walker, and towel markers
- [x] Goalie boss logic and automated test suite (13 CTest targets)
- [x] Goalie arena in the Bathrooms and toothpaste pickup in the Hallway
- [x] Goalie sprite sheets tracked
- [x] Goalie sprite rendering and animation
- [x] Save, continue, and best-five high scores
- [x] Levels 2 and 3 maps and the ending scene
- [x] One keyboard playthrough from New Game to the bath ending
- [ ] Final Inno Setup installer built for this checkout
- [ ] Installed and launched from a physically clean PC
- [x] Music and sound effects
- [ ] Final report, screenshots, and defense rehearsal

We smoke-tested the portable build outside the source tree. The clean-PC installer test, final report, and screenshots are still pending. Music and effects play, but their public-distribution terms still need sign-off. Pickups and the Goalie use the shipped sprites. The walker is built from rectangles as a book-shaped enemy.

---

## Team

| Name | Role |
| --- | --- |
| Omega, Chrivin C. | Product Owner, Scrum Master |
| Plaza, Rich S. | Art and Dev Lead |
| Senaca, Joseph Franco | QA and Music Lead |

All three are developers. The Product Owner owns the backlog and its order; the Scrum Master keeps Taiga and the meetings working.

Laboratory section: G
Laboratory instructor: Mr. Ronnie M.  Ramirez II

---

## Credits

- Built with [raylib](https://www.raylib.com/), which is licensed under the zlib license.
- Pixel art and code are by the project team. Music and sound-effect sources are listed in `Assets/music/ATTRIBUTION.md`.

---

## Academic Integrity

The team wrote the code and drew the pixel art. Third-party audio sources are listed in `Assets/music/ATTRIBUTION.md`. The team follows the course's academic integrity policy.
