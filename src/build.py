"""Compile gps.c and ui.c and write ../r3_mod.py.  Needs: pip install -r requirements.txt"""
import base64,json,os,subprocess,sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from elftools.elf.elffile import ELFFile
Z=[sys.executable,'-m','ziglang','cc','-target','thumb-freestanding-eabi','-mcpu=cortex_m0','-Oz','-fomit-frame-pointer','-ffunction-sections','-nostdlib','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-fno-builtin','-Wall','-g']
def b(src,out,addr,*d):
    open('l.ld','w').write('SECTIONS{ . = %#x; .text : { KEEP(*(.text.entry)) KEEP(*(.text*)) KEEP(*(.rodata*)) } .data : {*(.data*) *(.bss*)} /DISCARD/ : {*(.ARM*) *(.comment)} }'%addr)
    subprocess.run(Z+list(d)+[src,'-o',out+'.elf','-Wl,-T,l.ld','-Wl,-e,%#x'%addr],check=True)
    e=ELFFile(open(out+'.elf','rb')); sy={s.name:s['st_value']&~1 for s in e.get_section_by_name('.symtab').iter_symbols() if s.name in NAMES}
    assert e.get_section_by_name('.data') is None or e.get_section_by_name('.data')['sh_size']==0
    x=e.get_section_by_name('.text').data(); assert e.get_section_by_name('.text')['sh_addr']==addr; open(out+'.bin','wb').write(x); print(out,len(x),{k:hex(v) for k,v in sy.items()}); return sy
NAMES={'add_hook','del_dispatch','release_hook','compact_hook','cycle','block_hook','nav_hook','draw_hook','act_hook','accept_hook','del_hook','reset_hook','kblocks','learn_bands'}
r=dict(g=b('gps.c','gps',25036,'-DLEARN_M=250','-DCOUNT_ADDR=0x2000003c','-DREL_ADDR=25032'),u=b('ui.c','ui',115044))
json.dump(r,open('syms.json','w'))

B=lambda n:base64.b64encode(open(n+'.bin','rb').read()).decode()
t=open('patcher.template.py').read()
for k,v in dict(GC=B('gps'),GS=repr(r['g']),UC=B('ui'),US=repr(r['u'])).items():
    assert t.count('@'+k+'@')==1; t=t.replace('@'+k+'@',v)
open('../r3_mod.py','w').write(t)
