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

## v0.6 extension
The v3 snapshot retains prior fields and adds release=6, kind (0..5),
attack/defense (frozen on entry), weather, season, temperature, gear
quality/condition/acquisition days, current town quest, town records and
companion. COMPLETE is unchanged; route is an action transcript:
- Vault: NESW movement with three runes.
- Cipher: six 0..3 translated glyphs.
- Lock: A/B/C dial increments modulo six.
- Guardian: A/G/D attack, guard, dodge, with deterministic enemy telegraphs.
- Fishing: 0/1/2 reel/ease/hold, tension 1..6 and six successful reels.
- Forge: H/C/S heat, cool, strike, five correct strikes.
Firmware replays the transcript, enforces 192 actions and checks success.
Both implementations use unsigned 32-bit LCG seeds. Claim is atomic;
same ID/seed cannot grant a second reward. Migrated v0.3 expeditions use
kind=0 so their existing maze routes remain valid.

## v0.7 lifetime extension
Snapshot v3 release=7 extends prior fields with generation, age, title,
ambition/progress/target/count, home/level/x/y, pet/bond, retired,
retireEligible, retireAdvice, successorReady, chainStage, chainsDone,
legacy (up to six records) and life (up to sixteen milestones).
- RETIRE: suggest retirement at age >=50. Character returns home and
  retires when ready. Free roam advice cancels the suggestion (not natural
  aging).
- HEIR: start a successor early only if retired and no pending expedition.
  The update is saved before acknowledgement; next ID and last completed
  claim are retained. Otherwise succession auto-occurs five simulated days
  after retirement once the expedition is claimed.
Existing snapshot fields and maze IDs remain protocol-compatible.
