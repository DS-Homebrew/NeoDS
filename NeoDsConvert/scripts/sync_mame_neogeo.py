#!/usr/bin/env python3
"""
Optional maintainer helper to sync NeoDsConvert driver tables with a target MAME release tag
(e.g., --tag mame0289, --tag mame0295) and run the 6-point static integrity audit.
Building and running NeoDsConvert itself requires only C++ and zlib (no Python).
"""
import argparse
import re
import sys
import urllib.request
import xml.etree.ElementTree as ET
from pathlib import Path

SUB, HOST, REPO = "raw", "githubusercontent.com", "mamedev/mame"

def fetch_text(url: str) -> str:
    req = urllib.request.Request(url, headers={"User-Agent": "NeoDsConvert-Sync/1.0"})
    with urllib.request.urlopen(req, timeout=30) as resp:
        return resp.read().decode("utf-8", errors="replace")

def audit_drivers(base_dir: Path) -> int:
    combined = ""
    for fname in ("neodrvr.cpp", "neodrvr_modern.inc", "neodrvr_xml.inc"):
        p = base_dir / fname
        if p.exists():
            combined += "\n" + re.sub(r"/\*.*?\*/|//[^\n]*", "", p.read_text(), flags=re.DOTALL)

    rom_blocks = {m.group(1): m.group(2) for m in re.finditer(r'ROM_START\s*\(\s*([a-zA-Z0-9_]+)\s*\)(.*?)\bROM_END\b', combined, re.DOTALL)}
    games = [m.groups() for m in re.finditer(r'\b(GAME[A-Z0-9_]*)\s*\(\s*([0-9?]+)\s*,\s*([a-zA-Z0-9_]+)\s*,\s*([a-zA-Z0-9_]+)\s*,\s*([a-zA-Z0-9_]+)\s*,\s*([a-zA-Z0-9_]+)\s*,\s*([a-zA-Z0-9_]+)\s*,', combined)]
    inits = set(re.findall(r'\bDRIVER_INIT\s*\(\s*([a-zA-Z0-9_]+)\s*\)', combined)) | {"neogeo"}

    errors = []
    for macro, year, name, parent, machine, inp, init in games:
        if name == "neogeo":
            continue
        if name not in rom_blocks:
            errors.append(f"[MISSING ROM_START] {name}")
            continue
        if parent not in ("neogeo", "0") and parent not in rom_blocks:
            errors.append(f"[MISSING PARENT] {name} -> {parent}")
        if init not in inits:
            errors.append(f"[MISSING INIT] {name} -> {init}")
        blk = rom_blocks[name]
        cur_reg, cur_cap = None, 0
        for line in blk.splitlines():
            line = line.strip()
            rm = re.match(r'ROM_REGION(?:16_BE|16_LE|32_BE|32_LE)?\s*\(\s*(0x[0-9a-fA-F]+|\d+)\s*,\s*([A-Z0-9_]+)', line)
            if rm:
                cur_cap = int(rm.group(1), 0)
                cur_reg = rm.group(2)
                continue
            if line.startswith(("NEO_SFIX_", "NEO_BIOS_", "NO_DELTAT_REGION")):
                cur_reg, cur_cap = None, 0
                continue
            lm = re.match(r'(ROM_LOAD[A-Z0-9_]*)\s*\(\s*"([^"]+)"\s*,\s*(0x[0-9a-fA-F]+|\d+)\s*,\s*(0x[0-9a-fA-F]+|\d+)', line)
            if lm and cur_reg and cur_cap > 0:
                _, fname, off_s, len_s = lm.groups()
                off, length = int(off_s, 0), int(len_s, 0)
                if off + length > cur_cap:
                    errors.append(f"[REGION OVERFLOW] {name} ({cur_reg}): {fname} 0x{off:x}+0x{length:x} > 0x{cur_cap:x}")

    print(f"Audit: {len(games)} GAME entries, {len(rom_blocks)} ROM_START blocks, {len(errors)} errors.")
    for e in errors:
        print("  ERROR:", e)
    return len(errors)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--audit-only", action="store_true", help="Run static integrity audit on existing C++/.inc tables")
    ap.add_argument("--tag", default="mame0289", help="Target MAME git tag (e.g., mame0289, mame0295)")
    args = ap.parse_args()

    src_dir = Path(__file__).resolve().parent.parent / "NeoDsConvert"
    if args.audit_only:
        sys.exit(1 if audit_drivers(src_dir) else 0)

    ver_digits = re.sub(r'\D', '', args.tag) or "289"
    suffix = f"_m{ver_digits}"
    print(f"Syncing against MAME tag '{args.tag}' (fallback suffix '{suffix}')...")

    try:
        neogeo_cpp = fetch_text(f"https://{SUB}.{HOST}/{REPO}/{args.tag}/src/mame/neogeo/neogeo.cpp")
    except Exception:
        neogeo_cpp = fetch_text(f"https://{SUB}.{HOST}/{REPO}/{args.tag}/src/mame/drivers/neogeo.cpp")
    neogeo_xml = fetch_text(f"https://{SUB}.{HOST}/{REPO}/{args.tag}/hash/neogeo.xml")

    existing_text = "\n".join((src_dir / f).read_text() for f in ("neodrvr.cpp", "neodrvr_modern.inc", "neodrvr_xml.inc") if (src_dir / f).exists())
    existing_sets = set(re.findall(r'\bGAME[A-Z0-9_]*\s*\(\s*\d+\s*,\s*([a-zA-Z0-9_]+)\s*,', existing_text))

    root = ET.fromstring(neogeo_xml)
    region_map = {
        "maincpu": ("NEOGEO_REGION_MAIN_CPU_CARTRIDGE", True),
        "audiocpu": ("NEOGEO_REGION_AUDIO_CPU_CARTRIDGE", False),
        "ymsnd": ("NEOGEO_REGION_AUDIO_DATA_1", False),
        "ymsnd:adpcma": ("NEOGEO_REGION_AUDIO_DATA_1", False),
        "ymsnd:adpcmb": ("NEOGEO_REGION_AUDIO_DATA_2", False),
        "fixed": ("NEOGEO_REGION_FIXED_LAYER_CARTRIDGE", False),
        "sprites": ("NEOGEO_REGION_SPRITES", True),
    }

    added_xml = []
    for sw in root.findall("software"):
        name = sw.attrib["name"]
        if name in existing_sets:
            continue
        cloneof = sw.attrib.get("cloneof", "neogeo")
        desc = sw.findtext("description", name).replace('"', "'")
        ym = re.search(r'\d{4}', sw.findtext("year", "2025"))
        year = ym.group(0) if ym else "2025"
        pub = sw.findtext("publisher", "Homebrew").replace('"', "'")
        part = sw.find("part")
        if part is None:
            continue
        lines = [f"ROM_START( {name} )"]
        for da in part.findall("dataarea"):
            dname, dsize = da.attrib["name"], da.attrib["size"]
            if dname not in region_map:
                continue
            neo_reg, is_16 = region_map[dname]
            lines.append(f"\tROM_REGION( {dsize}, {neo_reg}, 0 )")
            for rom in da.findall("rom"):
                rname = rom.attrib.get("name", "")
                if not rname:
                    continue
                roff, rsize = rom.attrib.get("offset", "0x0"), rom.attrib.get("size", "0x0")
                rcrc, rsha1 = rom.attrib.get("crc", "00000000"), rom.attrib.get("sha1", "0" * 40)
                lf = rom.attrib.get("loadflag", "")
                if lf == "load16_word_swap" or (is_16 and dname == "maincpu"):
                    macro = "ROM_LOAD16_WORD_SWAP"
                elif lf == "load16_byte" or (is_16 and dname == "sprites"):
                    macro = "ROM_LOAD16_BYTE"
                else:
                    macro = "ROM_LOAD"
                lines.append(f'\t{macro}( "{rname}", {roff}, {rsize}, CRC({rcrc}) SHA1({rsha1}) )')
        lines.append("ROM_END\n")
        lines.append(f'GAME( {year}, {name}, {cloneof}, neogeo, neogeo, neogeo, ROT0, "{pub}", "{desc}", 0 )\n')
        added_xml.append("\n".join(lines))

    if added_xml:
        xml_inc = src_dir / "neodrvr_xml.inc"
        xml_inc.write_text(xml_inc.read_text().rstrip() + "\n\n" + "\n".join(added_xml))
        print(f"Appended {len(added_xml)} new neogeo.xml entries from {args.tag}.")
    else:
        print(f"No new neogeo.xml entries needed for {args.tag}.")

    sys.exit(1 if audit_drivers(src_dir) else 0)

if __name__ == "__main__":
    main()
