"""Builds out/xdrive-diagnosis-<version>.zip. python build.py [CFW-x.y.z-usb.zip]: also one USB package with both."""
import hashlib, os, re, sys, zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
root=Path(__file__).resolve().parent
os.chdir(root)
cfw=next((d for d in (root.parent/"cic-plugin-framework",root.parent/"cic-plugin-framework-main") if d.is_dir()),None)
if not cfw: raise SystemExit("Put the cic-plugin-framework folder next to this one")
gfx=cfw/"out/build/libcicfw-gfx.so"
if not gfx.is_file() or not (cfw/"out/sdk/include").is_dir():
    raise SystemExit(f"Build CFW first: run python tools/build.py in {cfw}")
bundle=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else None
if bundle and not bundle.is_file(): raise SystemExit(f"Not found: {bundle}")
sys.path.insert(0,str(cfw/"tools"))
from build import Tool
from fetch_lvgl import prepare
version=re.search(r"^version=(\S+)",(root/"plugin.ini").read_text(encoding="utf-8"),re.M).group(1)
if f"xDrive Diagnosis {version} " not in (root/"src/module.c").read_text(encoding="utf-8"):
    raise SystemExit("The version in plugin.ini and the one in src/module.c differ")
tool=Tool()
out=root/"out"
(out/"lv").mkdir(parents=True,exist_ok=True)
so=out/"xdrive.so"
cc=["-m4","-ml"]
bd=root/"third_party/bmw-diagnostics"
fw=cfw/"include"
objs=[]
print("module",flush=True)
for src in [root/"src/module.c",bd/"proto.c",bd/"transport_moip.c",bd/"moip.c"]:
    obj=out/(src.stem+".o")
    tool.run("ntosh-gcc-3.3.5",[*cc,"-D_QNX_SOURCE","-DXD_FULLSCREEN","-std=gnu99","-Wall","-Werror","-Os","-fPIC",f"-I{root/'src'}",f"-I{fw}",f"-I{bd}","-c",src,"-o",obj])
    objs.append(obj)
tool.run("ntosh-gcc-3.3.5",[*cc,*objs,"-shared","-Wl,-z,defs","-lsocket","-o",so])
# Full-screen renderer, with LVGL inside. LVGL does not change: its objects are kept for the next build.
dep,lvsrc=prepare()
sdk=cfw/"out/sdk/include"
flags=[*cc,"-D_QNX_SOURCE","-std=gnu99","-Os","-DLV_CONF_INCLUDE_SIMPLE",f"-I{sdk}",f"-I{fw}",f"-I{dep}",f"-I{root/'src'}"]
key=hashlib.sha256(b"".join(p.read_bytes() for p in sorted(sdk.rglob("*.h")))+repr(flags).encode()).digest()
robj,todo=[],[]
for i,src in enumerate(lvsrc):
    obj=out/"lv"/f"{i}_{hashlib.sha256(key+src.read_bytes()).hexdigest()[:8]}.o"
    if not obj.is_file(): todo.append((src,obj))
    robj.append(obj)
def compile_lvgl(job):
    src,obj=job
    part=obj.with_suffix(".part.o") # an interrupted build leaves no half object
    tool.run("ntosh-gcc-3.3.5",[*flags,"-c",src,"-o",part])
    part.replace(obj)
print(f"graphics: {len(todo)} of {len(robj)} files to compile",flush=True)
with ThreadPoolExecutor(max(4,os.cpu_count() or 4)) as pool:
    for n,_ in enumerate(pool.map(compile_lvgl,todo),1):
        if n%40==0: print(f"  {n}/{len(todo)}",flush=True)
robj.append(out/"renderer.o")
tool.run("ntosh-gcc-3.3.5",[*flags,"-Wall","-c",root/"src/renderer.c","-o",robj[-1]])
renderer=out/"renderer"
# The tools of CFW run in its folder. Short relative paths: Windows limits the length of a command.
tool.run("ntosh-gcc-3.3.5",[*cc,*[os.path.relpath(o,os.path.realpath(cfw)).replace(os.sep,"/") for o in robj],gfx,"-Wl,-rpath,/mnt/hbdebug/cicfw","-Wl,--allow-shlib-undefined","-lsocket","-lm","-o",renderer])
tool.run("ntosh-strip",[renderer])
for path,kind in ((so,3),(renderer,2)):
    data=path.read_bytes()
    assert data[:6]==b"\x7fELF\x01\x01" and data[16:20]==bytes([kind,0,42,0]),f"{path.name} is not SH4"
package=out/f"xdrive-diagnosis-{version}.zip"
with zipfile.ZipFile(package,"w",zipfile.ZIP_DEFLATED) as z:
    z.write(so,"plugins/cic-xdrive/xdrive.so")
    info=zipfile.ZipInfo("plugins/cic-xdrive/renderer")
    info.external_attr=0o100755<<16
    info.compress_type=zipfile.ZIP_DEFLATED
    z.writestr(info,renderer.read_bytes())
    for name in ("plugin.ini","LICENSE.md","NOTICE.md"): z.write(name,"plugins/cic-xdrive/"+name)
print("Package:",package)
if bundle:
    both=out/bundle.name.replace("-usb.zip",f"-xDrive-{version}-usb.zip")
    with zipfile.ZipFile(bundle) as a, zipfile.ZipFile(package) as b, zipfile.ZipFile(both,"w") as z:
        for src in (a,b):
            for i in src.infolist():
                info=zipfile.ZipInfo(i.filename,i.date_time)
                info.compress_type=zipfile.ZIP_DEFLATED
                info.external_attr=i.external_attr
                z.writestr(info,src.read(i))
    print("USB package:",both)
