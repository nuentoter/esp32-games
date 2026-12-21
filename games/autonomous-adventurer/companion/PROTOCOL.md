# Bluetooth protocol v3

Classic SPP UUID 00001101-0000-1000-8000-00805f9b34fb. Newline-delimited ASCII.
Device uses SSP numeric comparison where available; confirm on its screen.
Commands from phone:
- GET: full single-line JSON snapshot; v=3, world seed, identity, current
  stats, traits, goal, equipment, 81-cell terrain map (0..5), journal,
  pending ID, maze seed, ruin coordinates/day, and last completed ID.
- ADVICE 0..5: explore, rest, gather, return, seek ruin, seek town.
- SAVE: explicit checkpoint.
- COMPLETE id seed route: up to 192 N/E/S/W moves. Both ID and seed must
  match. Firmware regenerates the exact maze and checks all moves, keys and
  final exit. A successful claim updates reward and consumes pending in one
  NVS blob write, rolling back if storage fails. Last claimed ID/seed are
  retained for safe retry if acknowledgement was lost.

Responses: OK|message, ERR|message, or JSON snapshot. Inputs exceeding
239 characters, or containing non-ASCII/control characters, are discarded.
The app requests rather than receives continuous unsolicited updates.
Maze generation uses 32-bit LCG, randomized DFS, direction order NESW, 5x5
cells, start 0, exit 24, three unique key cells in 1..23. C++ and Java
implement the same generator and CI diffs 100 seed outputs.
