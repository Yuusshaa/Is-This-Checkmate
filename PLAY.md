# Is This Checkmate?

Open **Is This Checkmate.exe** with the assets folder alongside it.

## Play

Quick play starts as White on Medium. Custom games and local multiplayer offer untimed play or 3, 5, 10 or 15 minutes per side. Use the editor for a different starting position. Right-click to erase a piece. Custom positions start with castling and en passant rights off. The editor checks basic legality, not historical reachability.

You have one Continue slot. Moves, pause and exit save a match. Starting another match asks before replacing a save. Training and reviews leave the slot alone. Clocks pause in menus. Undo restores the time recorded before the move. Running out of time awards the opponent a win.

Challenge opponents use the three existing engine levels. Win as White to unlock the next one.

## Training

Try the four interactive lessons, three forced mates and three tactics. Solve one puzzle to unlock Grove and all six to unlock Dusk. Choose a board under Settings > Game options. Free analysis lets you play both sides and undo individual moves.

## Profile

Click your name to edit it. Press Enter to finish. Statistics count computer and challenge matches. Local games also appear in history. Review grades fill in as analysis runs. Use the arrow keys to replay or Next error to find a move that cost at least 40 centipawns.

The fixed two-ply engine compares each choice with its preferred move, including quiescence. Losses under 40 centipawns are Good. Inaccuracy starts at 40, Mistake at 100 and Blunder at 250. Accuracy averages a simple estimate per move, deducting one percentage point per three centipawns lost, capped at 100 points lost. This is an in-game estimate.

## Controls

Click or drag to move. Esc pauses or goes back. H hints, F flips, U undoes and F11 toggles borderless fullscreen. Space or Esc skips the finale. F8 and F9 preview win and loss sequences.

Keep player.txt, settings.txt, continue.txt and matches.txt beside the executable. Run build.bat to rebuild and run the chess tests. Run interface_tests.bat for simulated input checks in a fresh temporary directory.
