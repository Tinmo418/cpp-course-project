# Maze Chase Prototype

A Qt Widgets course-project prototype for a 2D maze chase game inspired by the provided demo video.

## Features

- Randomly generated maze with guaranteed path to the exit
- Player movement, enemy pursuit, and three item effects
- HUD for score, level, timers, and status
- Title screen, result screen, and painter-based game view
- JSON persistence for settings and records

## Build

This project expects Qt Widgets to be installed locally.

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
```

## Core Logic Tests

The repository includes pure C++ tests for the non-Qt game logic:

```bash
zsh scripts/run_core_tests.sh
```

These tests verify maze generation, item timers, level progression, and JSON persistence.

