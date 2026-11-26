"""Combine the two baked map tables, sharing identical data and texture payloads."""
import gzip
import re
import struct

# These are the three declaration forms written by the Xbox asset bakers.
DECL = re.compile(r"^#define (\w+) ([^\n]+)|static const ([\w ]+) (\w+)(\[[^=]*?)\s*=\s*(\{.*?\});", re.M | re.S)


def declarations(text):
    text = re.sub(r"enum \{ (.*?) \};", lambda m: "\n".join(
        "#define " + value.replace("=", " ") for value in m[1].split(", ")), text)
    if DECL.sub("", text).strip():
        raise ValueError("Unknown generated declaration")
    return {m[1] or m[4]: m for m in DECL.finditer(text)}


def combine(first, second):
    a, b = declarations(first), declarations(second)
    if a.keys() != b.keys():
        raise ValueError("Map tables have incompatible layouts")
    lines = ['#include "map_rotation.h"']
    for name, entry in a.items():
        other = b[name]
        if entry[0] == other[0]:
            lines.append(entry[0])
        elif entry[1]:
            lines.append(f"#define {name} (active_map ? ({other[2]}) : ({entry[2]}))")
        else:
            for i, row in enumerate((entry, other)):
                lines.append(f"static const {row[3]} map{i}_{name}{row[5]} = {row[6]};")
            lines.append(f"#define {name} (active_map ? map1_{name} : map0_{name})")
        if entry[4]:
            parts = [name, name] if entry[0] == other[0] else ["map0_"+name, "map1_"+name]
            counts = [f"(sizeof({n})/sizeof({n}[0]))" for n in parts]
            lines.append(f"#define {name}_count (active_map ? {counts[1]} : {counts[0]})")
            lines.append(f"#define {name}_capacity ({counts[0]} > {counts[1]} ? {counts[0]} : {counts[1]})")
    return "\n".join(lines)+"\n"


def build_rotation(out, packages):
    target = out / "rotation"
    target.mkdir(exist_ok=True)
    maps = ("ac_desert", "ac_desert2")
    dirs = (out, out / maps[1])
    textures = bytearray()
    offsets = {}
    tables = []
    identities = []
    for name, directory in zip(maps, dirs):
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
    (target/"map_data.bin").write_bytes(textures)
    (target/"gpu.h").write_text(combine(*tables))
    for header in ("water","starts","items","ambience","corners","clips","ladders","prop_bounds"):
        (target/(header+".h")).write_text(combine(*[(d/(header+".h")).read_text() for d in dirs]))
