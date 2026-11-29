"""One true signed Radar join; SDK/NVS/ELF execution doubled, no network/device.

Usage: test_radar_pipeline.py RADAR_ASSETS PUBLIC_PEM
"""
from pathlib import Path
import hashlib,json,os,shutil,subprocess,sys,tempfile
app=Path(__file__).resolve().parents[1];repo=app.parents[1]
assets,public=[Path(p).resolve() for p in sys.argv[1:3]]
prefix=Path(shutil.which('openssl')).resolve().parents[1]
flags=['cc','-std=c11','-D_POSIX_C_SOURCE=200809L','-DCONFIG_ELF_LOADER=1','-DCONFIG_ELF_LOADER_LOAD_PSRAM=1',
       '-Wall','-Wextra','-Werror','-pedantic','-g','-O1','-fsanitize=address,undefined','-fno-omit-frame-pointer','-pthread',
       '-Itests/msg_stubs','-Itests/native_host_stubs','-Itests/stubs','-I.',
       '-Imodules/messaging/include','-Imodules/messaging/vendor','-I'+str(repo/'components/os/include'),'-I'+str(repo/'components/os/messages')]
if (prefix/'include/openssl/evp.h').exists():flags+=['-I',str(prefix/'include')]
libraries=['-lcrypto','-lm']
if (prefix/'lib/libcrypto.dylib').exists():libraries=['-L',str(prefix/'lib')]+libraries
sources=['native_host.c','native_codex.c','native_hackaday.c','native_messages.c','native_doom.c','native_radar.c','native_radar_target.c',
         'controller.c','manager_catalogue.c','app_manager.c','package_source.c','txn_json.c','txn_package.c','face_pack.c','txn_store.c','txn_vfs.c','native_elf.c',
         'host_c/io_posix.c','host_c/crypto_openssl.c','tests/native_host_double.c','tests/radar_module_host.c',
         'tests/radar_pipeline_driver.c',
         str(repo/'components/os/ranging_policy.c')]
with tempfile.TemporaryDirectory(prefix='badge-radar-join-') as name:
    tmp=Path(name);root=tmp/'volume';root.mkdir();raw=tmp/'public.raw';objects=[]
    der=subprocess.check_output(['openssl','pkey','-pubin','-in',str(public),'-outform','DER']);assert der[-65]==4;raw.write_bytes(der[-65:])
    for i,source in enumerate(sources):
        obj=tmp/f'{i}.o';subprocess.run(flags+['-c',source,'-o',str(obj)],cwd=app,check=True);objects.append(str(obj))
    binary=tmp/'test';subprocess.run(flags+objects+libraries+['-o',str(binary)],cwd=app,check=True)
    protected=root/'radar/data';protected.mkdir(parents=True);(protected/'protected').write_text('keep app data')
    def files():return {str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in root.rglob('*') if p.is_file()}
    def call(action,expected=0):
        result=subprocess.run([str(binary),str(root),str(public),str(raw),str(assets),action],capture_output=True,text=True,
            env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1'))
        assert result.returncode==0,result.stdout+result.stderr
        state=json.loads(result.stdout);assert state['result']==expected,state;assert (protected/'protected').read_text()=='keep app data';return state
    assert call('install')['installed'];before=files()
    for action in ['open','open-cancel','open-fail','open-save']:
        assert call(action)['launched']==1 and files()==before
    assert call('update',16)['installed'] and files()==before
    assert not call('uninstall')['installed'] and (protected/'protected').exists()
print('PASS actual signed Radar source/store/loader/native host/production module C: Install/Open, app-only scope cleanup, Options Save/Cancel/failure, repeated package, uninstall/data and saved Always preservation; SDK/NVS/ELF execution doubled, supplied key verified.')
