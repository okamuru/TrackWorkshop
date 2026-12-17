"""Build and run the Windows x64 SWML development package in an isolated directory."""
from pathlib import Path
from prepare_host import w, prepare
from concurrent.futures import ThreadPoolExecutor
import os, argparse, subprocess, sys, shutil, tempfile, hashlib, zipfile
root=Path(__file__).resolve().parent
vendor=w/'vendor/quickjs-2026-06-04'
def run(*cmd,cwd=w,timeout=180):
    args=list(map(str,cmd))
    if args[0] in ('gcc','g++'):
        args=[a.replace(str(root),os.path.relpath(root,cwd)) for a in args]
    subprocess.run(args,cwd=cwd,check=True,timeout=timeout)
def build(reuse=False):
    if any('x86_64-w64-mingw32' not in subprocess.check_output([cc,'-dumpmachine'],text=True) for cc in ['gcc','g++']):
        raise RuntimeError('Requires MinGW-w64 x64')
    if not __debug__:raise RuntimeError('Run the host checks with Python assertions enabled')
    prepare()
    (root/'out').mkdir(exist_ok=True)
    out=Path(tempfile.mkdtemp(prefix='test-',dir=root/'out'))
    print(out,flush=True)
    mod=out/'mods/track_workshop'
    hub=mod/'content/data/components/tw_drive_hub.bin'
    hub.parent.mkdir(parents=True)
    for name in ('mod.ini','README.md','README.ja.md','settings.schema.json','settings.default.ini'):
        shutil.copyfile(root/'swml'/name,mod/name)
    shutil.copyfile(root/'swml/mod.xml',mod/'content/mod.xml')
    shutil.copyfile(root/'fixtures/named-v1.bin',hub)
    sig=','.join('0x%02x'%b for b in hashlib.sha256(hub.read_bytes()).digest())
    if sig not in (root/'swml/inventory.hpp').read_text(encoding='utf-8'):
        raise ValueError('Review the new inventory asset before changing the pinned SHA-256')
    shutil.copyfile(vendor/'LICENSE',mod/'QuickJS-LICENSE.txt')
    cache=w/'obj/host'
    cache.mkdir(exist_ok=True)
    objects=[]
    def compile_js(name):
        dest=cache/(name+'.o')
        if not reuse or not dest.exists():
            run('gcc','-O2','-D__USE_MINGW_ANSI_STDIO','-D_GNU_SOURCE','-DCONFIG_VERSION="2026-06-04"','-c',vendor/(name+'.c'),'-o',dest)
        return dest
    cflags=['-O2','-ffp-contract=off','-Iobj','-Iobj/direct','-Idirect','-Idirect/view','-Idirect/editor']
    flags=['g++','-std=c++17',*cflags,'-I../../swml/include','-Wall','-Wextra','-static','-s','-Wl,--no-insert-timestamp']
    lib=out/'libtw.a'
    def plugin():
        run('gcc',*cflags,'-D__USE_MINGW_ANSI_STDIO','-fno-strict-aliasing','-I../native/current','-I'+str(vendor),'-c','direct/workshop.c','-o',out/'workshop.o')
        run(*flags,'-shared','-Wl,--disable-auto-image-base,--dynamicbase','direct/editor/editor.cpp','../../swml/plugin.cpp',out/'workshop.o',*objects,'-lgdi32','-luser32','-lopengl32','-lcrypt32','-lcomctl32','-Wl,--out-implib,'+str(lib),'-o',mod/'TrackWorkshop.dll')
    with ThreadPoolExecutor(max_workers=4) as pool:
        objects=list(pool.map(compile_js,'quickjs libregexp libunicode dtoa cutils'.split()))
        a=pool.submit(plugin)
        b=pool.submit(run,*flags,'../../swml/test.cpp','-lopengl32','-lgdi32','-luser32','-o',out/'SwmlTest.exe')
        a.result()
        gpu=pool.submit(run,*flags,'../../swml/render_test.cpp',lib,'-lopengl32','-lgdi32','-luser32','-o',out/'RenderTest.exe')
        b.result()
        long_test=pool.submit(run,*flags,'../../swml/long_test.cpp',lib,'-o',out/'LongTest.exe')
        def host(name):
            run(*flags,'direct/editor/'+name+'.cpp',lib,'-o',out/(name+'.exe'))
        extra=pool.submit(run,*flags,'direct/editor/advanced.cpp',out/'workshop.o',*objects,'-o',out/'advanced.exe')
        list(pool.map(host,['integration','practice']))
        extra.result()
        gpu.result()
        long_test.result()
    for name in ['integration','practice']:
        work=out/name
        work.mkdir()
        shutil.copyfile(hub,work/'tw_drive_hub.bin')
        shutil.copyfile(mod/'TrackWorkshop.dll',work/'TrackWorkshop.dll')
        if name=='integration':
            shutil.copyfile(w.parent/'build/tw_drive_hub.bin',work/'peer.bin')
        shutil.copyfile(out/(name+'.exe'),work/'host.exe')
        run(work/'host.exe',cwd=work)
    run(out/'advanced.exe',cwd=out/'integration')
    run('node','anchor.mjs',root/'fixtures/drive-hub.xml',out/'integration/legacy-test.bin','--legacy-test',cwd=w.parent)
    run(out/'advanced.exe','--legacy-test',cwd=out/'integration')
    run(out/'SwmlTest.exe',cwd=work)
    for case in ('custom','duplicate','none','missing'):run(out/'SwmlTest.exe',case,cwd=work)
    run(out/'RenderTest.exe',cwd=work)
    run(out/'LongTest.exe',cwd=work)
    run(sys.executable,'-B','direct/editor/check_bins.py',out/'integration')
    run('node',root/'check_windows.mjs',out)
    archive=out/'track_workshop.zip'
    with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED) as z:
        for f in sorted(mod.rglob('*')):
            if f.is_file():
                info=zipfile.ZipInfo(f.relative_to(mod.parent).as_posix(),(2026,12,17,0,0,0))
                z.writestr(info,f.read_bytes(),compress_type=zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(archive) as z:
        expected={'track_workshop/'+f for f in ('mod.ini','README.md','README.ja.md','settings.schema.json','settings.default.ini','QuickJS-LICENSE.txt','TrackWorkshop.dll','content/mod.xml','content/data/components/tw_drive_hub.bin')}
        if z.testzip() or len(z.namelist())!=len(expected) or set(z.namelist())!=expected:raise RuntimeError('Invalid package')
    print('PASS',archive,hashlib.sha256(archive.read_bytes()).hexdigest())
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--reuse',action='store_true',help='reuse local QuickJS objects only')
    build(parser.parse_args().reuse)
