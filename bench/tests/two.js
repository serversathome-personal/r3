/* Two signals at once: which one becomes the alert, whether it is muted, and whether it sounds. node two.js [stock s3] */
const {prep}=require('./drive.js');const S=(band,freq,level,...also)=>({band,freq,level,also});
const watch=(b,ms)=>{let snd=0,l=b.ui.r8(0x20000064);const c={};for(let i=0;i<ms*10;i++){b.tick();const v=b.ui.r8(0x20000064);if(v!==l){snd++;l=v;}if(i%500===0){const z=b.ui.r8(0x20000029)?b.ui.r16(0x2000002c)+(b.ui.r8(0x200000aa)===1||b.ui.r8(0x20000514)?' muted':' loud'):'none';c[z]=(c[z]||0)+1;}}return {snd,c};};
const quiet=b=>{b.sig=null;for(let i=0,q=0;i<400&&q<6;i++){b.run(100);q=b.ui.r8(0x20000029)?0:q+1;}b.run(1500);};
(async()=>{for(const k of process.argv.length>2?process.argv.slice(2):['s3']){const b=await prep(k);b.pos.v=0;console.log('==',k);
 b.sig=S('K',24124,5);b.run(3000);for(let i=0;i<2;i++){b.press(2);b.run(150);b.press(0);b.run(700);}b.run(9000);const lk=b.locks().length;quiet(b);b.run(4000);
 for(const [n,a,z] of [['locked K alone',S('K',24124,5),0],['locked K, then real K joins weaker',S('K',24124,5),S('K',24124,5,S('K',24150,2))],['real K first, locked K joins stronger',S('K',24150,2),S('K',24150,2,S('K',24124,5))],
   ['locked K, then Ka joins',S('K',24124,5),S('K',24124,5,S('Ka',34700,1))],['real K leaves again',S('K',24124,5,S('K',24150,2)),S('K',24124,5)],['two real ones',S('K',24150,3),S('K',24150,3,S('Ka',34700,2))]]){
  b.sig=a;const p=watch(b,6000),q=z?(b.sig=z,watch(b,12000)):null;console.log(n.padEnd(40),'first',JSON.stringify(p),q?'then '+JSON.stringify(q):'');quiet(b);}
 console.log('lockouts near',lk,b.locks().length,'err',b.err,'restarts',b.restarts||0);}})();
