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
 shutil.copyfile(mod/'assets/workshop.js',folder/'workshop.js')
 shutil.copyfile(out/'bin/track_workshop.dll',folder/'track_workshop.dll')
test=(root/'swml/test.cpp').read_text(encoding="utf8")
test=test.replace(r'..\\mods\\track_workshop\\TrackWorkshop.dll',r'.\\track_workshop.dll')
test=test.replace(' swml_api a{};', ' static swml_api a{};').replace('swml_api_v2 v2{};swml_api_v3 v3{};swml_api_v4 v4{};swml_mod mod{};', 'static swml_api_v2 v2{};static swml_api_v3 v3{};static swml_api_v4 v4{};static swml_mod mod{};')
test=test.replace(' a.size=SWML_API_V1_SIZE;', ''' static bool damaged=true;
 v4.asset_read=[](swml_mod*,const char *name,void *dst,uint32_t cap,uint32_t *n)->int{
  assert(!strcmp(name,"workshop.js"));
  auto b=read(name);*n=uint32_t(b.size());assert(*n<=cap);
  if(damaged)b[4]^=1;
  memcpy(dst,b.data(),*n);return SWML_OK;
 };
 assert(!init(&a,&mod));damaged=false;
 a.size=SWML_API_V1_SIZE;''')
setup=test[:test.index(' assert(fileView&&service')].replace('int main(int argc,char **argv){','static void startEditor(){ int argc=0;char** argv=nullptr;')+'}\n'
setup=setup.replace('writes?"true":"false"','writes%2?"false":"true"')
for name in ['integration','practice','long_test','render_test','soak','test']:
 if name=='test':code=test
 else:
  folder=d/'editor' if name in ['practice','integration'] else root/'swml'
  code=(folder/(name+'.cpp')).read_text(encoding='utf8').replace('../view/lens.hpp','lens.hpp')
  code=code.replace('int main(){','int main(){startEditor();').replace('int main(int argc,char **argv){','int main(int argc,char **argv){startEditor();')
  code='void startEditor();\n'+code
 (check/(name+'.cpp')).write_text(code,encoding='utf8')
(check/'startup.cpp').write_text(setup.replace('static void startEditor()','void startEditor()'),encoding='utf8')
def run(args,cwd=check):
 subprocess.run([str(x) for x in args],cwd=cwd,check=True,timeout=130)
flags=['cl','/nologo','/std:c++20','/EHsc','/utf-8','/MT','/O2','/I'+str(mod/'src'),'/I'+str(sdk),'/I'+str(d)]
run(flags+['/c','startup.cpp'])
def compile(name):
 run(flags+[name+'.cpp']+([] if name=='test' else ['startup.obj'])+[out/'bin/track_workshop.lib','opengl32.lib','user32.lib','gdi32.lib','psapi.lib','/link','/STACK:4194304'])
with concurrent.futures.ThreadPoolExecutor(4) as pool:list(pool.map(compile,['test','integration','practice','long_test','render_test','soak']))
for name in ['integration','practice','test','long_test','render_test']:
 for arg in ([[],['none'],['duplicate'],['missing'],['custom']] if name=='test' else [[]]):
  run([check/(name+'.exe')]+arg,integr if name=='integration' else work)
run([sys.executable,'-B',d/'editor/check_bins.py',integr])
if '--soak' in sys.argv:run([check/'soak.exe','45'],work)
print('PASS host tests',check)
