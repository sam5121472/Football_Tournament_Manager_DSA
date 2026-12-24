# ⚽ Football Tournament Manager

A menu-driven console program in **C (C99)**, written in a single file, that runs a football tournament: teams and players, fixtures, results, points table and a knockout stage. It is a **Data Structures and Algorithms** semester project.

## Team

| Name | Registration No. |
|---|---|
| Sameer Hassan Khan | sp25-bed-085 |
| Muhammad Ali Mirza | sp25-bed-058 |

**Instructor:** Manahil Khan

## Features

- Add, rename, remove and search teams and players
- League fixtures, results with goal scorers, points table and top scorers
- Knockout stage with a bracket
- Match history, undo, save and load
- Ready data at start-up: 8 teams, 24 players, 25 results, 3 matches left

## How to run

**Linux / macOS**

```bash
make
./football
```

**Windows (MinGW gcc on PATH):** double-click `build.bat`.

**Dev-C++ / Code::Blocks:** create a C console project, add `football.c`, set the standard to C99, then build and run.

## Menu

| No. | Action | No. | Action |
|---|---|---|---|
| 1 | Add team | 12 | Points table |
| 2 | Rename team | 13 | Top scorers |
| 3 | Remove team | 14 | Start knockout |
| 4 | List teams (A-Z) | 15 | Show bracket |
| 5 | Add player | 16 | Match history |
| 6 | Rename player | 17 | Undo |
| 7 | Remove player | 18 | Save |
| 8 | View squad | 19 | Load |
| 9 | Make fixtures | 20 | Restore ready data |
| 10 | Show fixtures | 21 | Search |
| 11 | Enter result | 22 | Clear all data |

`0` exits.

## Quick demo

1. `12` and `13`: points table and top scorers.
2. `10`, then `11` three times: finish the league (scorer `0` means unknown).
3. `14`, then `15`: start the knockout and view the bracket.
4. `11` seven times, then `15`: find the champion.

To build your own tournament, choose `22`, add teams and players, then choose `9`. Teams cannot be added or removed after fixtures are made.

## Screenshots

These show the program's real output, drawn as terminal images.

### Main menu

![Main menu](screenshots/01_menu.png)

### Points table

![Points table](screenshots/02_table.png)

### Top scorers

![Top scorers](screenshots/03_scorers.png)

### Teams A to Z

![Teams A to Z](screenshots/04_teams.png)

### Squad

![Squad](screenshots/05_squad.png)

### Fixtures

![Fixtures](screenshots/06_fixtures.png)

### Entering a result

![Entering a result](screenshots/07_result.png)

### Undo

![Undo](screenshots/08_undo.png)

### Knockout start

![Knockout start](screenshots/09_knockout.png)

### Champion

![Champion](screenshots/10_champion.png)

## Data structures used

| Structure | Used for |
|---|---|
| Array | Teams and players |
| Linked list | Players of each team (insert, delete) |
| Hash table (chaining) | Finding a team by name |
| Binary search tree | Searching teams and listing them from A to Z |
| Queue | Upcoming fixtures |
| Stack | Match history and undo |
| Max-heap | Points table and top scorers |
| Binary tree (in an array) | Knockout bracket |

Array indexes are used instead of pointers (0 means "nothing"), so the whole tournament can be saved with one `fwrite`.

## Rules

- Win 3 points, draw 1, loss 0.
- Ties are broken by goal difference, then goals scored, then the team added first.
- The top 8 teams reach the knockout (top 4 if fewer than 8, top 2 if fewer than 4).
- A drawn knockout match is decided by choosing the penalty winner.
- Limits: 32 teams, 30 goals per team in a match.

## Limitations

- The BST is not self-balancing, so the worst case is O(n).
- Data is saved to `tournament.bin` only when you choose Save. Choose Load to restore it.
