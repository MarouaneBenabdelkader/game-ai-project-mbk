# marouane_bk_bot

An intelligent bot for a 16-hole Mancala-type board game, developed for the AI Game Programming course.

## Author

**Marouane BENABDELKADER**

## Overview

This project implements a competitive game-playing agent using:
- **Minimax algorithm** with alpha-beta pruning
- **Iterative deepening** for time management
- **Custom evaluation function** with 4 weighted criteria

## Game Description

The game is a Mancala variant with:
- 16 holes (8 per player: odd holes for Player 1, even for Player 2)
- 3 seed types: Red (R), Blue (B), Transparent (T)
- Different sowing rules per color
- Capture mechanic when holes reach exactly 2 or 3 seeds
- Win condition: first to capture 49 seeds

## Project Structure

```
game_programming/
├── marouane_bk_bot.cpp    # Bot source code (C++)
├── marouane_bk_bot.exe    # Compiled bot executable
├── Arbitre.java           # Game arbiter
├── JoueurExterne.java     # External player interface
├── rapport.tex            # Project report (LaTeX)
└── README.md              # This file
```

## Compilation

```bash
g++ -O3 -std=c++17 -static -static-libgcc -static-libstdc++ -o marouane_bk_bot.exe marouane_bk_bot.cpp
```

## Usage

### Running the bot directly
```bash
# As Player 1 (odd holes)
marouane_bk_bot.exe JoueurA

# As Player 2 (even holes)
marouane_bk_bot.exe JoueurB
```

### Running with the arbiter
```bash
# Compile the arbiter
javac Arbitre.java

# Run a game
java Arbitre
```

## Algorithm Details

### Evaluation Function

$$E(s) = 100 \cdot \Delta_{score} + 5 \cdot \Delta_{seeds} + 10 \cdot \Delta_{mobility} + 15 \cdot \Delta_{capture}$$

| Criterion | Weight | Description |
|-----------|--------|-------------|
| Score Difference | 100 | Captured seeds difference |
| Seed Control | 5 | Seeds in own holes |
| Mobility | 10 | Available moves count |
| Capture Potential | 15 | Vulnerable opponent holes |

### Parameters

- **Max depth**: 8 levels
- **Time limit**: 1800 ms (within 2s arbiter timeout)
- **Win threshold**: 49 seeds

## Performance

- **Average depth reached**: 6-8 levels
- **Win rate**: ~75% against tested bots

## License

This project was developed for educational purposes as part of the AI Game Programming course.
