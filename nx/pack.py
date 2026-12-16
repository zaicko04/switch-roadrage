"""Pack a 32-bit application ExeFS with only the SVCs referenced by this ELF."""
import json, re, struct, subprocess, shutil, pathlib, os
from pathlib import Path
os.chdir(Path(__file__).resolve().parent / 'out')
target=os.environ.get('PROBE','triangle')
elf = target+'.elf'
def run(*args):
    return subprocess.check_output(args,text=True)
dis = run('arm-none-eabi-objdump','-d',elf)
ids = sorted({int(i,16) for i in re.findall(r'\bsvc\s+0x([0-9a-f]+)',dis)})
if not ids or max(ids)>127: raise ValueError(ids)
def cap(t,v): return dict(type=t,value=v)
pid = os.environ.get('PROGRAM_ID','0x010000000000100D')
meta = dict(name='RRNXProbe',version='0x1',process_category=0,optimize_memory_allocation=False,disable_device_address_space_merge=False,enable_alias_region_extra_size=False,prevent_code_reads=False,program_id=pid,program_id_range_min=pid,program_id_range_max=pid,
 main_thread_stack_size='0x100000',main_thread_priority=44,default_cpu_id=0,
 pool_partition=0,is_64_bit=False,address_space_type=0,is_retail=True,
 system_resource_size='0x0',signature_key_generation=0,filesystem_access=dict(permissions='0x0'),
 service_host=[],service_access=['apm','appletOE','appletAE','hid','time:u','fsp-srv','set:sys','vi:u','nvdrv','nvdrv:a','pl:u','acc:u0','audren:u'],
 kernel_capabilities=[
 cap('kernel_flags',dict(highest_thread_priority=59,lowest_thread_priority=28,highest_cpu_id=2,lowest_cpu_id=0)),
 cap('syscalls',{'svc%02X'%i:hex(i) for i in ids}),
 cap('application_type',1),cap('min_kernel_version','0x30'),cap('handle_table_size',512),
 cap('debug_flags',dict(allow_debug=False,force_debug=False,force_debug_prod=False))])
if target=="RoadRage-NX":
    meta["name"]="RoadRage-NX"
    meta["filesystem_access"]["permissions"]="0x200000"
    meta["service_access"].append("audout:u")
Path(target+'.json').write_text(json.dumps(meta,indent=2))
Path(target+'-exefs').mkdir(exist_ok=True)
shutil.copyfile(target+'.nso',target+'-exefs/main')
subprocess.run(['npdmtool',target+'.json',target+'-exefs/main.npdm'],check=True)
subprocess.run(['build_pfs0',target+'-exefs',target+'.nsp'],check=True)
data=Path(target+'.nsp').read_bytes()
magic,n,size,_=struct.unpack_from('<4sIII',data)
assert magic==b'PFS0' and n==2
base=16+24*n
for i in range(n):
    off,length,pos,_=struct.unpack_from('<QQII',data,16+24*i)
    name=data[base+pos:base+size].split(b'\0')[0].decode()
    payload=data[base+size+off:base+size+off+length]
    assert payload==(Path(target+'-exefs')/name).read_bytes()
    assert payload[:4]=={'main':b'NSO0','main.npdm':b'META'}[name]
    if name=='main.npdm': assert payload[12]&15==0
    print(name,length,payload[:4])
