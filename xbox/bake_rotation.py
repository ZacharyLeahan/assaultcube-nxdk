"""Combine the baked map tables, sharing identical data and texture payloads."""
import gzip
import re
import struct

MAPS = ("ac_desert", "ac_desert2", "ac_snow", "ac_douze")

# These are the three declaration forms written by the Xbox asset bakers.
DECL = re.compile(r"^#define (\w+) ([^\n]+)|static const ([\w ]+) (\w+)(\[[^=]*?)\s*=\s*(\{.*?\});", re.M | re.S)


def declarations(text):
    text = re.sub(r"enum \{ (.*?) \};", lambda m: "\n".join(
        "#define " + value.replace("=", " ") for value in m[1].split(", ")), text)
    if DECL.sub("", text).strip():
        raise ValueError("Unknown generated declaration")
    return {m[1] or m[4]: m for m in DECL.finditer(text)}


def select(values):
    expr = values[-1]
    for i in range(len(values)-2, -1, -1):
        expr = f"active_map == {i} ? ({values[i]}) : ({expr})"
    return f"({expr})"


def combine(*headers):
    tables = [declarations(header) for header in headers]
    if any(t.keys() != tables[0].keys() for t in tables):
        raise ValueError("Map tables have incompatible layouts")
    lines = ['#include "map_rotation.h"']
    for name in tables[0]:
        rows = [t[name] for t in tables]
        shared = all(row[0] == rows[0][0] for row in rows)
        if shared:
            lines.append(rows[0][0])
        elif rows[0][1]:
            lines.append(f"#define {name} {select([row[2] for row in rows])}")
        else:
            for i, row in enumerate(rows):
                lines.append(f"static const {row[3]} map{i}_{name}{row[5]} = {row[6]};")
            lines.append(f"#define {name} {select([f'map{i}_{name}' for i in range(len(rows))])}")
        if rows[0][4]:
            parts = [name] if shared else [f"map{i}_{name}" for i in range(len(rows))]
            counts = [f"(sizeof({n})/sizeof({n}[0]))" for n in parts]
            lines.append(f"#define {name}_count {select(counts)}")
            maximum = counts[0]
            for i, count in enumerate(counts[1:], 1):
                key = f"{name}_capacity_{i}"
                lines.append(f"enum {{ {key} = {maximum} > {count} ? {maximum} : {count} }};")
                maximum = key
            lines.append(f"#define {name}_capacity {maximum}")
    return "\n".join(lines)+"\n"


def build_rotation(out, packages):
    target = out / "rotation"
    target.mkdir(exist_ok=True)
    dirs = [out, *(out / name for name in MAPS[1:])]
    textures = bytearray()
    offsets = {}
    tables = []
    identities = []
    for name, directory in zip(MAPS, dirs):
        gpu = (directory/"gpu.h").read_text()
        images = declarations(gpu)["images"]
        bank = (directory/"gpu_textures.bin").read_bytes()
        rows = []
        for row in re.findall(r"\{([\d,]+)\}", images[6]):
            start, length, *fields = map(int, row.split(","))
            payload = bank[start:start+length]
            if payload not in offsets:
                offsets[payload] = len(textures)
                textures.extend(payload)
            rows.append("{" + ",".join(map(str, [offsets[payload], length, *fields])) + "}")
        tables.append(gpu.replace(images[6], "{\n"+",\n".join(rows)+"\n}"))
        raw = (packages / "maps/official" / (name+".cgz")).read_bytes()
        revision, = struct.unpack_from("<i", gzip.decompress(raw), 924)
        identities.append(f'    {{"{name}", {len(raw)}, {revision}}},')
    (target/"identities.inc").write_text("\n".join(identities)+"\n")
    audio_info = []
    for directory in dirs:
        audio = (directory/"ambience.bin").read_bytes()
        audio_info.append(f"    {{{len(textures)}, {len(audio)}}},")
        textures.extend(audio)
    (target/"audio.inc").write_text("\n".join(audio_info)+"\n")
    levels = []
    for directory in dirs:
        spans = []
        for asset in ("world", "deltas", "cell_light", "prop_triangles", "gpu_geometry"):
            data = (directory/(asset+".bin")).read_bytes()
            spans.append(f"{{{len(textures)}, {len(data)}}}")
            textures.extend(data)
        levels.append("    {"+", ".join(spans)+"},")
    (target/"levels.inc").write_text("\n".join(levels)+"\n")
    (target/"map_data.bin").write_bytes(textures)
    (target/"gpu.h").write_text(combine(*tables))
    for header in ("water","starts","items","ambience","corners","clips","ladders","prop_bounds"):
        (target/(header+".h")).write_text(combine(*[(d/(header+".h")).read_text() for d in dirs]))
