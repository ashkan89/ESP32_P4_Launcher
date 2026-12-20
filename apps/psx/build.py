#!/usr/bin/env python3
"""PlayStation app: PCSX ReARMed from midworld's pcsx-esp32 (RV32 dynamic recompiler, UNAI GPU)
+ psx_run.c, a small libretro frontend on the odroid layer.
    python apps/psx/build.py  -> build/apps/psx/psx.papp
core/ = https://github.com/midworld/pcsx-esp32 at dd84609 (GPL-3.0-or-later; its core/ is
notaz/pcsx_rearmed 8b6c163, GPL-2.0-or-later), components/pcsx only, see README.md."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "common", "odroid"))
from emubuild import build_emu  # noqa: E402

CORE = os.path.join(HERE, "core")
C = "core/"
LPC = C + "libpcsxcore/"
SRCS = ["../psx_run.c", "../psx_platform.c", "../psx_threads.c"] + [LPC + f for f in (
    "cdriso.c", "cdrom.c", "cdrom-async.c", "cheat.c", "database.c", "decode_xa.c", "mdec.c", "misc.c",
    "plugins.c", "ppf.c", "psxbios.c", "psxcommon.c", "psxcounters.c", "psxdma.c", "psxhw.c",
    "psxinterpreter.c", "psxmem.c", "psxevents.c", "r3000a.c", "sio.c", "gpu.c", "pad.c", "gte.c",
    "gte_nf.c", "gte_divider.c")] + [
    "spu/spu_core.c",
    C + "plugins/dfsound/dma.c", C + "plugins/dfsound/freeze.c", C + "plugins/dfsound/registers.c",
    C + "plugins/dfsound/spu.c", C + "plugins/dfsound/out.c", C + "plugins/dfsound/nullsnd.c",
    C + "plugins/gpulib/gpu.c", C + "plugins/gpulib/vout_pl.c", C + "plugins/gpulib/prim.c",
    C + "plugins/gpulib/gpu_async.c",
    C + "plugins/gpu_unai/gpulib_if.cpp",
    C + "frontend/cspace.c", C + "frontend/libretro.c", C + "frontend/main.c", C + "frontend/plugin.c",
    "unai/unai_sprite.c", "unai/unai_fill.c",
    C + "deps/libchdr/deps/miniz-3.1.2/miniz.c",
] + ["rv32rec/" + f for f in ("rv32rec.c", "rv32rec_gen.c", "rv32rec_decode.c", "rv32rec_rvc.c",
                              "rv32rec_gte.c")]

DEFS = ["HAVE_LIBRETRO", "HAVE_NO_LANGEXTRA", "NO_FRONTEND", "NO_DYLIB", "GPU_UNAI", "GPU_UNAI_NO_OLD",
        "USE_GPULIB=1", "GPULIB_USE_MMAP=1", "REARMED", "BUILTIN_GPU=unai", "USE_MINIZ", "P_HAVE_MMAP=0",
        "P_HAVE_POSIX_MEMALIGN=0", "DISABLE_MEM_LUTS=0", "PCSX_VRAM_STRIDE=1056", "NDEBUG",
        "RV32REC", "RV32REC_CODE_KB=" + os.environ.get("PSX_CODE_KB", "4096"),
        "GTE_CTC2_HOOK=rv32rec_gte_ctc2", "PCSX_CPU0_STACK_REGS", "USE_ASYNC_GPU", "PSX_PAPP"]

PER_FILE = {
    C + "deps/libchdr/deps/miniz-3.1.2/miniz.c": ["-DMINIZ_NO_STDIO", "-DMINIZ_NO_DEFLATE_APIS",
                                                  "-DMINIZ_NO_ARCHIVE_APIS"],
    C + "plugins/gpu_unai/gpulib_if.cpp": ["-DPCSX_UNAI_FAST_SPRITES", "-DPCSX_UNAI_FAST_FILL",
                                           "-I" + os.path.join(CORE, "unai")],
}

build_emu("psx", CORE, SRCS, dict(id="emu.psx", name="PlayStation", root="/sd/roms/psx",
                                  exts=".cue,.m3u,.pbp,.iso,.img,.bin,.mdf",
                                  save_dir="/sd/odroid/data/psx", run="psx_run", stack=96 * 1024),
          defines=DEFS, includes=[os.path.join(HERE, "compat"), C + "include", C + "frontend", C + "deps/libretro-common/include",
                                  C + "deps/libchdr/deps/miniz-3.1.2", "rv32rec", "unai", "."],
          opt="-O2", cxx=True, cflags=["-fomit-frame-pointer", "-include", os.path.join(HERE, "compat", "psx_regs.h")], per_file=PER_FILE)
