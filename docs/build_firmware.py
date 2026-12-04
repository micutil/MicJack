#!/usr/bin/env python3
import json
import os
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SKETCH_DIR = os.path.join(ROOT, "micjack_m5")
DOCS_DIR = os.path.join(ROOT, "docs")
FW_DIR = os.path.join(DOCS_DIR, "firmware")
MANIFEST_DIR = os.path.join(DOCS_DIR, "manifests")

BOOT_APP0 = "/Users/micono/Library/Arduino15/packages/m5stack/hardware/esp32/2.0.9/tools/partitions/boot_app0.bin"
INC_FLAGS = f"-I{os.path.join(SKETCH_DIR, 'src')}"

BOARDS = [
    {"id": "m5stack_core", "board": "M5Stack Core", "chipFamily": "ESP32", "fqbn": "m5stack:esp32:core:PartitionScheme=huge_app", "flags": "", "boot_offset": 0x1000},
    {"id": "m5stack_core2", "board": "M5Stack Core2", "chipFamily": "ESP32", "fqbn": "m5stack:esp32:core2:PSRAM=disabled,PartitionScheme=huge_app", "flags": "-DIJ_BOARD_CORE2", "boot_offset": 0x1000},
    {"id": "m5stack_cores3", "board": "M5Stack CoreS3", "chipFamily": "ESP32-S3", "fqbn": "m5stack:esp32:cores3:CDCOnBoot=cdc,PartitionScheme=huge_app", "flags": "-DIJ_BOARD_CORES3", "boot_offset": 0x0},
    {"id": "m5stickc_plus", "board": "M5StickC Plus", "chipFamily": "ESP32", "fqbn": "m5stack:esp32:stickc_plus:PartitionScheme=huge_app", "flags": "", "boot_offset": 0x1000},
    {"id": "m5stickc_plus2", "board": "M5StickC Plus2", "chipFamily": "ESP32", "fqbn": "m5stack:esp32:stickc_plus2:PSRAM=disabled,PartitionScheme=huge_app", "flags": "-DIJ_BOARD_STICKC_PLUS2", "boot_offset": 0x1000},
    {"id": "m5stick_s3", "board": "M5StickS3", "chipFamily": "ESP32-S3", "fqbn": "m5stack:esp32:stamp_s3:CDCOnBoot=cdc,PartitionScheme=huge_app", "flags": "-DIJ_BOARD_STICK_S3", "boot_offset": 0x0},
    {"id": "m5atom", "board": "M5Atom Lite / Matrix", "chipFamily": "ESP32", "fqbn": "m5stack:esp32:atom:PartitionScheme=huge_app", "flags": "", "boot_offset": 0x1000},
    {"id": "m5atom_echo", "board": "M5Atom Echo", "chipFamily": "ESP32", "fqbn": "m5stack:esp32:atom:PartitionScheme=huge_app", "flags": "-DIJ_BOARD_ATOM_ECHO", "boot_offset": 0x1000},
    {"id": "m5atoms3", "board": "M5AtomS3", "chipFamily": "ESP32-S3", "fqbn": "m5stack:esp32:atoms3:CDCOnBoot=cdc,PartitionScheme=huge_app", "flags": "", "boot_offset": 0x0},
    {"id": "m5stamp_c3", "board": "M5Stamp C3", "chipFamily": "ESP32-C3", "fqbn": "m5stack:esp32:stamp_c3:CDCOnBoot=default,PartitionScheme=huge_app", "flags": "-DIJ_BOARD_STAMP_C3", "boot_offset": 0x0},
    {"id": "m5stamp_c3u", "board": "M5Stamp C3U", "chipFamily": "ESP32-C3", "fqbn": "m5stack:esp32:stamp_c3:CDCOnBoot=cdc,PartitionScheme=huge_app", "flags": "", "boot_offset": 0x0},
    {"id": "m5stamp_s3", "board": "M5Stamp S3 / S3A", "chipFamily": "ESP32-S3", "fqbn": "m5stack:esp32:stamp_s3:CDCOnBoot=cdc,PartitionScheme=huge_app", "flags": "", "boot_offset": 0x0},
    {"id": "m5stamp_pico", "board": "M5Stamp Pico", "chipFamily": "ESP32", "fqbn": "m5stack:esp32:stamp_pico:PartitionScheme=huge_app", "flags": "", "boot_offset": 0x1000},
    {"id": "m5cardputer", "board": "M5Cardputer", "chipFamily": "ESP32-S3", "fqbn": "m5stack:esp32:cardputer:CDCOnBoot=cdc,PartitionScheme=huge_app", "flags": "", "boot_offset": 0x0},
    {"id": "m5cardputer_adv", "board": "M5Cardputer-Adv", "chipFamily": "ESP32-S3", "fqbn": "m5stack:esp32:cardputer:CDCOnBoot=cdc,PartitionScheme=huge_app", "flags": "-DIJ_BOARD_CARDPUTER_ADV", "boot_offset": 0x0},
]


def merge_bins(parts, out_path):
    max_end = 0
    loaded = []
    for offset, path in parts:
        with open(path, "rb") as f:
            data = f.read()
        loaded.append((offset, data))
        if offset + len(data) > max_end:
            max_end = offset + len(data)
    buf = bytearray([0xFF] * max_end)
    for offset, data in loaded:
        buf[offset : offset + len(data)] = data
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "wb") as f:
        f.write(buf)
    return max_end


def main():
    os.makedirs(FW_DIR, exist_ok=True)
    os.makedirs(MANIFEST_DIR, exist_ok=True)
    force = "--force" in sys.argv[1:]
    filter_ids = set(a for a in sys.argv[1:] if not a.startswith("-"))

    for v in BOARDS:
        vid = v["id"]
        if filter_ids and vid not in filter_ids:
            continue
        merged_name = f"{vid}_merged.bin"
        merged_path = os.path.join(FW_DIR, merged_name)
        manifest_path = os.path.join(MANIFEST_DIR, f"{vid}.json")
        if not force and os.path.exists(merged_path) and os.path.exists(manifest_path):
            print(f"=== Skipping {vid} ===", flush=True)
            continue

        out_dir = os.path.join(SKETCH_DIR, "build", vid)
        extra_flags = f"{INC_FLAGS} {v['flags']}".strip()
        cmd = [
            "arduino-cli", "compile", "--fqbn", v["fqbn"], "--output-dir", out_dir,
            "--build-property", f"compiler.c.extra_flags={extra_flags}",
            "--build-property", f"compiler.cpp.extra_flags={extra_flags}",
            SKETCH_DIR,
        ]
        print(f"=== Building {vid} ({v['board']}) ===", flush=True)
        res = subprocess.run(cmd)
        if res.returncode != 0:
            print(f"FAILED: {vid}", file=sys.stderr)
            sys.exit(res.returncode)

        total_size = merge_bins([
            (v["boot_offset"], os.path.join(out_dir, "micjack_m5.ino.bootloader.bin")),
            (0x8000, os.path.join(out_dir, "micjack_m5.ino.partitions.bin")),
            (0xE000, BOOT_APP0),
            (0x10000, os.path.join(out_dir, "micjack_m5.ino.bin")),
        ], merged_path)
        print(f"  Merged -> {merged_path} ({total_size} bytes)", flush=True)

        manifest = {
            "name": f"MicJack 1.4 for {v['board']}",
            "version": "1.4.0",
            "new_install_prompt_erase": True,
            "builds": [{"chipFamily": v["chipFamily"], "parts": [{"path": f"../firmware/{merged_name}", "offset": 0}]}],
        }
        with open(manifest_path, "w", encoding="utf-8") as f:
            json.dump(manifest, f, indent=2, ensure_ascii=False)
        print(f"  Manifest -> {manifest_path}", flush=True)

    print("ALL DONE!", flush=True)


if __name__ == "__main__":
    main()
