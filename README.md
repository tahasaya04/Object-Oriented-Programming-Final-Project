# Snakes and Ladders: OOP Mini-Game Edition

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![SFML 3](https://img.shields.io/badge/SFML-3.0-8CC445)
![Platform](https://img.shields.io/badge/platform-Windows-0078D6)

A pixel-art take on Snakes and Ladders built in C++17 with SFML. It has randomised boards, 2–4 local players, three difficulty levels, animated movement, and four arcade minigames that decide whether you climb the ladder or slide down the snake.

This was the final project for the **Object-Oriented Programming** course at the Institute of Business Administration (IBA), Karachi.

<p align="center">
  <img src="Final%20Assets/Assets/UI/Startup%20UI%20final.png" alt="Main menu" width="48%">
  <img src="resized_assets/board.png" alt="Game board" width="48%">
</p>

## Features

- **Randomised board.** Snakes and ladders are generated fresh for every match. Easy has 5 ladders and 3 snakes, Medium has 4 of each, and Hard has 3 ladders and 5 snakes.
- **2–4 players.** Each player picks a character sprite, and turns are local hot-seat.
- **Four minigames.** You have to earn a ladder, and you can fight off a snake:
  - Ladder, chosen at random from:
    - **Timing:** stop the spinning arrow inside the green zone.
    - **Sequence:** enter the ←/→/Space pattern before time runs out.
  - Snake, chosen at random from:
    - **Dodge:** switch columns to avoid the falling snakes.
    - **Mash:** hit Space enough times before the timer ends.
- **Animated movement.** Pieces walk square by square, and there's a dice roll animation.
- **Audio.** Background music and sound effects can be switched on or off from the menu.

## Architecture

The game logic is kept separate from the rendering layer, so the rules can be followed and tested without SFML.

```text
┌────────────┐      high-level calls      ┌──────────────────┐
│  Frontend  │ ─────────────────────────▶ │   GameManager    │
│  (SFML)    │ ◀───── state / queries ─── │  (state machine) │
└────────────┘                            └──────┬───────────┘
                                                 │ owns
                     ┌───────────────┬───────────┴─────────┐
                     ▼               ▼                     ▼
                 Players          Board        std::unique_ptr<Minigames>
                                                           │
                         ┌────────────┬────────────┬───────┴─────┐
                         ▼            ▼            ▼             ▼
                   MashMiniGame DodgeMiniGame TimingminiGame SequenceMiniGame
```

| Class | Responsibility |
|---|---|
| `Players` | Player identity and board position |
| `Board` | Generates snakes and ladders and stores them in maps |
| `Minigames` | Abstract base class: the shared interface for every minigame |
| `GameManager` | Turns, dice rolls, state transitions, minigame creation, snake/ladder resolution, and the win check |
| `Frontend` | SFML rendering, input, audio, menus, and animation |

### OOP concepts demonstrated

- **Encapsulation:** player position, board maps, and game state are private.
- **Composition:** `GameManager` owns the players, the board, and the active minigame.
- **Inheritance:** all four minigames derive from `Minigames`.
- **Polymorphism:** the active minigame is held as a `std::unique_ptr<Minigames>` and updated through virtual calls.
- **Abstraction:** the frontend calls high-level backend methods and never edits rule data directly.
- **State machine:** the `GameState` enum controls the legal transitions between rolling, walking, minigame, sliding, and game over.

## Project structure

```text
├── main.cpp                 # entry point
├── Players.h / .cpp
├── Board.h / .cpp
├── Minigames.h / .cpp
├── GameManager.h / .cpp
├── Frontend.h / .cpp
├── CMakeLists.txt
├── run_game.bat             # one-click g++ build + run (Windows)
├── run_with_cmake.bat       # one-click CMake build + run (Windows)
├── Final Assets/Assets/     # sprites, UI, fonts, audio
├── resized_assets/          # downscaled textures used at runtime
└── sfml/include/            # SFML 3 headers (libs/DLLs not committed)
```

## Building

### Requirements

- A C++17 compiler (MinGW-w64 via MSYS2 UCRT64 is recommended on Windows)
- [SFML 3.0](https://www.sfml-dev.org/download/)
- CMake 3.16 or newer (optional)

### 1. Add SFML

The repo only includes the SFML headers. Download the SFML 3.0 build that matches your compiler, then copy its `lib/` and `bin/` folders into `sfml/`:

```text
sfml/
├── include/   # already in the repo
├── lib/       # from the SFML download
└── bin/       # from the SFML download (the *-3.dll files)
```

If SFML is installed system-wide (for example `pacman -S mingw-w64-ucrt-x86_64-sfml`), you can skip this step.

### 2. Build and run

**Windows, one click:** double-click `run_game.bat` (g++) or `run_with_cmake.bat` (CMake).

**CMake, manually:**

```bash
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
./game.exe
```

**g++ directly:**

```bash
g++ -std=c++17 main.cpp Players.cpp Board.cpp Minigames.cpp GameManager.cpp Frontend.cpp \
    -o game.exe -I sfml/include -L sfml/lib \
    -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
```

Run `game.exe` from the project root so it can find `Final Assets/` and `resized_assets/`. Keep the four `sfml-*-3.dll` files next to the executable.

## Controls

| Input | Action |
|---|---|
| Mouse | Menu buttons, character select, roll button |
| Space / Enter | Roll the dice |
| Space | Mash, Timing, and Sequence minigames |
| ← / → or A / D | Dodge movement and Sequence input |
| Esc | Back to the menu, or quit |

## Known limitations

- Local multiplayer only: no online mode and no AI opponent
- Match history isn't saved
- The executable has to be run from the project root for asset paths to resolve

## Author

**Taha Saya**, Institute of Business Administration (IBA), Karachi
