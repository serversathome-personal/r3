"""Compile gps.c and ui.c and write ../r3_mod.py.  Needs: pip install -r requirements.txt"""
import base64,json,os,subprocess,sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from elftools.elf.elffile import ELFFile
Z=[sys.executable,'-m','ziglang','cc','-target','thumb-freestanding-eabi','-mcpu=cortex_m0','-Oz','-fomit-frame-pointer','-ffunction-sections','-nostdlib','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-fno-builtin','-Wall','-g']
def syms(e): return {s.name:s['st_value']&~1 for s in e.get_section_by_name('.symtab').iter_symbols() if s.name in NAMES}
def b(src,out,addr,*d):
    """one block of code at one address"""
    open('l.ld','w').write('SECTIONS{ . = %#x; .text : { KEEP(*(.text.entry)) KEEP(*(.text*)) KEEP(*(.rodata*)) } .data : {*(.data*) *(.bss*)} /DISCARD/ : {*(.ARM*) *(.comment)} }'%addr)
    subprocess.run(Z+list(d)+[src,'-o',out+'.elf','-Wl,-T,l.ld','-Wl,-e,%#x'%addr],check=True)
    e=ELFFile(open(out+'.elf','rb')); s=e.get_section_by_name('.text'); assert s['sh_addr']==addr and not any(x.name=='.data' and x['sh_size'] for x in e.iter_sections())
    open(out+'.bin','wb').write(s.data()); print(out,len(s.data())); return syms(e)
def fit(src,out,addr,most,gaps):
    """code in many gaps: compile, then place every function and table, largest first, in the gap it fills best. What is left goes to addr, at most `most` bytes"""
    subprocess.run(Z+['-fdata-sections','-c',src,'-o',out+'.o'],check=True)
    e=ELFFile(open(out+'.o','rb')); parts=[(s['sh_size'],s['sh_addralign'],s.name) for s in e.iter_sections() if s['sh_flags']&2 and s['sh_size'] and not s.name.startswith('.ARM')]
    assert all(s['sh_type']=='SHT_PROGBITS' and not s['sh_flags']&1 for s in e.iter_sections() if s['sh_flags']&2 and s['sh_size'] and not s.name.startswith('.ARM')), 'variables'
    assert len({n for _,_,n in parts})==len(parts)
    at={k:a for k,(a,_) in gaps.items()}; put={k:[] for k in gaps}; rest=[]
    up=lambda x,n:(x+n-1)//n*n
    for size,al,n in sorted(parts,key=lambda t:(-t[0],t[2])):
        room=[(gaps[k][1]-up(at[k],max(al,4))-size,k) for k in gaps] if n!='.text.entry' else []
        room=[x for x in room if x[0]>=0]
        if room: k=min(room)[1]; at[k]=up(at[k],max(al,4))+size; put[k].append(n)
        else: rest.append(n)
    rest.sort(key=lambda n:n!='.text.entry')
    order=sorted(gaps,key=lambda k:gaps[k][0]); sec=lambda l:' '.join('. = ALIGN(4); KEEP(*(%s))'%n for n in l)
    open('l.ld','w').write('SECTIONS{ '+' '.join('.%s %#x : { %s }'%(k,gaps[k][0],sec(put[k])) for k in order if put[k])+' . = %#x; .text : { %s } /DISCARD/ : {*(.ARM*) *(.comment)} }'%(addr,sec(rest)))
    subprocess.run(Z+[out+'.o','-o',out+'.elf','-Wl,-T,l.ld','-Wl,-e,%#x'%addr],check=True)
    e=ELFFile(open(out+'.elf','rb')); got={}
    for k,a in [('text',addr)]+[(k,gaps[k][0]) for k in order if put[k]]:
        s=e.get_section_by_name('.'+k); assert s['sh_addr']==a; got[k]=s.data(); end=addr+most if k=='text' else gaps[k][1]; assert a+len(got[k])<=end,(k,len(got[k]),end-a); print(k,len(got[k]),'of',end-a)
    os.remove(out+'.o'); open(out+'.bin','wb').write(got.pop('text')); return syms(e),got
NAMES={'count_hook','sun_hook','dim_hook','add_hook','del_dispatch','release_hook','compact_hook','cycle','block_hook','nav_hook','draw_hook','act_hook','back_hook','pressed','left_hook','mute_hook','hold_hook','accept_hook','del_hook','reset_hook','kblocks','learn_bands','list_hook','alt_hook','note_hook','clear_hook','boot_clear','raw_bg','raw_fg','dot_hook','logo_hook','quant_hook','alert_hook','idle_hook','line_hook','volume_hook','kblk_hook','kaseg_hook','mute_r1','mute_r0','delete_r1','delete_r0','release_r6'}
# Uniden code that can no longer run: the bodies of functions whose first instructions jump to ours
ROOMS=dict(room3=(0x34cc,0x3630),room1=(0xf074,0xf22c),room2=(0xf240,0xf360),room4=(0xf8f0,0xf9fa),room5=(0x10660,0x10764),room6=(0x109b4,0x10a76),room7=(0x126b8,0x127a4),
    room8=(0xfb30,0xfe8c),room9=(0xfe98,0x10208),room10=(0x10214,0x10376),room11=(0x10e24,0x11114),room12=(0x1114c,0x1122c),room13=(0x108b8,0x109aa))   # 8 to 10: Uniden's driving screen; 11 to 13: its alert painters. The patcher takes away the calls
ART,ART_END=0x14268,0x1bb5c                    # Uniden's fonts and pictures, no longer drawn: our lettering, then code
if not os.path.exists('fonts/font.bin'): subprocess.run([sys.executable,'fonts/make_fonts.py'],check=True)
FONT=open('fonts/font.bin','rb').read(); FONT+=bytes(-len(FONT)%4)
TAIL=230*512-1-115044                          # 230 update blocks is the most a real R3 has taken
G=b('gps.c','gps',25036,'-DLEARN_M=250','-DCOUNT_ADDR=0x2000003c')
U,got=fit('ui.c','ui',115044,TAIL,dict(ROOMS,art=(ART+len(FONT),ART_END)))
r=dict(g=G,u=U); json.dump(r,open('syms.json','w'))
open('art.bin','wb').write(FONT+got.pop('art')); rooms={ROOMS[k][0]:base64.b64encode(v).decode() for k,v in sorted(got.items())}
B=lambda n:base64.b64encode(open(n+'.bin','rb').read()).decode()
t=open('patcher.template.py').read()
for k,v in dict(GC=B('gps'),GS=repr(r['g']),UC=B('ui'),US=repr(r['u']),ART=B('art'),ROOMS=repr(rooms)).items():
    assert t.count('@'+k+'@')==1; t=t.replace('@'+k+'@',v)
open('../r3_mod.py','w').write(t)
# The same data for the browser patcher in ../docs
open('../docs/payload.js','w').write('/* Generated by src/build.py from gps.c and ui.c. Do not edit. */\nconst PAYLOAD = '+json.dumps(dict(gps=dict(code=B('gps'),sym=r['g']),ui=dict(code=B('ui'),sym=r['u']),art=B('art'),rooms=rooms))+';\n')
