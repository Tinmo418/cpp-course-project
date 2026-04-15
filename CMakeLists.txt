cmake_minimum_required(VERSION 3.21)

project(MazeChasePrototype LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets Multimedia REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets Multimedia REQUIRED)

set(CORE_SOURCES
    src/map/MazeMap.cpp
    src/map/MazeGenerator.cpp
    src/寻路代码/Pathfinder.cpp
    src/entities/Actor.cpp
    src/entities/Player.cpp
    src/entities/Enemy.cpp
    src/entities/Item.cpp
    src/game/GameSession.cpp
    src/data/Repositories.cpp
)

add_library(maze_core STATIC ${CORE_SOURCES})
target_include_directories(maze_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(maze_chase
    src/app/AudioEngine.cpp
    src/app/main.cpp
    src/app/MainWindow.cpp
    src/app/PauseDialog.cpp
    src/app/TitleScreen.cpp
    src/app/ResultScreen.cpp
    src/game/GameController.cpp
    src/game/GameWidget.cpp
)

target_link_libraries(maze_chase PRIVATE maze_core Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Multimedia)
