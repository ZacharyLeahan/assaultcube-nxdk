"""Compile and run the portable bot-match regression with host Clang or GCC."""
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
cc, cxx = os.getenv("CC", "cc"), os.getenv("CXX", "c++")


def run(*args):
    subprocess.run(args, cwd=ROOT, check=True)


with TemporaryDirectory() as directory:
    tmp = Path(directory)
    objects = []
    for source in (Path("level_assets.c"), Path("map_data.c"), Path("map_rotation.c"), Path("navigation.c"), Path("bot_route.cpp"), Path("grenade.cpp"), Path("shot_light.c"), Path("prop_depth.c"), Path("ambience.c"), Path("tests/match_perception.cpp"), Path("tests/duel.c")):
        obj = tmp / (source.stem + ".o")
        run(cxx if source.suffix == ".cpp" else cc, "-DAC_HOST_TEST", "-I.", "-O2", "-c", source, "-o", obj)
        objects.append(obj)
    exe = tmp / ("duel.exe" if os.name == "nt" else "duel")
    run(cxx, *objects, "-o", exe)
    run(exe)
