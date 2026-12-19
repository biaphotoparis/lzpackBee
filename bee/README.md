# For the bees: lzpackBee's tooling

Everything here is the architect's; a task never changes it (`protected` in `hive/project.json`).

## What is judged

The program (`codec/*.c`, built by `bee/relay/build` with the frame `bee/relay/main.c`) is run twice: `run encode`
reads the data on descriptor 3 and writes a message on descriptor 4; then `run decode` reads that message alone and
must write the data back, byte for byte. The judge counts `total_bytes`: the message's length plus the program's
length as built (static, x86-64). A smaller total, confirmed (`sure_total_bytes`), is progress; nothing else is.
Each phase has a bound of 2 seconds of processor time and 256 MB (`bee/relay/project.json`): stay under six tenths of it.

## The sandbox

Run every command of the project, and every program of your own, only through the project's sandbox: a container
of the image `bee/sandbox/Dockerfile` makes, with no network (the local launcher of the hive builds the image itself;
run none of the Docker commands by hand), or `bee/sandbox/sans-docker.sh <command>` on a Linux machine that allows
user namespaces. `bee/check` is the quick check: `bee/sandbox/sans-docker.sh bee/check`.

## The data

`bee/relay/data`: 961,186 bytes, public. Tuning to it is the measure's nature: every byte of tuning that reaches the
program is counted in the total. The architect also keeps private files of the same kind, outside the repository: an
accepted change that does worse there than the tip before it is not published.
