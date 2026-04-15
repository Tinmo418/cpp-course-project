QT += widgets multimedia

CONFIG += c++17
TEMPLATE = app
TARGET = MazeChasePrototype

SOURCES += \
    src/app/AudioEngine.cpp \
    src/app/MainWindow.cpp \
    src/app/PauseDialog.cpp \
    src/app/ResultScreen.cpp \
    src/app/TitleScreen.cpp \
    src/app/main.cpp \
    src/data/Repositories.cpp \
    src/entities/Actor.cpp \
    src/entities/Enemy.cpp \
    src/entities/Item.cpp \
    src/entities/Player.cpp \
    src/game/GameController.cpp \
    src/game/GameSession.cpp \
    src/game/GameWidget.cpp \
    src/寻路代码/Pathfinder.cpp \
    src/map/MazeGenerator.cpp \
    src/map/MazeMap.cpp

HEADERS += \
    src/app/AudioEngine.h \
    src/app/MainWindow.h \
    src/app/PauseDialog.h \
    src/app/ResultScreen.h \
    src/app/TitleScreen.h \
    src/data/Repositories.h \
    src/entities/Actor.h \
    src/entities/Enemy.h \
    src/entities/Item.h \
    src/entities/Player.h \
    src/game/GameController.h \
    src/game/GameSession.h \
    src/game/GameWidget.h \
    src/寻路代码/Pathfinder.h \
    src/map/MazeGenerator.h \
    src/map/MazeMap.h
