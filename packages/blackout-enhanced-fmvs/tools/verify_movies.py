from pathlib import Path
import sys

if len(sys.argv) == 1:
    sys.exit("Missing enhanced FMVs. Run git lfs pull in blackout-mods.")

for movie in map(Path, sys.argv[1:]):
    with movie.open("rb") as stream:
        if stream.read(42).startswith(b"version https://git-lfs.github.com/spec/"):
            sys.exit(f"{movie} is a Git LFS pointer. Run git lfs pull in blackout-mods.")
