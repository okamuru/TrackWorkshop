"""Exercise the last completed x64 build in its isolated practice directory."""
from pathlib import Path
import argparse,hashlib,os,subprocess
root=Path(__file__).resolve().parent
w=root/'stormworks-live-tuner/windows'
parser=argparse.ArgumentParser()
parser.add_argument('seconds',type=int,nargs='?',default=360)
args=parser.parse_args()
if not 1<=args.seconds<=3600:parser.error('duration must be 1..3600')
out=max((root/'out').glob('test-*/track_workshop.zip'),key=lambda f:f.stat().st_mtime).parent
host=out/'practice'
if (host/'TrackWorkshop.dll').read_bytes()!=(out/'mods/track_workshop/TrackWorkshop.dll').read_bytes():
    raise RuntimeError('host DLL differs from package')
print('DLL SHA-256',hashlib.sha256((host/'TrackWorkshop.dll').read_bytes()).hexdigest(),flush=True)
subprocess.run(['g++','-std=c++17','-O2','-Iobj','-Iobj/direct','-Idirect','-Idirect/view','-Idirect/editor',
    '-static','../../swml/soak.cpp',os.path.relpath(out/'libtw.a',w),'-lpsapi','-o',os.path.relpath(host/'soak.exe',w)],cwd=w,check=True)
subprocess.run([str(host/'soak.exe'),str(args.seconds)],cwd=host,check=True,timeout=args.seconds+120)
