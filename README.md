# Snakes and Ladders: OOP Mini-Game Edition

## Project overview

This is a C++17/SFML implementation of Snakes and Ladders with randomized snakes and ladders, multiple players, difficulty levels, animated movement, and four minigames. The project is structured so that the backend/OOP logic is separated from the SFML frontend.

The main design focus is the backend:

- `Players` stores player identity and board position.
- `Board` generates and stores snakes/ladders using maps.
- `Minigames` defines an abstract base class for all minigames.
- `MashMiniGame`, `DodgeMiniGame`, `TimingminiGame`, and `SequenceMiniGame` inherit from `Minigames`.
- `GameManager` controls turns, dice rolls, state transitions, minigame creation, snake/ladder resolution, and the win condition.
- `Frontend` uses SFML for rendering, input, sound, menus, and animations.

## File structure

```text
main.cpp
Players.h / Players.cpp
Board.h / Board.cpp
Minigames.h / Minigames.cpp
GameManager.h / GameManager.cpp
Frontend.h / Frontend.cpp
Final Assets/Assets/       # images, fonts, and audio used by the frontend
sfml/                       # local SFML include/lib/bin folder, if using bundled SFML
CMakeLists.txt              # CMake build file
Makefile                    # simple g++ build option
run_game.bat                # Windows build/run helper, if included
```

## Requirements

- C++17-compatible compiler
- MinGW-w64/MSYS2 GCC recommended on Windows
- SFML 3.0
- Required SFML DLLs beside the executable when running on Windows

## Build option 1: CMake

From the project root:

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

If SFML is installed through MSYS2, CMake may find it automatically. If the bundled `sfml/` folder is present in the project root, the provided `CMakeLists.txt` can also use the local include and library folders.

## Build option 2: Makefile / direct g++

From the project root:

```bash
make
```

Equivalent direct command on Windows MinGW:

```bash
g++ -std=c++17 main.cpp Players.cpp Board.cpp Minigames.cpp GameManager.cpp Frontend.cpp -o game.exe -I sfml/include -L sfml/lib -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
```

## Running

After building, run:

```bash
./game.exe
```

On Windows, keep these DLLs beside `game.exe`:

```text
sfml-graphics-3.dll
sfml-window-3.dll
sfml-audio-3.dll
sfml-system-3.dll
```

The asset folder must also remain in the same relative location expected by the frontend.

## Controls

- Mouse: menu buttons, character selection, roll button
- Space / Enter: roll dice when waiting for roll
- Space: mash minigame, timing minigame, sequence minigame input
- Left / Right or A / D: dodge minigame movement and sequence minigame input
- Escape: return to menu or exit depending on screen

## OOP concepts demonstrated

- Encapsulation: private player position, board maps, and game state
- Composition: `GameManager` owns players, board, and active minigame
- Inheritance: all minigame classes inherit from `Minigames`
- Polymorphism: active minigame is stored as `std::unique_ptr<Minigames>` and updated through a virtual function
- Abstraction: frontend interacts with high-level backend methods instead of directly changing rule data
- State machine: `GameState` controls legal transitions between rolling, walking, minigame, sliding, and game over


## Known limitations

- Local multiplayer only
- No saved match history
- No online mode
- No AI player
- Frontend depends on correct asset paths
