from pathlib import Path
import sys,shutil,subprocess
import tempfile,concurrent.futures
# Run in a staging directory containing track_workshop, swml/sdk and bin.
# Reuse the manual edition test scenarios with Community SDK initialization.
out=Path.cwd()
sdk=out/'swml/sdk'
mod=out/'track_workshop'
root=Path(__file__).resolve().parent
d=root/'stormworks-live-tuner/windows/direct'
check=Path(tempfile.mkdtemp(dir=out,prefix='check-'))
print(check,flush=True)
work=check/'practice'
integr=check/'integration'
for folder in [work,integr]:
 folder.mkdir()
 shutil.copyfile(mod/'content/data/components/tw_drive_hub.bin',folder/'tw_drive_hub.bin')
 for asset in ('workshop.js','stock_mount_x.mesh'):
  shutil.copyfile(mod/'assets'/asset,folder/asset)
 shutil.copyfile(out/'bin/track_workshop.dll',folder/'track_workshop.dll')
test=(root/'swml/test.cpp').read_text(encoding="utf8")
test=test.replace(r'..\\mods\\track_workshop\\TrackWorkshop.dll',r'.\\track_workshop.dll')
test=test.replace(' swml_api a{};', ' static swml_api a{};').replace('swml_api_v2 v2{};swml_api_v3 v3{};swml_api_v4 v4{};swml_mod mod{};', 'static swml_api_v2 v2{};static swml_api_v3 v3{};static swml_api_v4 v4{};static swml_mod mod{};')
test=test.replace(' a.size=SWML_API_V1_SIZE;', ''' static const char *damaged="workshop.js";
 v4.asset_read=[](swml_mod*,const char *name,void *dst,uint32_t cap,uint32_t *n)->int{
  assert(!strcmp(name,"workshop.js")||!strcmp(name,"stock_mount_x.mesh"));
  auto b=read(name);*n=uint32_t(b.size());assert(*n<=cap);
  if(damaged&&!strcmp(name,damaged))b[4]^=1;
  memcpy(dst,b.data(),*n);return SWML_OK;
 };
 assert(!init(&a,&mod));damaged="stock_mount_x.mesh";\n assert(!init(&a,&mod));damaged=nullptr;
 a.size=SWML_API_V1_SIZE;''')
setup=test[:test.index(' assert(fileView&&service')].replace('int main(int argc,char **argv){','static void startEditor(){ int argc=0;char** argv=nullptr;')+'}\n'
setup=setup.replace('writes?"true":"false"','writes%2?"false":"true"')
for name in ['integration','practice','long_test','render_test','upgrade','soak','test']:
 if name=='test':code=test
 else:
  folder=d/'editor' if name in ['practice','integration'] else root/'swml'
  code=(folder/(name+'.cpp')).read_text(encoding='utf8').replace('../view/lens.hpp','lens.hpp')
  code=code.replace('int main(){','int main(){startEditor();').replace('int main(int argc,char **argv){','int main(int argc,char **argv){startEditor();')
  if name=='integration':
   code=code.replace('visited[29]','visited[33]').replace('visited,29','visited,33').replace('29 pages','33 pages')
   code=code.replace('{5,0,18}','{5,0,18,29}').replace('{23,7,11,20,24}','{23,7,11,30,24}').replace('{8,26}','{8,26,32}')
   code=code.replace('{2,1,21,9,10,4}','{2,1,21,9,10,4,20}').replace('{6},{27}', '{6,31},{27}').replace('if(k>=5)', 'if(k>=6)')
   code=code.replace('localClick(150,515);REQUIRE(status().dirty','localClick(150,515);page(0);localClick(150,270);REQUIRE(status().dirty')
   code=code.replace('localClick(320,54);localClick(260,270);type("6.400")','localClick(40,198);localClick(320,54);localClick(260,270);type("6.400")')
   code=code.replace('localClick(260,370);type("1000")','localClick(150,270);localClick(260,370);type("1000")')
   code=code.replace(' localClick(40,198);\n REQUIRE(twEditorGuides', (root/'swml/workshop112.inc').read_text(encoding='utf8')+(root/'swml/workshop110.inc').read_text(encoding='utf8')+' localClick(40,198);\n REQUIRE(twEditorGuides')
   assert 'auto rowBefore=' in code
   code=code.replace(' bodies[0].mass=1400;next();',""" localClick(180,198);localClick(249,232);localClick(152,353);
 bodies[0].mass=1400;next();""")
   code=code.replace('  std::string body(a.begin(),a.end());','  std::string body(a.begin(),a.end()); REQUIRE(body.find("local twReaction={")!=std::string::npos);')
   assert 'local twReaction={' in code
  code='void startEditor();\n'+code
 (check/(name+'.cpp')).write_text(code,encoding='utf8')
(check/'startup.cpp').write_text(setup.replace('static void startEditor()','void startEditor()'),encoding='utf8')
def run(args,cwd=check):
 subprocess.run([str(x) for x in args],cwd=cwd,check=True,timeout=130)
flags=['cl','/nologo','/std:c++20','/EHsc','/utf-8','/MT','/O2','/I'+str(mod/'src'),'/I'+str(sdk),'/I'+str(d)]
run(flags+['/c','startup.cpp'])
def compile(name):
 run(flags+[name+'.cpp']+([] if name=='test' else ['startup.obj'])+[out/'bin/track_workshop.lib','opengl32.lib','user32.lib','gdi32.lib','psapi.lib','/link','/STACK:4194304'])
with concurrent.futures.ThreadPoolExecutor(4) as pool:list(pool.map(compile,['test','integration','practice','long_test','render_test','upgrade','soak']))
for name in ['integration','practice','test','long_test','render_test','upgrade']:
 for arg in ([[],['none'],['duplicate'],['missing'],['custom']] if name=='test' else [[]]):
  run([check/(name+'.exe')]+arg,integr if name=='integration' else work)
run([sys.executable,'-B',d/'editor/check_bins.py',integr])
if '--soak' in sys.argv:run([check/'soak.exe','45'],work)
print('PASS host tests',check)
