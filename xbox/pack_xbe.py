"""Run cxbe, then attach the seekable texture bank to the standalone XBE."""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

tool, *args = sys.argv[1:]
output_arg = next(i for i, arg in enumerate(args) if arg.upper().startswith("-OUT:"))
output = Path(args[output_arg][5:])
with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
    image = Path(tmp) / "game.xbe"
    args[output_arg] = "-OUT:" + str(image)
    subprocess.run([tool, *args], check=True)
    with image.open("ab") as dest, Path("generated/rotation/map_data.bin").open("rb") as bank:
        shutil.copyfileobj(bank, dest)
        dest.write(struct.pack("<4sI", b"ACTX", bank.tell()))
    os.replace(image, output)
