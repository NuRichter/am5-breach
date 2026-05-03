#!/usr/bin/env python3
"""parse binary probe blobs from am5-breach."""

import sys
import struct
import argparse
from pathlib import Path

MAGIC = 0x414D3542  # AM5B

PROBE_TYPES = {
    0x1: "CPUID",
    0x2: "MSR",
    0x4: "PCI",
    0x8: "SMU",
}


def parse_blob(data: bytes) -> list[dict]:
    if len(data) < 8:
        raise ValueError("blob too small")

    magic, count = struct.unpack_from("<II", data, 0)
    if magic != MAGIC:
        raise ValueError(f"bad magic: 0x{magic:08X}")

    entries = []
    off = 8
    for _ in range(count):
        if off + 16 > len(data):
            break
        addr, probe_type, payload_len = struct.unpack_from("<QII", data, off)
        off += 16
        payload = data[off : off + payload_len]
        off += payload_len
        entries.append({
            "addr":       addr,
            "probe_type": probe_type,
            "payload":    payload,
        })
    return entries


def type_str(t: int) -> str:
    parts = [name for bit, name in PROBE_TYPES.items() if t & bit]
    return "|".join(parts) if parts else f"0x{t:X}"


def print_entry(e: dict, verbose: bool = False) -> None:
    t = type_str(e["probe_type"])
    addr = e["addr"]
    pl = e["payload"]

    print(f"  [{t:10s}]  addr=0x{addr:016X}  payload={len(pl)}B", end="")
    if verbose and pl:
        hex_str = " ".join(f"{b:02x}" for b in pl[:32])
        ellipsis = "..." if len(pl) > 32 else ""
        print(f"\n             {hex_str}{ellipsis}", end="")
    print()


def summary(entries: list[dict]) -> None:
    from collections import Counter
    counts = Counter(type_str(e["probe_type"]) for e in entries)
    print(f"\n  total: {len(entries)} entries")
    for k, v in sorted(counts.items()):
        print(f"    {k:10s}: {v}")


def main() -> None:
    ap = argparse.ArgumentParser(description="am5-breach blob parser")
    ap.add_argument("blob", nargs="?", help="path to .bin file (or stdin)")
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--filter", choices=["CPUID", "MSR", "PCI", "SMU"])
    ap.add_argument("--summary-only", action="store_true")
    args = ap.parse_args()

    if args.blob:
        data = Path(args.blob).read_bytes()
    else:
        data = sys.stdin.buffer.read()

    entries = parse_blob(data)

    if args.filter:
        bit = {v: k for k, v in PROBE_TYPES.items()}[args.filter]
        entries = [e for e in entries if e["probe_type"] & bit]

    if args.summary_only:
        summary(entries)
        return

    print(f"\n  am5-breach blob -- {len(entries)} entries\n")
    for e in entries:
        print_entry(e, args.verbose)
    summary(entries)


if __name__ == "__main__":
    main()
