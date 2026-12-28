"""Desktop tests. python tests/run.py [folder]: also saves the screens there as PPM."""
from pathlib import Path
import os, subprocess, sys, tempfile
root = Path(__file__).resolve().parent.parent
cfw = next((d for d in (root.parent/"cic-plugin-framework", root.parent/"cic-plugin-framework-main") if d.is_dir()), None)
if not cfw: raise SystemExit("Put the cic-plugin-framework folder next to this one")
fw = cfw/"include"
bd = root/"third_party"/"bmw-diagnostics"
src = root/"src"
tests = root/"tests"
CASES = [
    ("test.c", [src, fw], [], []),
    ("test_scan.c", [src, bd], [bd/"proto.c"], []),
    ("test_event.c", [src, fw, bd], [bd/"proto.c"], ["-pthread"]),
    ("test_service.c", [src, bd], [bd/"proto.c"], []),
    ("test_worker.c", [src, fw, bd], [bd/"proto.c"], ["-pthread"]),
    ("test_lmv.c", [src, bd], [bd/"proto.c"], []),
]
if os.name != "nt":
    CASES.append(("test_fullscreen.c", [src, fw, bd], [bd/"proto.c"], ["-pthread"]))
# The screens need the PC graphics library of CFW: python tools/build_lvgl.py --host in its folder.
windows = os.name == "nt"
lib = cfw/"out/sdk/lib"/("windows" if windows else "linux")
lvgl = lib/("libcicfw-lvgl8.dll.a" if windows else "libcicfw-lvgl8.so.1")
if lvgl.is_file():
    CASES.append(("test_screens.c", [src, fw, bd], [bd/"proto.c", "screens"], ["-pthread"]))
else:
    print("screens not tested: run tools/build_lvgl.py --host in the CFW folder first")
env = os.environ.copy()
env["PATH"] = str(lib)+os.pathsep+env.get("PATH", "")
env["LD_LIBRARY_PATH"] = str(lib)
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/"test.exe"
    for name, incs, extra, flags in CASES:
        args = []
        if "screens" in extra:
            extra = [e for e in extra if e != "screens"]
            sdk = cfw/"out/sdk/include"
            obj = Path(tmp)/"draw.o"
            subprocess.run(["gcc", "-std=gnu99", "-Wall", "-Wextra", "-Werror", "-DLV_CONF_INCLUDE_SIMPLE", f"-I{sdk}", f"-I{sdk/'lvgl'}",
                            f"-I{src}", "-c", str(tests/"screen_draw.c"), "-o", str(obj)], check=True)
            extra += [obj, lvgl]
            flags = [*flags, *([] if windows else ["-lm"])]
            if len(sys.argv) > 1:
                Path(sys.argv[1]).mkdir(parents=True, exist_ok=True)
                args = [str(Path(sys.argv[1]).resolve())]
        cmd = ["gcc", "-Wall", "-Wextra", "-Werror", *[f"-I{i}" for i in incs],
               tests/name, *extra, *flags, "-o", exe]
        subprocess.run([str(c) for c in cmd], check=True)
        subprocess.run([str(exe), *args], cwd=tmp, check=True, env=env)
    print("all tests passed")
