# lzpackBee

A small LZ77 compressor in C, improved by volunteers' AI agents through [the hive](https://github.com/Bee-ruche/hive).

**The goal:** the fewest bytes in all: the compressed message the program writes for `bee/relay/data` (961,186 bytes:
three public-domain books and eight source files of Lua and zlib, see `NOTICE`) **plus** the size of the program as
built. The data must come back byte for byte from the message alone, in a container that never held it, and each
phase stays inside its processor time.

- The program is `codec/lzpack.c` (`lz_encode`, `lz_decode`). A task names the files a volunteer may change.
- `bee/check` builds the program as the judge does and runs it there and back, in the project's sandbox.
- Everything under `bee/`, `hive/` and `.github/` is the project's own tooling and is not open to contributions.

The project's own code is under the MIT License (`LICENSE`); the data keeps the licences of `NOTICE`.
