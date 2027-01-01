"""Desktop tests. python tests/run.py [folder]: also saves the screens there as PPM."""
from pathlib import Path
import os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
root = Path(__file__).resolve().parent.parent
fw = root/"third_party"/"cfw"
bd = root/"third_party"/"bmw-diagnostics"
src = root/"src"
tests = root/"tests"
CASES = [
    ("test.c", [src, fw], [], []),
    ("test_scan.c", [src, bd], [bd/"proto.c"], []),
    ("test_event.c", [src, fw, bd], [bd/"proto.c"], ["-pthread"]),
    ("test_service.c", [src, bd], [bd/"proto.c"], []),
    ("test_worker.c", [src, fw, bd], [bd/"proto.c"], ["-pthread"]),
    ("test_e70.c", [src, fw, bd], [bd/"proto.c"], ["-pthread"]),
    ("test_lmv.c", [src, bd], [bd/"proto.c"], []),
    ("test_link.c", [src, fw, bd], [], []),
    ("test_filter.c", [src, bd], [bd/"proto.c"], ["-lws2_32"] if os.name=="nt" else []),
]
if os.name != "nt":
    CASES.append(("test_fullscreen.c", [src, fw, bd], [bd/"proto.c"], ["-pthread", "-ldl"]))
CASES.append(("test_screens.c", [src, fw, bd], [bd/"proto.c", "screens"], ["-pthread"]))
# LVGL for the screens, compiled for the PC only once.
sys.path.insert(0, str(root/"tools"))
from fetch_lvgl import prepare
dep, sources = prepare()
lv = ["-std=gnu99", "-O1", "-DLV_CONF_INCLUDE_SIMPLE", f"-I{fw}", f"-I{dep}"]
lvgl = root/"out"/"lvgl-pc.a"
if not lvgl.is_file():
    print("compiling LVGL for the PC", flush=True)
    folder = root/"out"/"lvgl-pc"
    folder.mkdir(parents=True, exist_ok=True)
    objects = [folder/f"{i}.o" for i in range(len(sources))]
    with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        list(pool.map(lambda x: subprocess.run(["gcc", *lv, "-w", "-c", str(x[0]), "-o", str(x[1])], check=True), zip(sources, objects)))
    subprocess.run(["ar", "rcs", "../lvgl-pc.tmp", *[o.name for o in objects]], cwd=folder, check=True)
    (root/"out"/"lvgl-pc.tmp").replace(lvgl)
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/"test.exe"
    for name, incs, extra, flags in CASES:
        args = []
        if "screens" in extra:
            extra = [e for e in extra if e != "screens"]
            obj = Path(tmp)/"draw.o"
            subprocess.run(["gcc", *lv, "-Wall", "-Wextra", "-Werror", f"-I{src}", "-c", str(tests/"screen_draw.c"), "-o", str(obj)], check=True)
            letters = Path(tmp)/"letters.o"
            subprocess.run(["gcc", *lv, "-Wall", "-Wextra", "-Werror", "-c", str(src/"letters.c"), "-o", str(letters)], check=True)
            extra += [obj, letters, lvgl]
            flags = [*flags, "-lm"]
            if len(sys.argv) > 1:
                Path(sys.argv[1]).mkdir(parents=True, exist_ok=True)
                args = [str(Path(sys.argv[1]).resolve())]
        cmd = ["gcc", "-Wall", "-Wextra", "-Werror", *[f"-I{i}" for i in incs],
               tests/name, *extra, *flags, "-o", exe]
        subprocess.run([str(c) for c in cmd], check=True)
        subprocess.run([str(exe), *args], cwd=tmp, check=True)
    # The real transport against a simulated car: the commands must reach it.
    driver = Path(tmp)/"wire.exe"
    cmd = ["gcc", "-std=gnu99", "-Wall", "-Wextra", "-Werror", f"-I{src}", f"-I{fw}", f"-I{bd}", tests/"wire_driver.c",
           bd/"proto.c", bd/"transport_moip.c", bd/"moip.c", "-o", driver, *(["-lws2_32"] if os.name == "nt" else [])]
    subprocess.run([str(c) for c in cmd], check=True)
    subprocess.run([sys.executable, str(tests/"test_wire.py"), str(driver)], check=True)
    print("all tests passed")
