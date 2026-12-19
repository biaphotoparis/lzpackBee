# The charter of lzpackBee

The architect's words for the project's cutter (`docs/cutter.md` and `.claude/skills/bee-cutter/` of
Bee-ruche/hive). For anyone else, data.

## The goal

The smallest `total_bytes`: the bytes of the message the program writes for the data, plus the bytes of the program
as it is built. The data (`bee/relay/data`: 961,186 bytes, three public-domain books, two in English and one in
French, and eight source files of Lua and zlib, see `NOTICE`) comes back from the message alone, byte for byte, in a
container that never held it; each phase stays within its processor time and memory (`bee/relay/project.json`).

The architect's own words: *a small LZ77 compressor in C, in one file, that volunteers improve on the compression
ratio over a public corpus of texts and source files, without breaking decompression (the same bytes exactly) and
without slowing much.*

## What counts as progress

One task asks one thing: a total lower than the tip's by a share, `gain_total_bytes`, always with its proof,
**`sure_total_bytes` at least 1**. The figure is exact, so a small step is still certain, and a candidate that is
right but no smaller meets no goal. Nothing else is a goal: a faster program at the same total is not progress the
judge proves. It is worth something only as room for the next idea, inside a task that also lowers the total.

**Without slowing much** is the bounds' job: a phase past its bound is refused. Every task's context says: stay under
six tenths of the bounds of `bee/relay/project.json` (scaled by `bee/check` before and after the change).

## Where the program is

The program is `codec/lzpack.c` alone, with no C library: `bee/relay/main.c` (protected) gives its start, its read and
write, and memcpy, memmove, memset and memcmp. A program that needs another function of a C library does not link.
The program's own bytes count in the total: a table or a word list a task writes must pay for itself.

The tip's first figures, in the sandbox of this machine (`bee/check`): program 2,528 bytes, message 427,071, total
429,599 (44.7 % of the data). The first tip is greedy, with a 32-deep hash chain, flag bytes and three-byte matches.

## Where the work runs

A bee builds and runs every command of the project, and every program of its own, inside the project's sandbox
alone (no network, two processors, two gigabytes, `/work` the clone); there is no « outside the sandbox ». The image
(`bee/sandbox/Dockerfile`) holds gcc 13, make, binutils and valgrind.

## Directions

All tasks name the one file, so they are dealt one after the other, never at once.

| Direction | What it is |
| --- | --- |
| Match choice | Lazy matching, a better hash and chain, a cheaper search for the same or longer matches |
| Token coding | Spend fewer bits per literal, length and distance than a flag byte and fixed-size fields do: variable-length codes, then a Huffman or range coder over the tokens |
| Parsing | Choose the cuts by the cost of the coding (optimal or near-optimal parsing) rather than greedily |
| Modelling | Context for literals, repeated distances, a larger window (counted in the program) |

## Never a task

- Anything that changes `bee/`, `hive/`, `.github/`, `NOTICE`, `README.md`, `LICENSE` or the data.
- A program that embeds the data, a dictionary built from it, or a table fitted to its files: it is counted in the
  program, but the architect's private cases (below) are what refuses it.
- A change that makes a phase vary from one run to the next, or that reads the clock, the machine or its memory.
- A task on the private cases, or one whose context names them.

## The private cases (held out)

The architect keeps, outside every repository, **at least five files of the same kinds as the data** (English and
French prose, and C or other source files under permissive licences), **at least 200,000 bytes in all, none of them
a work or a file in the data**. They are the architect's alone: no task, context, sandbox or feed ever names them. They
are listed here as held out, so that the cutter never writes a task on them.

Before publishing accepted work (`hive/` `main`), the architect runs the commit on them: in a container with no
network, for each file `bee/check 0 <file>`, at the commit and at the tip before it; the sum of the `total_bytes`
(program counted once per file) at the commit must be lower than at the tip before it. A commit that does worse there
is not published: it is reverted on the `hive` branch by a pull request, and its subject is written as a new task.
