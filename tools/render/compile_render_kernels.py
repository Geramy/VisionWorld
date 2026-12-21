#!/usr/bin/env python3
"""Compiles Loom 3D world renderer kernels (software + Apple Metal HW RT + AMD RDNA HW RT).

Usage:
  compile_render_kernels.py <loom-compile> <out_dir> [apple10|gfx1151|gfx1201|all]
"""

from __future__ import annotations

import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TRACE_DIR = ROOT / "projects" / "VWLoomRender" / "kernels" / "Trace"
sys.path.append(str(ROOT / "cmake" / "loom"))
from compile_kernel import library_in  # noqa: E402

SW_KERNELS = [
    "LoomWorldTrace",
    "LoomWorldTraceHilly",
    "LoomFindEdges",
    "LoomEdge2Prim",
    "LoomEdgeResolve",
    "LoomEdgeResolveQ",
    "LoomShadowDepth",
    "LoomPreZ",
    "LoomPreZHilly",
    "LoomBakeClouds",
]

METAL_RT_KERNELS = [
    "LoomPreZRt",
    "LoomPreZHillyRt",
    "LoomEdgeResolveRt",
    "LoomShadowDepthRt",
    "LoomTraceFullRt",
    "LoomEdgeAaRt",
]

AMD_RT_KERNELS = [
    "LoomPreZAmdRt",
    "LoomPreZHillyAmdRt",
    "LoomEdgeResolveAmdRt",
    "LoomShadowDepthAmdRt",
]

AMD_TARGET_CONFIG = {
    "gfx1151": ("amdgpu.rdna3_5.core", "ds_bvh_stack_rtn_b32"),
    "gfx1201": ("amdgpu.rdna4.core", "ds_bvh_stack_push4_pop1_rtn_b32"),
}


def compile_one(compiler: str, src: Path, root_sym: str, target: str, out_path: Path) -> str:
    is_apple = target.startswith("apple")
    fmt = "metallib" if is_apple else "amdgpu-hsaco"
    fam = "metal" if is_apple else "amdgpu"
    with tempfile.NamedTemporaryFile(suffix=".art", delete=False) as tf:
        art = Path(tf.name)
    try:
        res = subprocess.run(
            [compiler, str(src), f"--root=@{root_sym}", f"--format={fmt}", f"--target={fam}:{target}", f"--output={art}"],
            capture_output=True,
            text=True,
        )
        if res.returncode != 0:
            return f"FAIL {root_sym} ({target}):\n{res.stderr}"
        data = art.read_bytes()
        out_path.write_bytes(library_in(data) if is_apple else data)
        return ""
    finally:
        art.unlink(missing_ok=True)


def main() -> int:
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    compiler = sys.argv[1]
    out_dir = Path(sys.argv[2])
    out_dir.mkdir(parents=True, exist_ok=True)
    req = sys.argv[3:] if len(sys.argv) > 3 else ["apple10", "gfx1151", "gfx1201"]
    if "all" in req:
        req = ["apple10", "gfx1151", "gfx1201"]

    base_src = (TRACE_DIR / "LoomWorldTrace.loom").read_text()
    metal_rt_src = (TRACE_DIR / "LoomMetalRtEntries.loom").read_text()
    amd_rt_tmpl = (TRACE_DIR / "LoomAmdRtEntries.loom").read_text()

    with tempfile.TemporaryDirectory() as tmp:
        tdir = Path(tmp)
        sw_path = tdir / "sw.loom"
        sw_path.write_text(base_src)
        jobs: list[tuple[Path, str, str, Path]] = []

        for target in req:
            ext = "metallib" if target.startswith("apple") else "hsaco"
            for k in SW_KERNELS:
                jobs.append((sw_path, k, target, out_dir / f"{k}.{target}.{ext}"))
            if target.startswith("apple"):
                m_path = tdir / f"metal_rt_{target}.loom"
                m_path.write_text(base_src + "\n" + metal_rt_src.replace("metal.target<apple10>", f"metal.target<{target}>"))
                for k in METAL_RT_KERNELS:
                    jobs.append((m_path, k, target, out_dir / f"{k}.{target}.{ext}"))
            elif target in AMD_TARGET_CONFIG:
                core, stack_op = AMD_TARGET_CONFIG[target]
                a_src = (
                    amd_rt_tmpl.replace("__AMD_TARGET__", target)
                    .replace("__AMD_CORE__", core)
                    .replace("__AMD_STACK_OP__", stack_op)
                )
                a_path = tdir / f"amd_rt_{target}.loom"
                a_path.write_text(base_src + "\n" + a_src)
                for k in AMD_RT_KERNELS:
                    jobs.append((a_path, k, target, out_dir / f"{k}.{target}.{ext}"))

        with ThreadPoolExecutor() as pool:
            errors = [
                e for e in pool.map(lambda j: compile_one(compiler, j[0], j[1], j[2], j[3]), jobs) if e
            ]
        if errors:
            print("\n".join(errors), file=sys.stderr)
            return 1
        print(f"Compiled {len(jobs)} Loom render kernels into {out_dir}")
        return 0


if __name__ == "__main__":
    sys.exit(main())
