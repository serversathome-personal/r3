"""Compile r3cpu.c to WebAssembly and embed it in ../cpu.js.  Needs: pip install ziglang"""
import base64,os,subprocess,sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
subprocess.run([sys.executable,'-m','ziglang','cc','-target','wasm32-freestanding','-O3','-nostdlib','-Wl,--no-entry','-Wl,--export-dynamic','-Wl,--stack,65536','-o','r3cpu.wasm','r3cpu.c'],check=True)
open('../cpu.js','w').write('/* r3cpu.c compiled to WebAssembly. Parts are MIT licensed: see THIRD_PARTY_NOTICES.md */\nconst R3CPU = "'+base64.b64encode(open('r3cpu.wasm','rb').read()).decode()+'";\n')
