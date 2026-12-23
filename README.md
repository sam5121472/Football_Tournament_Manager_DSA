# ⚽ Football Tournament Manager

A menu-driven console program in **C (C99)**, written in a single file, that runs a football tournament: teams and players, fixtures, results, points table and a knockout stage. It is a **Data Structures and Algorithms** semester project.

## Team

| Name | Registration No. |
|---|---|
| Sameer Hassan Khan | sp25-bed-085 |
| Muhammad Ali Mirza | sp25-bed-058 |

**Instructor:** Manahil Khan

## How to run

**Linux / macOS**

```bash
make
./football
```

**Windows (MinGW gcc on PATH):** double-click `build.bat`.

**Dev-C++ / Code::Blocks:** create a C console project, add `football.c`, set the standard to C99, then build and run.

## Quick demo

Choose `20` (demo data), `9` (make fixtures), `11` (enter a result), `12` (points table), `17` (undo).

The knockout stage (`14`) opens after all league matches are played (28 in the demo).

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
