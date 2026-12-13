#!/usr/bin/env python3
"""Makes the physics kernels ready for a graphics chip.

kernels.py translate <folder of loom-import-cxx>
    writes the .loom text of every kernel beside its .cxx
kernels.py compile <loom-compile> <folder> <chip>...
    writes NAME.CHIP.hsaco into the folder for gfx1151 and gfx1201, and
    NAME.CHIP.metallib for apple10, the M5
"""

import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PROJECTS = Path(__file__).resolve().parents[2] / "projects"
KERNELS = PROJECTS / "VWPhysics" / "kernels"
sys.path.append(str(PROJECTS.parent / "cmake" / "loom"))

from compile_kernel import library_in  # noqa: E402


def run(command):
    done = subprocess.run([str(word) for word in command], capture_output=True, text=True)
    return "" if done.returncode == 0 else " ".join(map(str, command)) + "\n" + done.stderr


def translate(tools):
    def one(source):
        return run([Path(tools) / "loom-import-cxx", source, f"--root={source.stem}",
                    f"--isystem={KERNELS / 'StandIns'}",
                    f"--I={PROJECTS / 'VWPhysics' / 'include'}",
                    f"--I={PROJECTS / 'VWShared' / 'include'}",
                    f"--output={source.with_suffix('.loom')}"])
    return one, sorted(KERNELS.glob("*/*.cxx"))


def compile_all(compiler, folder, *chips):
    Path(folder).mkdir(parents=True, exist_ok=True)

    def one(job):
        kernel, chip = job
        is_apple = chip.startswith("apple")
        kind, made = ("metal", "metallib") if is_apple else ("amdgpu", "hsaco")
        output = Path(folder) / f"{kernel.stem}.{chip}.{made}"
        error = run([compiler, kernel, f"--root=@{kernel.stem}",
                     f"--format={'metallib' if is_apple else 'amdgpu-hsaco'}",
                     f"--target={kind}:{chip}", f"--output={output}"])
        if is_apple and not error:
            output.write_bytes(library_in(output.read_bytes()))
        return error
    return one, [(kernel, chip) for kernel in sorted(KERNELS.glob("*/*.loom")) for chip in chips]


def main():
    actions = {"translate": translate, "compile": compile_all}
    if len(sys.argv) < 3 or sys.argv[1] not in actions:
        raise SystemExit(__doc__)
    one, jobs = actions[sys.argv[1]](*sys.argv[2:])
    with ThreadPoolExecutor() as pool:
        errors = [text for text in pool.map(one, jobs) if text]
    print("\n".join(errors) if errors else f"{len(jobs)} made")
    return 1 if errors or not jobs else 0


if __name__ == "__main__":
    sys.exit(main())
