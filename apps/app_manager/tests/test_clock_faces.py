"""Signed data install/reboot/read/update/remove with actual store/target/decoder; no device/network."""
from pathlib import Path
import copy,hashlib,importlib.util,json,os,shutil,subprocess,tempfile

app=Path(__file__).resolve().parents[1];repo=app.parents[1]
spec=importlib.util.spec_from_file_location('pack_faces',app/'tools/pack_clock_faces.py')
encoder=importlib.util.module_from_spec(spec);spec.loader.exec_module(encoder)
example=json.loads((app/'examples/clock_faces.json').read_text())
prefix=Path(shutil.which('openssl')).resolve().parents[1]
flags=['cc','-std=c11','-D_POSIX_C_SOURCE=200809L','-DCONFIG_ELF_LOADER=1','-DCONFIG_ELF_LOADER_LOAD_PSRAM=1',
       '-Wall','-Wextra','-Werror','-pedantic','-g','-O1','-fsanitize=address,undefined','-fno-omit-frame-pointer',
       '-Itests/target_stubs','-Itests/stubs','-I.','-I'+str(repo/'components/os/include')]
if (prefix/'include/openssl/evp.h').exists():flags+=['-I',str(prefix/'include')]
libraries=['-lcrypto']
if (prefix/'lib/libcrypto.dylib').exists():libraries=['-L',str(prefix/'lib')]+libraries
sources=['controller_target.c','controller.c','manager_ui.c','manager_catalogue.c','manager_assets.c','manager_native_asset.c','manager_face_asset.c','app_manager.c',
         'package_source.c','txn_json.c','txn_package.c','face_pack.c','txn_store.c','txn_vfs.c','txn_geometry.c','native_elf.c',
         'host_c/io_posix.c','host_c/crypto_openssl.c','tests/home_littlefs_host.c','tests/clock_faces_driver.c']
with tempfile.TemporaryDirectory(prefix='badge-clock-faces-') as name:
    tmp=Path(name);volume=tmp/'volume';volume.mkdir();private=tmp/'private.pem';public=tmp/'public.pem'
    subprocess.run(['openssl','genpkey','-algorithm','EC','-pkeyopt','ec_paramgen_curve:P-256','-out',str(private)],check=True,capture_output=True)
    subprocess.run(['openssl','pkey','-in',str(private),'-pubout','-out',str(public)],check=True,capture_output=True)
    raw=subprocess.check_output(['openssl','pkey','-pubin','-in',str(public),'-outform','DER'])[-65:]
    array=lambda b:','.join(f'0x{x:02x}' for x in b)
    (tmp/'home_fixture_config.h').write_text('static const uint8_t test_public[65]={'+array(raw)+'};\n'
        'const am_source_config_t am_app_source_config={.public_key=test_public,.key_size=65,'
        '.manifest_url="https://packages.example/manifest.json",.signature_url="https://packages.example/manifest.sig",.payload_url="https://packages.example/module.elf"};\n'
        'const am_layout_policy_t am_app_layout_policy={.qualified=true,.address=0x520000,.size=0x100000,.flash_size=0x800000,.reserve_bytes=4096,.table_sector_sha256={'
        +array(hashlib.sha256(bytes([0x55])*4096).digest())+'}};\n')
    objects=[]
    for i,source in enumerate(sources):
        options=[f'-D{n}=home_test_{n}' for n in ['open','write','mkdir','unlink','rename','fsync']] if source=='txn_vfs.c' else []
        obj=tmp/f'{i}.o';subprocess.run(flags+['-I',str(tmp)]+options+['-c',source,'-o',str(obj)],cwd=app,check=True);objects.append(str(obj))
    exe=tmp/'test';subprocess.run(flags+objects+libraries+['-o',str(exe)],cwd=app,check=True)
    def fixture(label,source,change=None,abi=1):
        folder=tmp/label;folder.mkdir();payload,meta=encoder.encode(source)
        if change:payload=bytearray(payload);change(payload)
        meta.update(abi=abi,sha256=hashlib.sha256(payload).hexdigest())
        (folder/'payload.bin').write_bytes(payload);(folder/'manifest.json').write_text(json.dumps(meta,separators=(',',':')))
        subprocess.run(['openssl','dgst','-sha256','-sign',str(private),'-out',str(folder/'manifest.sig'),str(folder/'manifest.json')],check=True,capture_output=True)
        return folder
    def call(operation,folder='-',expected=None):
        result=subprocess.run([str(exe),str(volume),str(public),operation,str(folder)],capture_output=True,text=True,
            env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1'))
        assert result.returncode==0,result.stdout+result.stderr
        state=json.loads(result.stdout)
        if expected is not None:assert state['result']==expected,state
        return state
    def files():return {str(p.relative_to(volume)):p.read_bytes() for p in volume.rglob('*') if p.is_file()}
    assert not call('read')['loaded'] and not list(volume.iterdir())
    first=fixture('first',example);call('decoder',first);call('install',first,0)
    data=volume/'clock_faces/data/keep';data.write_text('protected');before=files()
    # Each driver invocation is a fresh process: source configuration has no data URL.
    state=call('read');assert state['loaded'] and state['version']=='0.1' and state['writes']==0 and files()==before
    changed=copy.deepcopy(example);changed['version']='1.0.1';changed['faces'][0]['version']='0.2'
    for label,mutate in [('format',lambda p:p.__setitem__(3,ord('2'))),('op',lambda p:p.__setitem__(100,255)),
                         ('bounds',lambda p:p.__setitem__(104,255)),('reserved_second',lambda p:p.__setitem__(183,6)),
                         ('minute_progress',lambda p:p.__setitem__(223,9))]:
        bad=fixture(label,changed,mutate);call('install',bad,3);assert files()==before
    future=fixture('future',changed,lambda p:p.__setitem__(3,ord('2')),abi=2)
    call('install',future,1);assert files()==before
    second=fixture('second',changed);call('full',second,8);assert files()==before
    call('install',second,0)
    state=call('read');assert state['loaded'] and state['version']=='0.2' and data.read_text()=='protected'
    pointer=json.loads((volume/'clock_faces/active/app.json').read_text());assert pointer['previous']
    stable=files();call('install',second,11);assert files()==stable
    call('actions');call('remove');assert not call('read')['loaded'] and data.read_text()=='protected'
    assert not any(p.name=='app.json' for p in (volume/'clock_faces/active').iterdir())
    # A receipt produced by a future decoder stays installed-disabled after downgrade.
    token=hashlib.sha256((future/'manifest.json').read_bytes()).hexdigest()
    stored=volume/'clock_faces/versions'/token;stored.mkdir()
    for source,dest in [('manifest.json','manifest'),('manifest.sig','signature'),('payload.bin','module.elf')]:shutil.copyfile(future/source,stored/dest)
    (volume/'clock_faces/active/app.json').write_text(json.dumps(dict(current=token,previous=None)))
    before=files();assert not call('read')['loaded'] and files()==before;call('actions');call('remove')
    assert data.read_text()=='protected'
print('PASS signed BCF1 install, process reopen, readonly target copy/no network/writes/Home/ELF, format/bounds/reserved rejection before writes, current+previous update, no Open, remove preserves data; SDK/mount doubled.')
