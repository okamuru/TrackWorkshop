from pathlib import Path
import sys,struct,hashlib,subprocess
sys.path.insert(0,str(Path(__file__).resolve().parents[3]))
from validation import validate_bin
from xml.etree import ElementTree as ET
root=Path(sys.argv[1])
def normalize(b):
 assert struct.unpack_from('<I',b)[0]==len(b)-4
 if b[4:8]==struct.pack('<I',1):
  end=b.index(bytes(1),8)
  assert end>8 and b[end+1:end+2]==b'<'
  payload=b[end+1:]+bytes(1)
  return b[4:end+1],struct.pack('<I',len(payload))+payload
 return b'',b
def unpack(b):
 _,b=normalize(b)
 xml,names=validate_bin(b)
 i=b.index(b'\0',4)+3
 files={}
 for _ in names:
  k=b.index(b'\0',i);size=struct.unpack_from('<I',b,k+1)[0]
  name=b[i:k].decode()
  assert name in names and Path(name).name==name
  files[name]=b[k+5:k+5+size]
  i=k+5+size
 return xml,files
base,source=unpack((root/'tw_drive_hub.bin').read_bytes())
for side in ['left','right']:
 b=(root/(side+'.bin')).read_bytes()
 original=root/('peer.bin' if side=='right' and (root/'peer.bin').exists() else 'tw_drive_hub.bin')
 assert normalize(b)[0]==normalize(original.read_bytes())[0]
 xml,parts=unpack(b)
 assert xml==base
 assert all(parts[k]==v for k,v in source.items() if k not in ['track.lua','editor_preview.mesh','stock_drive.mesh','stock_link.mesh','stock_roller.mesh','workshop-design.json'])
 lua=parts['track.lua'].decode()
 subprocess.run(['luac','-p','-'],check=True,input=lua.encode())
 assert ('-- TW-side right' in lua)==(side=='right')
 if b'local TRACK_MAX_RPS,TRACK_VOLUME=60,0' in source['track.lua']:
  assert 'component.sfxPlayLoop' in lua and 'local TRACK_MAX_RPS,TRACK_VOLUME=60,0' in lua
  assert parts['track_rattle.ogg'].startswith(b'OggS') and len(parts['track_rattle.ogg'])>10000
 else:
  assert 'component.sfx' not in lua and 'local TRACK_MAX_RPS=60' in lua
 assert 'local N=8\n' in lua and 'local hubPending=false' in lua
 assert 'then mass=450 end' in lua and 'local ROTOR_MASS=124' in lua
 assert 'offsetX='+('-1.25' if side=='left' else '1.25') in lua
 nodes=ET.fromstring(xml).find('logic_nodes')
 assert [n.get('label') for n in nodes]==['Variable Brake','Supported Mass','Brake','Disable Physics','Speed','Ground Contact','Diagnostics','Drive Axle Power','Suspension Control']
 dest=root/side;dest.mkdir(exist_ok=True)
 (dest/'track.xml').write_text(xml)
 for name,v in parts.items():(dest/name).write_bytes(v)
 (dest/'order.txt').write_text(' '.join(parts))
 print('PASS',side,hashlib.sha256(b).hexdigest(),'9 nodes, Lua, side, 450 kg, rotor 124, frame and audio')
 official=dest/'track.bin'
 if official.is_file():
  c=official.read_bytes();sdk,sdk_assets=unpack(c)
  assert sdk==xml and sdk_assets==parts and normalize(c)[1]==normalize(b)[1]
  if normalize(c)[0]==normalize(b)[0]:assert b==c
  print('Windows SDK',side,'identical bytes' if b==c else 'same assets and definition, different container')
