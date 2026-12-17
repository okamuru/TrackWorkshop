"""Rebuild the drive hub from a local game install and prepare the DLL inputs."""
from pathlib import Path
import sys, os, json, struct, hashlib, shutil, subprocess
root=Path(__file__).resolve().parent
w=root/'stormworks-live-tuner/windows'
def verified(src,dest,digest,header=False):
    data=src.read_bytes()
    if header:data=data.replace(b'\r\n',b'\n')
    if hashlib.sha256(data).hexdigest()!=digest:
        raise ValueError(f'Unexpected input {src}. Check versions in README.md.')
    dest.parent.mkdir(parents=True,exist_ok=True)
    dest.write_bytes(data)

def prepare():
    game=Path(os.environ.get('STORMWORKS_DIR',r'C:\Program Files (x86)\Steam\steamapps\common\Stormworks'))
    sdk=Path(os.environ.get('SWML_SDK',root.parent/'swml/sdk'))
    builder=root/'stormworks-track-builder/assets'
    for name,digest in HEADERS.items():
        verified(sdk/name,root/'swml/include'/name,digest,True)
    for dest,(name,digest) in MESHES.items():
        verified(game/'rom/meshes'/name,builder/dest,digest)
    src=w.parent/'native/current'
    sys.path.insert(0,str(src))
    from bundle import bundle,hub_upgrades
    out=w/'obj'
    (out/'direct').mkdir(parents=True,exist_ok=True)
    bundle(src,out/'track_bundle.h')
    pairs=hub_upgrades(src)
    rows=[f'{{u8R"TW({a})TW",u8R"TW({b})TW"}}' for a,b in pairs]
    (out/'direct/hub_compat.hpp').write_bytes(('static constexpr std::string_view hubSurfaces[][2]={'+','.join(rows)+'};').encode())
    hub=w.parent/'build/tw_drive_hub.bin'
    hub.parent.mkdir(exist_ok=True)
    subprocess.run(['node','anchor.mjs','../fixtures/drive-hub.xml',str(hub)],cwd=w.parent,check=True)
    data=hub.read_bytes()
    blob=struct.pack('<II',len(data)+5,1)+b'track\0'+data[4:-1]
    if hashlib.sha256(blob).hexdigest()!='6a66afdd36ecee6742c276eb04fc1be85693b66f26fc93f46d303b4c93d9cce9':
        raise ValueError('Unexpected Drive Hub data')
    (root/'fixtures/named-v1.bin').write_bytes(blob)

HEADERS={
    "swml_api.h": "eba18670c1a217d1322adb7884b33a739de63c0f2f58125d1ab57d15c9b7aa36",
    "swml_v2.h": "f8a304c8d326a4f606230c43d74fcaef8c9dcc5f3b8ad2f3cc21a95d2cb1caae",
    "swml_v3.h": "75d9fb8da194d534e79c5be65fc158c92dd8ba59262fea9e0e4e38b49f5b69f7",
    "swml_v4.h": "048758243b49d2b9ab23d9840d8aff159db0e1b3998e1c9b75de028fe2fab4ab"
}
MESHES={
    "stock_drive.mesh": [
        "component_tank_drive_wheel.mesh",
        "347483aafe200f17d851fdf3d28932f120379fb6e899fec59c2997dd7b0185fe"
    ],
    "stock_link.mesh": [
        "component_tank_track.mesh",
        "4ec32e75fc9d1d2c37ab11006bc4ea74898306f90c3a4254fb085ee0dca66d13"
    ],
    "stock_roller.mesh": [
        "component_tank_regular_wheel.mesh",
        "f0ef2d5d32f98ca7a651a99d257ea9dd473f0a239517304cdf39a1972c2a4218"
    ]
}
