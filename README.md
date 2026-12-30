# Is This Checkmate?

An offline desktop chess game for Windows, written in C++17 with raylib. Play the built-in engine, share the board with another player, or practice with puzzles and interactive lessons.

![Is This Checkmate? home screen](docs/screenshots/home.png)

## Screenshots

| Local match with clocks and a hint | Game review and move grading |
| --- | --- |
| [![Local multiplayer](docs/screenshots/local.png)](docs/screenshots/local.png) | [![Game review](docs/screenshots/review.png)](docs/screenshots/review.png) |

[View game options and board themes](docs/screenshots/options.png)

## Build and play

Use the Windows raylib distribution with w64devkit. The project was tested with raylib 6.2. The build expects `w64devkit\bin\g++.exe`, `raylib\src\raylib.h` and `raylib\src\libraylib.a` under `C:\raylib`. For another installation set `$env:RAYLIB_ROOT` to its root in PowerShell.

From the repository folder, run

```powershell
.\build.bat
& ".\Is This Checkmate.exe"
```

The build runs the chess rules and evaluation tests before compiling the game. It writes evaluation results to `scores.txt`. Run `.\interface_tests.bat` for interface checks in a temporary folder.

## Features

- Three engine levels, local multiplayer, optional clocks and a position editor
- Save and continue, match replay, move ratings, estimated accuracy and hints
- Training puzzles, lessons, challenges and unlockable board colours

See [the player guide](PLAY.md) for controls and scoring. Local settings, profiles and games stay outside version control.

## Assets

Keep the assets folder next to the executable. The included `assets/default.png` supplies all twelve pieces. A local `assets/pieces.png` overrides it. Use six equal square columns in king, queen, bishop, knight, rook, pawn order, with White above Black.

Seven MP3 clips are included in `assets/sounds/`. The three WAV cues are optional and are not bundled. Missing files are skipped.

| Event | File |
| --- | --- |
| Move and castle | move.mp3 |
| Capture | capture.mp3 |
| Check | check.mp3 |
| Promotion | promote.wav |
| Rook sacrifice | rook.mp3 |
| Victory and defeat | win.mp3, lose.mp3 |
| Checkmate | checkmate.mp3, slash.wav, boom.wav |

The included audio belongs to its respective copyright holders. No redistribution rights are granted. The local piece override is ignored by Git. The game loads Segoe UI fonts from Windows.

## Source guide

- `position`, `moves` and `engine` implement the chess rules and search independently of raylib.
- `session` manages save files, exercises and move grading.
- `main.cpp`, `gui.cpp`, `home.cpp`, `gameplay.inc`, `pages.inc` and `theme.h` handle the window and interface.
- `audio.cpp` and `cutscene.cpp` handle sound and the checkmate sequence.
