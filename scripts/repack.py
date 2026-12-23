#!/usr/bin/env python3
"""Repack boot.img from the stock boot image.

Replaces the kernel, patches the stock dtb with the built dtc (pmsg-size 1MB),
and keeps the stock ramdisk and header values.
"""
import argparse
import gzip
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

MKBOOTIMG_REPO = "https://github.com/osm0sis/mkbootimg"
TOOLS_DIR = Path.home() / ".cache" / "bootimg-tools"
DTC = Path("out/scripts/dtc/dtc")
HEADER_KEYS = [
    ("base", "--base"),
    ("pagesize", "--pagesize"),
    ("kernel_offset", "--kernel_offset"),
    ("ramdisk_offset", "--ramdisk_offset"),
    ("second_offset", "--second_offset"),
    ("tags_offset", "--tags_offset"),
    ("dtb_offset", "--dtb_offset"),
    ("os_version", "--os_version"),
    ("os_patch_level", "--os_patch_level"),
    ("header_version", "--header_version"),
    ("hashtype", "--hashtype"),
]


def run(cmd, **kw):
    print("+", " ".join(map(str, cmd)), flush=True)
    return subprocess.run(cmd, check=True, **kw)


def ensure_tools():
    if shutil.which("mkbootimg") and shutil.which("unpackbootimg"):
        return shutil.which("unpackbootimg"), shutil.which("mkbootimg")

    TOOLS_DIR.mkdir(parents=True, exist_ok=True)
    src = TOOLS_DIR / "src"
    if not src.exists():
        run(["git", "clone", "--depth", "1", MKBOOTIMG_REPO, str(src)])

    lib_dir = src / "libmincrypt"
    lib = lib_dir / "libmincrypt.a"
    if not lib.exists():
        run(["make", "-C", str(lib_dir), "CFLAGS=-O2 -fPIC -Wno-error"])

    unpack = TOOLS_DIR / "unpackbootimg"
    mk = TOOLS_DIR / "mkbootimg"
    if not unpack.exists():
        run(["gcc", "-O2", "-Wno-error", "-o", str(unpack), str(src / "unpackbootimg.c")])
    if not mk.exists():
        run(["gcc", "-O2", "-Wno-error", "-o", str(mk), str(src / "mkbootimg.c"), str(lib)])
    return str(unpack), str(mk)


def patch_dtb(src, dst):
    """Decompile stock dtb, set pmsg-size to 1MB, recompile. False if dtc missing."""
    if not DTC.is_file():
        print("dtc hasil build tidak ada, pakai DTB stock")
        return False
    dts = dst.parent / (dst.name + ".dts")
    run([str(DTC), "-I", "dtb", "-O", "dts", "-o", str(dts), str(src)],
        stdout=subprocess.DEVNULL)
    text = dts.read_text()
    new, n = re.subn(r"pmsg-size = <[^>]*0x200000[^>]*>;", "pmsg-size = <0x100000>;", text)
    assert n == 1, f"pmsg-size ketemu {n} kali di DTB stock"
    text, m = re.subn(r"(ramoops@[0-9a-f]+ \{\n)", r"\1\t\t\tno-map;\n", text)
    assert m == 1, f"node ramoops ketemu {m} kali"
    dts.write_text(text)
    dts.write_text(new)
    run([str(DTC), "-I", "dts", "-O", "dtb", "-o", str(dst), str(dts)],
        stdout=subprocess.DEVNULL)
    print("DTB diubah: pmsg-size 1MB")
    return True


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock", default="stock/boot_stock.img")
    ap.add_argument("--image", default="out/arch/arm64/boot/Image")
    ap.add_argument("--dtbo", default="out/arch/arm64/boot/dtbo.img")
    ap.add_argument("--log", default="build.log")
    ap.add_argument("--out", default="package")
    args = ap.parse_args()

    stock = Path(args.stock)
    image = Path(args.image)
    dtbo = Path(args.dtbo)
    log = Path(args.log)
    for p in (stock, image, dtbo, log):
        if not p.is_file():
            sys.exit(f"missing file: {p}")

    unpack_bin, mk_bin = ensure_tools()

    work = Path(tempfile.mkdtemp(prefix="repack-"))
    (work / "unpacked").mkdir()
    run([unpack_bin, "-i", str(stock), "-o", str(work / "unpacked")],
        stdout=subprocess.DEVNULL)
    prefix = work / "unpacked" / stock.name

    def val(name):
        return Path(f"{prefix}-{name}").read_text().strip()

    new_kernel = work / "kernel.new"
    with open(f"{prefix}-kernel", "rb") as f:
        stock_is_gzip = f.read(2) == b"\x1f\x8b"
    if stock_is_gzip:
        print("stock kernel is gzip, compressing new Image")
        with open(image, "rb") as src, gzip.open(new_kernel, "wb", compresslevel=9) as dst:
            shutil.copyfileobj(src, dst)
    else:
        print("stock kernel is raw, using Image as-is")
        shutil.copyfile(image, new_kernel)

    cmd = [mk_bin, "--kernel", str(new_kernel),
           "--ramdisk", f"{prefix}-ramdisk",
           "--cmdline", val("cmdline")]

    dtb_src = Path(f"{prefix}-dtb")
    if dtb_src.is_file():
        dtb_new = work / "dtb.new"
        if patch_dtb(dtb_src, dtb_new):
            cmd += ["--dtb", str(dtb_new)]
        else:
            cmd += ["--dtb", str(dtb_src)]

    second = Path(f"{prefix}-second")
    if second.is_file() and second.stat().st_size > 0:
        cmd += ["--second", str(second)]
    for name, flag in HEADER_KEYS:
        if Path(f"{prefix}-{name}").is_file():
            cmd += [flag, val(name)]

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    boot = out / "boot.img"
    run(cmd + ["-o", str(boot)])

    # verify: stock ramdisk must come back unchanged (dtb is intentionally patched)
    check = work / "check"
    check.mkdir()
    run([unpack_bin, "-i", str(boot), "-o", str(check)], stdout=subprocess.DEVNULL)
    a = Path(f"{prefix}-ramdisk")
    b = check / boot.name.join(["", "-ramdisk"]) if False else check / (boot.name + "-ramdisk")
    if a.read_bytes() != b.read_bytes():
        sys.exit("verify failed: ramdisk differs from stock")
    print("verify ok: ramdisk identical to stock")

    shutil.copyfile(dtbo, out / "dtbo.img")
    shutil.copyfile(log, out / "build.log")
    shutil.rmtree(work, ignore_errors=True)
    print(f"done: {out}/boot.img, dtbo.img, build.log")


if __name__ == "__main__":
    main()
