# The Last Train

Deterministic C++17 text rescue game for CS-1002 (Programming Fundamentals). No OOP classes.

Roll numbers: 26i2605, 26i2624

## Build
Windows (MinGW + CMake):

    cmake -S . -B build -G "MinGW Makefiles"
    cmake --build build

Linux / macOS / Git Bash:

    g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train

## Run
Run from the project folder so ./data and ./out are found:

    ./build/last_train.exe        (Windows)
    ./last_train                  (Linux / macOS)

Commands: m <f> <r> | i | c <sym> | u <sym> | k <code> | s | l | h | q

## Test inputs (data/)
- input_win.txt: full winning run
- input_lose_time.txt: runs out of Time
- input_invalid.txt: bad inputs, wall, locked door, missing items
- input_save.txt and input_load.txt: save and load test

Run one in PowerShell:

    Get-Content data/input_win.txt | ./build/last_train.exe

Linux / macOS:

    ./last_train < data/input_win.txt

## Verify determinism
    Get-Content data/input_win.txt | ./build/last_train.exe | Set-Content -Encoding ascii out/run_win_1.txt
    Get-Content data/input_win.txt | ./build/last_train.exe | Set-Content -Encoding ascii out/run_win_2.txt
    Get-FileHash out/run_win_1.txt, out/run_win_2.txt

Identical hashes mean identical outputs. Sample outputs are in /out:
game_summary.txt (winning run), savegame.txt and the run logs.