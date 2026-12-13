# skip-list

A skip list in C++17: a sorted map with O(log n) expected search, insert and
erase, built from linked lists at several levels instead of a balanced tree.
No rotations, no rebalancing, about 200 lines, 8 tests.

```
$ make bench
1000000 random keys: 1000000 inserts, 1000000 lookups, 1000000 erases
skip list: 3156.56 ms total, 0.950401 million ops/s (1000000 lookups found)
std::map : 1397.89 ms total, 2.14609 million ops/s (1000000 lookups found)
ratio (skip list / std::map): 2.25808x
```

The honest result first: on single-threaded work this skip list is **2.3x
slower** than `std::map`. It is here to show the structure, not to beat the
standard library - the reason skip lists are used in practice is concurrency,
where a tree's rotations make locking hard and a skip list's local pointer
splices do not (see the limits section).

## What it does

- `insert(key, value)` (returns false and overwrites on a duplicate key),
  `find` (returns `nullptr` when absent), `contains`, `erase`, `size`, `empty`,
  `entries()` in key order.
- Level 0 is a sorted linked list of every node; each higher level keeps about
  a quarter of the nodes below it, so a search skips large stretches.
- Node height comes from coin flips, which is what keeps the structure balanced
  in expectation without any balancing code.

## How it works

```
level 2:  head ──────────────────────────▶ 30 ─────────▶ nullptr
level 1:  head ─────────▶ 10 ────────────▶ 30 ─────────▶ nullptr
level 0:  head ─▶ 5 ────▶ 10 ─▶ 20 ──────▶ 30 ─▶ 40 ───▶ nullptr

search for 20:  start at level 2, 30 > 20 so drop
                level 1, 30 > 20 so drop
                level 0, walk 5 → 10 → 20, found
```

**Why the levels help.** Walking level 0 to find a key near the end is O(n).
With a level above it that skips every fourth node, you take a quarter of the
steps; another level above that takes a sixteenth. With `log₄ n` levels the
expected search cost is O(log n) - the same shape as a balanced tree, reached
without ever rebalancing.

**Why the coin flip is the right random choice.** A node reaches level `k` with
probability `0.25^(k-1)`. That geometric distribution gives exactly the
expected number of nodes per level that the skip needs, and it is decided once
per node at insert time, so nothing ever moves afterwards.

**What `update[]` is for.** A search records the last node visited on each level.
Inserting then splices the new node in at those exact points, which is why an
insert touches only the neighbours of the new key - no rotation, no restructuring.

**Erasing trims the top.** After a delete, levels that no longer have any nodes
are dropped, so the structure does not keep paying for height it stopped using.

## Key files

| File | What is inside |
| --- | --- |
| `include/skip_list.hpp` | The whole structure: `SkipList<Key, Value>`, node type, `findGreaterOrEqual`, `randomLevel`. |
| `tests/test_skip_list.cpp` | 8 tests: insert/find, ordering, duplicates, erase, erase-everything, empty list, 20,000 random operations cross-checked against `std::map`, 50,000 keys all findable. |
| `bench/bench.cpp` | Same workload through the skip list and `std::map`, timed. |
| `Makefile` | `make test`, `make bench`, `make clean`. |

## How to run

Needs a C++17 compiler (tested with g++ 11). Nothing to install.

```bash
make test
make bench
```

## What I learned

- **The cross-check against `std::map` is the test that matters.** 20,000 random
  insert/erase/find operations with the same seed on both structures, asserting
  identical results after every operation. It found nothing after the design was
  right, which is a much stronger statement than three hand-written cases.
- **Randomisation replaces rebalancing.** A red-black tree carries rotations and
  colour rules; this carries one coin flip per insert. The price is that the
  guarantee is expected rather than worst case, and that the constants are worse
  (2.3x slower than `std::map` here, mostly pointer chasing).
- **Recording the search path makes insert trivial.** The same `update[]` array
  that insert needs is a by-product of the search, so there is no separate
  "find where this goes" pass.
- **Trimming height on erase is easy to forget.** Without it, deleting the tallest
  node leaves the structure searching from a level that has nothing on it.

## Limits and next steps

- Single-threaded, and `Key` must support `<` and `==`.
- The random generator lives in the list, so a copy would share nothing but the
  seed; copy and move are deleted rather than half-implemented.
- Slower than `std::map` in single-threaded use, as measured above.
- No range iteration without materialising `entries()`, no iterator type.
- Next steps: the version worth building - a lock-free or per-level-locked
  concurrent skip list, which is where the structure actually wins; then an
  iterator and a `lower_bound`.

## AI assistance

Built with an AI pair programmer (Instinct) writing code, tests, benchmark and
this README alongside me. The design, the measurements and running the suite
were done in the same session. Treat it as AI-assisted work, not purely
hand-written code.
