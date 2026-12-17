from pathlib import Path
import json, re

def hub_upgrades(src):
    root=src.parents[2]/'fixtures'
    slim=(root/'drive-hub.xml').read_text(encoding='utf8')
    result=[]
    for name in ['drive-hub-v1.xml','drive-hub-rc2.xml']:
        old=(root/name).read_text(encoding='utf8')
        start=old.index('    <surface orientation="1"')
        end=old.index('  </surfaces>',start)
        new=old[:start]+old[end:]
        if new.split('<tooltip_properties')[0]!=slim.split('<tooltip_properties')[0]:
            raise ValueError('Unexpected changes outside of the five hub faces')
        result.append([old,new])
    return result

def bundle(src,target):
    builder=src.parents[2]/'stormworks-track-builder'
    parts=[src/'codec.js']+[builder/(s+'.js') for s in ('binary','mount','generator','mesh','handed')]+[src.parents[1]/'overlay/geometry.mjs',src/'drive.mjs',src/'route.js',src/'placed.js']
    js='\n'.join(re.sub(r'^import [^\n]*\n','',p.read_text(),flags=re.M).replace('export ','') for p in parts)
    js='const rideControl='+json.dumps((src/'ride_control.lua').read_text())+';\n'+js
    js='const routeRuntime='+json.dumps((src/'route.lua').read_text().replace('-- LINKAGE', (src/'linkage.lua').read_text()))+';\n'+js
    js='const twHubUpgrades='+json.dumps(hub_upgrades(src))+';\n'+js
    mount=list((builder/'assets/stock_mount_x.mesh').read_bytes())
    js='const twMountTemplate=new Uint8Array('+json.dumps(mount,separators=(',',':'))+');\n'+js
    target.write_text('static const char trackBundle[]='+json.dumps(js,ensure_ascii=False)+';\n')
