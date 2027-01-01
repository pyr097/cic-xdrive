"""Builds out/xDrive-<version>.zip. python build.py [CFW-x.y.z-usb.zip]: also one USB package with both.
Needs QNX 6.3 (QNX_HOST/QNX_TARGET, default C:/QNX630). The CFW source is not needed."""
import hashlib, os, re, subprocess, sys, time, zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
root=Path(__file__).resolve().parent
os.chdir(root)
sys.path.insert(0,str(root/"tools"))
from fetch_lvgl import prepare
bundle=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else None
if bundle and not bundle.is_file(): raise SystemExit(f"Not found: {bundle}")
host=Path(os.environ.get("QNX_HOST","C:/QNX630/host/win32/x86"))
target=Path(os.environ.get("QNX_TARGET","C:/QNX630/target/qnx6"))
bin=host/"usr/bin"
exe=".exe" if os.name=="nt" else ""
if not (bin/("ntosh-gcc-3.3.5"+exe)).is_file():
    raise SystemExit(f"QNX SH4 compiler not found in {bin} (set QNX_HOST and QNX_TARGET)")
env=dict(os.environ,QNX_HOST=str(host),QNX_TARGET=str(target),PATH=str(bin)+os.pathsep+os.environ.get("PATH",""))
def run(tool,args):
    """Paths inside this folder go relative: Windows limits the length of a command."""
    args=[str(a).replace(str(root)+os.sep,"").replace(root.as_posix()+"/","") for a in args]
    cmd=[str(bin/(tool+exe)),*(a.replace(os.sep,"/") if a.startswith(("src","out","third_party")) else a for a in args)]
    for _ in range(10): # the cygwin toolchain sometimes fails to fork
        r=subprocess.run(cmd,cwd=root,env=env,capture_output=True,text=True)
        if r.returncode==0: return
        if not any(k in r.stderr for k in ("fork","heap allocated","died","No such file or directory")): break
        time.sleep(0.3)
    raise SystemExit(f"FAILED: {tool} {' '.join(args)[:400]}\n{r.stdout}{r.stderr}")
version=re.search(r"^version=(\S+)",(root/"plugin.ini").read_text(encoding="utf-8"),re.M).group(1)
if f'#define VERSION "{version}"' not in (root/"src/module.c").read_text(encoding="utf-8"):
    raise SystemExit("The version in plugin.ini and the one in src/module.c differ")
out=root/"out"
(out/"lv").mkdir(parents=True,exist_ok=True)
so=out/"xdrive.so"
cc=["-m4","-ml"]
bd=root/"third_party/bmw-diagnostics"
fw=root/"third_party/cfw"
objs=[]
print("module",flush=True)
for src in [root/"src/module.c",bd/"proto.c",bd/"transport_moip.c",bd/"moip.c",root/"src/link.c",fw/"diag/client.c"]:
    obj=out/(src.stem+".o")
    run("ntosh-gcc-3.3.5",[*cc,"-D_QNX_SOURCE","-DXD_FULLSCREEN","-std=gnu99","-Wall",*([] if src.name=="client.c" else ["-Werror"]),"-Os","-fPIC",f"-I{root/'src'}",f"-I{fw}",f"-I{bd}","-c",src,"-o",obj])
    objs.append(obj)
run("ntosh-gcc-3.3.5",[*cc,*objs,"-shared","-Wl,-z,defs","-lsocket","-o",so])
# Full-screen renderer, with LVGL inside. LVGL does not change: its objects are kept for the next build.
dep,lvsrc=prepare()
flags=[*cc,"-D_QNX_SOURCE","-std=gnu99","-Os","-DLV_CONF_INCLUDE_SIMPLE",f"-I{fw}",f"-I{dep}",f"-I{root/'src'}"]
key=hashlib.sha256((fw/"lv_conf.h").read_bytes()+(root/"tools/lvgl.lock.json").read_bytes()+repr(flags).encode()).digest()
robj,todo=[],[]
for i,src in enumerate(lvsrc):
    obj=out/"lv"/f"{i}_{hashlib.sha256(key+src.read_bytes()).hexdigest()[:8]}.o"
    if not obj.is_file(): todo.append((src,obj))
    robj.append(obj)
def compile_lvgl(job):
    src,obj=job
    part=obj.with_suffix(".part.o") # an interrupted build leaves no half object
    run("ntosh-gcc-3.3.5",[*flags,"-c",src,"-o",part])
    part.replace(obj)
print(f"graphics: {len(todo)} of {len(robj)} files to compile",flush=True)
with ThreadPoolExecutor(max(4,os.cpu_count() or 4)) as pool:
    for n,_ in enumerate(pool.map(compile_lvgl,todo),1):
        if n%40==0: print(f"  {n}/{len(todo)}",flush=True)
for name in ("renderer","letters"):
    robj.append(out/(name+".o"))
    run("ntosh-gcc-3.3.5",[*flags,"-Wall","-c",root/f"src/{name}.c","-o",robj[-1]])
renderer=out/"renderer"
# The CIC has the real libcicfw-gfx.so, installed by CFW. This one only tells the linker that it exists.
gfx=out/"libcicfw-gfx.so"
(out/"gfx.s").write_text(".text\n.align 2\n.global cicfw_gfx_query\n.type cicfw_gfx_query,@function\ncicfw_gfx_query:\n .long 0\n")
run("ntosh-as",["-little","-o",out/"gfx.o",out/"gfx.s"])
run("ntosh-ld",["-EL","-shared","-soname",gfx.name,"-o",gfx,out/"gfx.o"])
run("ntosh-gcc-3.3.5",[*cc,*robj,gfx,"-Wl,-rpath,/mnt/hbdebug/cicfw","-Wl,--allow-shlib-undefined","-lsocket","-lm","-o",renderer])
run("ntosh-strip",[renderer])
for path,kind in ((so,3),(renderer,2)):
    data=path.read_bytes()
    assert data[:6]==b"\x7fELF\x01\x01" and data[16:20]==bytes([kind,0,42,0]),f"{path.name} is not SH4"
package=out/f"xDrive-{version}.zip"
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
