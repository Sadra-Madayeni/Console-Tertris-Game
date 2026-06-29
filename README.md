# Arcade Tetris in C

classic Tetris clone built entirely in C for the Windows console. This project demonstrates foundational programming concepts, game loop mechanics, matrix manipulation, and advanced Windows console rendering for a smooth, flicker-free experience.

## Features

* **Flicker-Free Rendering:** Utilizes Windows API double-buffering (`CHAR_INFO` buffers) instead of standard console clearing.
* **Classic Mechanics:** Includes 7 standard Tetrominoes, soft drops, and hard drops.
* **Ghost Piece:** Displays a predictive shadow of where the piece will land.
* **Progressive Difficulty:** Game speed increases as the player clears lines and levels up.
* **Next Piece Preview:** UI element showing the upcoming Tetromino.
* **Dual Controls:** Supports both Arrow Keys and WASD for movement.

---

## How It's Implemented

### 1. The Rendering Engine (Double Buffering)
Standard `printf` and `system("cls")` cause severe screen flickering in real-time games. To solve this, the game uses the `windows.h` API to construct a frame in memory first:
* A 1D array `consoleBuffer` acts as a 2D screen buffer.
* Functions like `drawBox`, `drawText`, and `drawScreen` write characters and color attributes directly to this array.
* `WriteConsoleOutputA()` pushes the entire buffer to the screen in a single operation, resulting in perfectly smooth updates.

### 2. Data Structures
The core of the game relies on structured data to manage state:
* **`Tetromino` Struct:** Holds the 4x4 integer matrix representing the shape, its current X/Y coordinates on the board, and its color.
* **The Game Board:** A 2D integer array (`int board[BOARD_HEIGHT][BOARD_WIDTH]`) tracks locked pieces. A value of `0` means empty, while positive numbers represent the color of a locked block.
* **Piece Dictionary:** A 3D constant array (`PIECES[7][4][4]`) stores the baseline layout for the I, O, T, S, Z, J, and L pieces.

### 3. Core Mechanics
* **Collision Detection (`checkCollision`):** Before moving or rotating, the game iterates through the 4x4 matrix of the active piece. It checks if any solid block of the piece would overlap with the console walls, the floor, or a non-zero value in the `board` array.
* **Rotation (`rotatePiece`):** Matrix transposition is used to rotate pieces 90 degrees. A temporary piece is rotated first; if it passes the collision check, the rotation is applied to the active piece.
* **Line Clearing (`clearLines`):** The game scans the board from bottom to top. If a row contains no `0`s, it is cleared, and all rows above it are shifted down by one index.

### 4. The Game Loop
The `main()` function runs a continuous `while(!gameOver)` loop:
* **Input Handling:** `GetAsyncKeyState` enables non-blocking, real-time input detection for movement, rotation, and hard drops.
* **Timers:** Two integer counters (`dropTimer` and `moveTimer`) regulate game speed. `dropTimer` threshold decreases as the level goes up, simulating gravity. 
* **Frame Rate:** `Sleep(20)` caps the game loop, providing a consistent frame rate across different machines.

---

## Controls

| Action | Key |
| :--- | :--- |
| **Move Left** | `Left Arrow` or `A` |
| **Move Right** | `Right Arrow` or `D` |
| **Soft Drop** | `Down Arrow` or `S` |
| **Rotate** | `Up Arrow` or `W` |
| **Hard Drop** | `Spacebar` |

---

## Compilation and Execution

### Requirements
* **OS:** Windows (relies on `<windows.h>`)
* **Compiler:** GCC (MinGW) or MSVC

### Build Instructions
If you are using GCC in a terminal, navigate to the project directory and compile using:

```bash
gcc main.c -o tetris.exe
```
### run tetris.exe and enjoy!
