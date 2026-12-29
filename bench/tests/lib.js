const R3=require('../engine.js'),fs=require('fs'),{execFileSync}=require('child_process'); const W=fs.readFileSync(__dirname+'/../core/r3cpu.wasm');
/* put these here yourself; no firmware is in this repository */
const D=__dirname+'/../../firmware/', FW={stock:D+'stock.bin',s1:D+'radius.bin',s3:D+'full.bin'}; FW.s2=FW.s3;
const open=async(k,quiet)=>{ const b=await R3.Bench.make(W); b.load(R3.parse(new Uint8Array(fs.readFileSync(FW[k]||k)))); return b; };
const shots=[]; const shot=(b,l)=>shots.push([l,Buffer.from(new Uint8Array(b.ui.fb.buffer.slice(b.ui.fb.byteOffset,b.ui.fb.byteOffset+10240)))]);
const save=f=>{ if(!shots.length)return; fs.writeFileSync('/tmp/shots.json',JSON.stringify(shots.map(([l,d])=>[l,d.toString('base64')]))); execFileSync('python3',['-c',`
import json,base64,numpy as np
from PIL import Image,ImageDraw
S=json.load(open('/tmp/shots.json')); C=3; W,H=330,86; im=Image.new('RGB',(W*C,H*((len(S)+C-1)//C)),(60,60,60)); d=ImageDraw.Draw(im)
for i,(l,b) in enumerate(S):
    p=np.frombuffer(base64.b64decode(b),'<u2').reshape(32,160); a=np.stack([(p>>11)*255//31,(p>>5&63)*255//63,(p&31)*255//31],-1).astype('u1'); x,y=i%C*W+5,i//C*H; im.paste(Image.fromarray(a).resize((320,64),0),(x,y+16)); d.text((x,y+2),l,fill=(255,255,255))
im.save('${f}')`]); shots.length=0; };
module.exports={R3,open,shot,save,FW};
