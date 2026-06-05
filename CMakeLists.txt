cmake_minimum_required(VERSION 3.16)

project(SnakesAndLadders LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# put game.exe in the project root so assets and dlls are found correctly
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}")

add_executable(game
    main.cpp
    Board.cpp
    Players.cpp
    Minigames.cpp
    GameManager.cpp
    Frontend.cpp
)

# use the bundled SFML folder included with the project
target_include_directories(game PRIVATE
    "${CMAKE_SOURCE_DIR}/sfml/include"
)

target_link_directories(game PRIVATE
    "${CMAKE_SOURCE_DIR}/sfml/lib"
)

target_link_libraries(game PRIVATE
    sfml-graphics
    sfml-window
    sfml-audio
    sfml-system
)

# windows system libraries commonly needed by SFML/MinGW builds
if(WIN32)
    target_link_libraries(game PRIVATE
        opengl32
        winmm
        gdi32
    )
endif()

# copy SFML dlls next to game.exe after building
if(WIN32)
    add_custom_command(TARGET game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/sfml/bin/sfml-audio-3.dll"
            "${CMAKE_SOURCE_DIR}/sfml/bin/sfml-graphics-3.dll"
            "${CMAKE_SOURCE_DIR}/sfml/bin/sfml-window-3.dll"
            "${CMAKE_SOURCE_DIR}/sfml/bin/sfml-system-3.dll"
            "$<TARGET_FILE_DIR:game>"
    )
endif()
