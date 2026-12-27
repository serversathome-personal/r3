/* r3cpu.c - one of the R3's two Nuvoton Cortex-M0 chips, with the peripherals its firmware touches.
   The 16-bit instruction loop comes from cpu.c in shimbimmy/uniden-r7-jet-firmware (MIT, (c) its author); memory map, exceptions,
   strict M0 checks, UART, timer, watchdog, internal flash, SPI flash and the 160x32 screen are written for the R3. */
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int32_t s32; typedef uint64_t u64; typedef int64_t s64; typedef int8_t s8; typedef int16_t s16;
#define X __attribute__((visibility("default"),used))
u8 flash[0x20000], ram[0x4000], spif[0x80000]; u16 fb[160*32]; static u32 P4[0x80000], P5[0x8000];
u32 R[16]; static u32 N,Z,C,V,it,prim,Qf; u32 fault,faultpc,faultad,ncyc,rst,upd,lcdon,npx,oob,spmin,wdgap,wdlast,now,spiviol,spicross,gpspins,buttons,adcv,chk; static u32 en,pend,act;
u32 cnt[16]; u32 hooks[16];
typedef struct { u8 b[512]; u32 r,w; } Q; Q rx[3], tx[3];
static inline u32 qn(Q*q){ return (q->w-q->r)&511; } static void qp(Q*q,u8 v){ if(qn(q)<511){ q->b[q->w]=v; q->w=(q->w+1)&511; } } static u8 qg(Q*q){ if(!qn(q))return 0; u8 v=q->b[q->r]; q->r=(q->r+1)&511; return v; }
X void send(u32 i,u32 v){ qp(&rx[i],v); chk=1; } X u32 room(u32 i){ return 500-qn(&rx[i]); } X s32 recv(u32 i){ return qn(&tx[i])?qg(&tx[i]):-1; }
#define G(n) X void*p_##n(void){ return n; }
G(flash) G(ram) G(spif) G(fb) G(R) G(cnt) G(hooks)
#define E(n) X u32 g_##n(void){ return n; } X void s_##n(u32 v){ n=v; }
E(fault) E(faultpc) E(faultad) E(rst) E(upd) E(lcdon) E(npx) E(oob) E(spmin) E(wdgap) E(now) E(spiviol) E(spicross) E(buttons) E(adcv) E(ncyc)
X u32 peek4(u32 a){ return P4[(a&0x1fffff)>>2]; } X u32 peek5(u32 a){ return P5[(a&0x1ffff)>>2]; }
X u32 g_tcmp(void){ return P4[0x10004>>2]; } X u32 g_tcsr(void){ return P4[0x10000>>2]; }
static void bad(u32 k,u32 a){ if(!fault){ fault=k; faultpc=R[15]; faultad=a; } }
/* --- screen: an SSD1351-style controller on the external bus --- */
static u32 cmd,hi,hv,lx,ly,narg;
static void lcd(u32 a,u32 v){ v&=255; if(a<0x60004000){ cmd=v; narg=0; hi=0; if(v==0xae)lcdon=0; if(v==0xaf)lcdon=1; return; }
  if(cmd==0x15){ if(!narg++)lx=v; } else if(cmd==0x75){ if(!narg++)ly=v; } else if(cmd==0x5c){ if(!hi){ hi=1; hv=v; } else { hi=0; if(lx<160&&ly<32) fb[ly*160+lx]=hv<<8|v; else oob++; lx++; npx++; } } }
/* --- external SPI flash on the GPS chip --- */
static u8 sb[300]; static u32 sn,sout,scs,wip;
static void spi(u32 v){ u32 n=sn; if(sn<300)sb[sn++]=v; u32 c=sb[0]; if(!n){ sout=0; return; } if(c==5)sout=(now<wip?1:0)|2; else if(c==3&&n>=4){ u32 a=(sb[1]<<16|sb[2]<<8|sb[3])+cnt[15]++; sout=spif[a&0x7ffff]; if(sn>=300)sn=299; } else sout=0; }
static void spiend(void){ if(!sn)return; u32 c=sb[0],a=sb[1]<<16|sb[2]<<8|sb[3]; if((c==2||c==0x20)&&now<wip)spiviol++;
  if(c==2&&sn>4){ for(u32 i=4;i<sn;i++) spif[((a&~255u)|((a+i-4)&255))&0x7ffff]&=sb[i]; if((a&255)+sn-4>256)spicross++; wip=now+20; } else if(c==0x20){ a&=0x7f000; for(u32 i=0;i<4096;i++)spif[a+i]=255; wip=now+600; } sn=0; }
/* --- internal flash controller --- */
static u32 lk,lkn; static u32 ia,id,ic,ibs;
static void isp(void){ if(ia>=0x300000){ if(!ic) id=ia==0x300000?0xfffffffeu:ia==0x300004?0x1f000:~0u; return; } if(ia>=0x20000){ if(!ic)id=~0u; return; }
  if(ic==0)id=*(u32*)(flash+(ia&~3u)); else if(ic==0x21){ if(ia<0x1f000)bad(2,ia); *(u32*)(flash+(ia&~3u))&=id; } else if(ic==0x22){ if(ia<0x1f000)bad(2,ia); for(u32 i=0;i<512;i++)flash[(ia&~511u)+i]=255; } }
static int un(u32 a){ return a==0x40050000?0:a==0x40150000?1:a==0x40154000?2:-1; }
static u32 pr(u32 a){ int u=un(a&~0xffu); if(u>=0){ switch(a&255){ case 0: return qg(&rx[u]); case 8: return P4[(a&0x1fffff)>>2]&~6u; case 0x18: return (qn(&rx[u])?0:0x4000)|1<<28|1<<22; case 0x1c: return qn(&rx[u])?1:0; } }
  switch(a){ case 0x50000100: return lk; case 0x50000004: return 0; case 0x5000020c: return ~0u; case 0x5000c000: return ibs; case 0x5000c004: return ia; case 0x5000c008: return id; case 0x5000c00c: return ic; case 0x5000c010: return 0; case 0x40004000: return 0x680; case 0x40030000: return 0; case 0x40030010: return 0x40; case 0x40034000: return 0; case 0x40034010: return sout; case 0x40034008: return scs; case 0x40010028: return 0; case 0x40010008: return 0;
    case 0x400e0004: case 0x400e0000: case 0x400e0008: case 0x400e000c: return adcv; case 0x400e0030: return ~0u; }
  if(a>=0x50004200&&a<0x50004400){ u32 k=(a-0x50004200)>>2; if(k<64){ static const u8 bp[8]={0xc>>2,0x10>>2,0x24>>2,0x48>>2,0x4c>>2,0xd8>>2,0xdc>>2,0xff}; for(int i=0;i<7;i++) if(bp[i]==k) return buttons>>i&1; } return 1; }
  if(a>=0xe0000000u){ if(a==0xe000e100||a==0xe000e180)return en; return 0; }
  if(a-0x40000000u<0x200000u) return P4[(a&0x1fffff)>>2]; if(a-0x50000000u<0x20000u) return P5[(a&0x1ffff)>>2]; if(a-0x60000000u<0x100000u)return 0; bad(1,a); return 0; }
static void pw(u32 a,u32 v){ int u=un(a&~0xffu); if(a-0x40000000u<0x200000u) P4[(a&0x1fffff)>>2]=v; else if(a-0x50000000u<0x20000u) P5[(a&0x1ffff)>>2]=v;
  if(u>=0){ if((a&255)==0)qp(&tx[u],v); if((a&255)==8&&v&2)rx[u].r=rx[u].w; if((a&255)==4)chk=1; return; }
  switch(a){ case 0x50000100: lk=0; if(v==0x59)lkn=1; else if(v==0x16&&lkn==1)lkn=2; else if(v==0x88&&lkn==2){ lk=1; lkn=0; } else lkn=0; return; case 0x40004000: if(now-wdlast>wdgap)wdgap=now-wdlast; wdlast=now; return;
    case 0x40034008: { u32 o=scs; scs=v; if(v&1&&!(o&1)){ sn=0; cnt[15]=0; } if(o&1&&!(v&1))spiend(); return; } case 0x40034020: spi(v&255); return;
    case 0x5000c000: ibs=v&~0x40u; return; case 0x5000c004: ia=v; return; case 0x5000c008: id=v; return; case 0x5000c00c: ic=v; return; case 0x5000c010: if(v&1)isp(); return;
    case 0xe000ed0c: rst++; upd=ibs>>1&1; return; case 0x50000008: if(v){ rst++; upd=ibs>>1&1; } return; case 0xe000e100: en|=v; chk=1; return; case 0xe000e180: en&=~v; return; case 0xe000e200: pend|=v; chk=1; return; case 0xe000e280: pend&=~v; return; }
  if(a-0x60000000u<0x100000u){ lcd(a,v); return; } if(a>=0xe0000000u||a-0x40000000u<0x200000u||a-0x50000000u<0x20000u)return; bad(1,a); }
static u32 rd32(u32 a){ if(a&3){ bad(5,a); return 0; } if(a<0x20000)return *(u32*)(flash+a); if(a-0x20000000u<0x4000)return *(u32*)(ram+(a&0x3fff)); return pr(a); }
static u32 rd16(u32 a){ if(a&1){ bad(5,a); return 0; } if(a<0x20000)return *(u16*)(flash+a); if(a-0x20000000u<0x4000)return *(u16*)(ram+(a&0x3fff)); return pr(a&~3u)>>(a&2)*8&0xffff; }
static u32 rd8(u32 a){ if(a<0x20000)return flash[a]; if(a-0x20000000u<0x4000)return ram[a&0x3fff]; return pr(a&~3u)>>(a&3)*8&255; }
static void wr(u32 a,u32 v,u32 n){ if(a&(n-1)){ bad(5,a); return; } if(a-0x20000000u<0x4000){ u8*p=ram+(a&0x3fff); if(n==4)*(u32*)p=v; else if(n==2)*(u16*)p=v; else *p=v; return; } if(a<0x20000){ bad(2,a); return; } pw(a>=0x60000000u&&a<0x60100000u?a:a&~3u,v); }
static inline void nz(u32 r){ N=r>>31; Z=r==0; }
static inline u32 adc(u32 a,u32 b,u32 c,int s){ u64 u=(u64)a+b+c; u32 r=u; if(s){ nz(r); C=u>>32; V=(~(a^b)&(a^r))>>31; } return r; }
static inline int cond(u32 c){ int r; switch(c>>1){ case 0:r=Z;break; case 1:r=C;break; case 2:r=N;break; case 3:r=V;break; case 4:r=C&&!Z;break; case 5:r=N==V;break; case 6:r=N==V&&!Z;break; default:return 1; } return (c&1)?!r:r; }
static u32 shc; /* shifter carry */
static u32 sh(u32 v,u32 ty,u32 n){ shc=C; switch(ty){ case 0: if(n){ if(n<32){ shc=v>>(32-n)&1; v<<=n; } else { shc=n==32?v&1:0; v=0; } } return v; case 1: if(n){ if(n<32){ shc=v>>(n-1)&1; v>>=n; } else { shc=n==32?v>>31:0; v=0; } } return v; case 2: if(n){ if(n>31){ shc=v>>31; v=(s32)v>>31; } else { shc=v>>(n-1)&1; v=(s32)v>>n; } } return v; default: if(n){ n&=31; if(n) v=v>>n|v<<(32-n); shc=v>>31; } return v; } }
static u32 shi(u32 v,u32 ty,u32 imm){ if(ty==0) return sh(v,0,imm); if(ty==1) return sh(v,1,imm?imm:32); if(ty==2) return sh(v,2,imm?imm:32); if(!imm){ u32 c=C; shc=v&1; return c<<31|v>>1; } return sh(v,3,imm); }
static void bxw(u32 t){ if(!(t&1)){ bad(6,t); } R[15]=t&~1u; }
static u32 psr(void){ return N<<31|Z<<30|C<<29|V<<28; }
static void enter(u32 v){ u32 s=R[13],al=s>>2&1; s=(s-32)&~7u; R[13]=s; wr(s,R[0],4); wr(s+4,R[1],4); wr(s+8,R[2],4); wr(s+12,R[3],4); wr(s+16,R[12],4); wr(s+20,R[14],4); wr(s+24,R[15],4); wr(s+28,psr()|al<<9|0x1000000,4); R[14]=0xFFFFFFF9u; R[15]=rd32(v*4)&~1u; act=v; if(R[13]<spmin)spmin=R[13]; }
static void leave(void){ u32 s=R[13]; R[0]=rd32(s); R[1]=rd32(s+4); R[2]=rd32(s+8); R[3]=rd32(s+12); R[12]=rd32(s+16); R[14]=rd32(s+20); R[15]=rd32(s+24); u32 p=rd32(s+28); N=p>>31; Z=p>>30&1; C=p>>29&1; V=p>>28&1; R[13]=s+32+(p>>9&1)*4; act=0; chk=1; }
/* 32-bit instructions a Cortex-M0 has: BL, MSR, MRS and the barriers. Anything else is what a real R3 would crash on. */
static void t32(u32 h,u32 l){ u32 pc=R[15]; if((h&0xf800)==0xf000&&(l&0xd000)==0xd000){ u32 S=h>>10&1,j1=l>>13&1,j2=l>>11&1,i1=!(j1^S),i2=!(j2^S); s32 off=(s32)((S?0xFF000000u:0)|i1<<23|i2<<22|(h&0x3ff)<<12|(l&0x7ff)<<1); R[14]=pc|1; R[15]=pc+off; return; }
  if((h&0xfff0)==0xf3e0){ u32 s=l&255; R[l>>8&15]=s<8?psr()|(act?act:0):s==8?R[13]:s==16?prim:0; return; } if((h&0xfff0)==0xf380){ u32 s=l&255; if(s==8)R[13]=R[h&15]&~3u; else if(s==16){ prim=R[h&15]&1; chk=1; } return; } if((h&0xfff0)==0xf3b0)return; bad(4,h<<16|l); }
X void irq(u32 n){ pend|=1u<<n; chk=1; }
static void poll(void){ chk=0; if(act||prim)return; for(int u=0;u<3;u++){ static const u32 b[3]={0x40050004,0x40150004,0x40154004}; if(qn(&rx[u])&&P4[(b[u]&0x1fffff)>>2]&1) pend|=1u<<(u==1?13:12); }
  u32 p=pend&en; if(!p)return; for(u32 i=0;i<32;i++) if(p>>i&1){ pend&=~(1u<<i); enter(16+i); return; } }
X void reset(u32 warm){ if(!warm){ for(u32 i=0;i<sizeof ram;i++)ram[i]=0x5a; } for(u32 i=0;i<0x80000;i++)P4[i]=0; for(u32 i=0;i<0x8000;i++)P5[i]=0; for(int i=0;i<3;i++)rx[i].r=rx[i].w=tx[i].r=tx[i].w=0; N=Z=C=V=it=prim=0; fault=rst=upd=lcdon=npx=oob=wdgap=spiviol=spicross=0; en=pend=act=chk=0; sn=scs=wip=0; lk=lkn=ibs=0; wdlast=now; for(int i=0;i<16;i++){ R[i]=0; cnt[i]=0; } R[13]=*(u32*)flash; R[15]=*(u32*)(flash+4)&~1u; spmin=R[13]; }
X u32 run(u32 max){ u32 n=0; const u32 skip=0; (void)skip;
  while(n<max){ if(R[15]>=0xFFFFFFF0u){ if(!act){ bad(6,R[15]); } else leave(); } if(chk)poll(); u32 pc=R[15]; if(pc>=0x20000){ bad(6,pc); faultpc=R[14]; ncyc=n; return 3; } if(rst){ ncyc=n; return 2; } if(R[13]<spmin)spmin=R[13]; n++;
    u32 h=*(u16*)(flash+pc); R[15]=pc+2; u32 inIT=it&15, go=1; if(inIT){ go=cond(it>>4); it=(it&7)?(it&0xe0)|(it<<1&31):0; }
    if(h>=0xE800){ u32 l=*(u16*)(flash+pc+2); R[15]=pc+4; if(go){ t32(h,l); if(fault){ faultpc=pc; ncyc=n; return 3; } } continue; }
    if(!go)continue; u32 a=h&7,b=h>>3&7,c=h>>6&7; int S=!inIT;
    switch(h>>11){
      case 0: case 1: case 2:{ u32 r=shi(R[b],h>>11,h>>6&31); if(!(h>>6&31)&&!(h>>11))shc=C; R[a]=r; if(S){ nz(r); C=shc; } break; }
      case 3: switch(h>>9&3){ case 0:R[a]=adc(R[b],R[c],0,S);break; case 1:R[a]=adc(R[b],~R[c],1,S);break; case 2:R[a]=adc(R[b],c,0,S);break; default:R[a]=adc(R[b],~c,1,S); } break;
      case 4: R[h>>8&7]=h&255; if(S)nz(h&255); break; case 5: adc(R[h>>8&7],~(h&255),1,1); break; case 6:{ u32 d=h>>8&7; R[d]=adc(R[d],h&255,0,S); break; } case 7:{ u32 d=h>>8&7; R[d]=adc(R[d],~(h&255),1,S); break; }
      case 8: if(!(h&0x400)){ u32 r; switch(h>>6&15){ case 0:r=R[a]&=R[b]; if(S)nz(r); break; case 1:r=R[a]^=R[b]; if(S)nz(r); break; case 2:case 3:case 4:case 7:{ u32 op=h>>6&15; r=sh(R[a],op==7?3:op-2,R[b]&255); R[a]=r; if(S){ nz(r); C=shc; } break; } case 5:R[a]=adc(R[a],R[b],C,S);break; case 6:R[a]=adc(R[a],~R[b],C,S);break; case 8:nz(R[a]&R[b]);break; case 9:R[a]=adc(~R[b],0,1,S);break; case 10:adc(R[a],~R[b],1,1);break; case 11:adc(R[a],R[b],0,1);break; case 12:r=R[a]|=R[b]; if(S)nz(r); break; case 13:r=R[a]=R[a]*R[b]; if(S)nz(r); break; case 14:r=R[a]&=~R[b]; if(S)nz(r); break; default:r=R[a]=~R[b]; if(S)nz(r); } }
        else { u32 d=a|(h>>4&8),m=h>>3&15,v=m==15?pc+4:R[m]; switch(h>>8&3){ case 0:{ u32 r=(d==15?pc+4:R[d])+v; if(d==15)R[15]=r&~1u; else R[d]=r; break; } case 1:adc(R[d],~v,1,1);break; case 2: if(d==15)R[15]=v&~1u; else R[d]=v; break; default: if(h&0x80)R[14]=(pc+2)|1; if(v>=0xFFFFFFF0u)R[15]=v&~1u; else bxw(v); } } break;
      case 9: R[h>>8&7]=rd32(((pc+4)&~3u)+(h&255)*4); break;
      case 10: case 11:{ u32 ad=R[b]+R[c]; switch(h>>9&7){ case 0:wr(ad,R[a],4);break; case 1:wr(ad,R[a],2);break; case 2:wr(ad,R[a],1);break; case 3:R[a]=(u32)(s8)rd8(ad);break; case 4:R[a]=rd32(ad);break; case 5:R[a]=rd16(ad);break; case 6:R[a]=rd8(ad);break; default:R[a]=(u32)(s16)rd16(ad); } break; }
      case 12: wr(R[b]+(h>>4&124),R[a],4); break; case 13: R[a]=rd32(R[b]+(h>>4&124)); break; case 14: wr(R[b]+(h>>6&31),R[a],1); break; case 15: R[a]=rd8(R[b]+(h>>6&31)); break; case 16: wr(R[b]+(h>>5&62),R[a],2); break; case 17: R[a]=rd16(R[b]+(h>>5&62)); break;
      case 18: wr(R[13]+(h&255)*4,R[h>>8&7],4); break; case 19: R[h>>8&7]=rd32(R[13]+(h&255)*4); break; case 20: R[h>>8&7]=((pc+4)&~3u)+(h&255)*4; break; case 21: R[h>>8&7]=R[13]+(h&255)*4; break;
      case 22: case 23: switch(h>>8&15){ case 0: if(h&128)R[13]-=(h&127)*4; else R[13]+=(h&127)*4; break; case 1:case 3:case 9:case 11: bad(4,h); break; case 2:{ u32 v=R[b]; R[a]=c==0||c==1?((h>>6&3)==0?(u32)(s16)v:(u32)(s8)v):(h>>6&3)==2?v&0xffff:v&255; break; }
          case 4: case 5:{ u32 L=h&0x1ff,k=0; for(int i=0;i<9;i++)k+=L>>i&1; u32 p=R[13]-4*k; R[13]=p; for(int i=0;i<8;i++) if(L>>i&1){ wr(p,R[i],4); p+=4; } if(L>>8)wr(p,R[14],4); break; } case 12: case 13:{ u32 p=R[13]; for(int i=0;i<8;i++) if(h>>i&1){ R[i]=rd32(p); p+=4; } if(h&256){ u32 v=rd32(p); p+=4; R[13]=p; if(v>=0xFFFFFFF0u)R[15]=v&~1u; else bxw(v); } else R[13]=p; break; }
          case 10:{ u32 v=R[b]; switch(h>>6&3){ case 0:R[a]=v>>24|(v>>8&0xff00)|(v<<8&0xff0000)|v<<24;break; case 1:R[a]=(v>>8&0xff00ff)|(v<<8&0xff00ff00u);break; case 3:R[a]=(u32)(s16)((v&255)<<8|(v>>8&255));break; default:bad(4,h); } break; } case 15: if(h&15)bad(4,h); break; case 6: if(h==0xb672)prim=1; else if(h==0xb662){ prim=0; chk=1; } break; default: bad(4,h); } break;
      case 24:{ u32 r=h>>8&7,p=R[r]; for(int i=0;i<8;i++) if(h>>i&1){ wr(p,R[i],4); p+=4; } R[r]=p; break; } case 25:{ u32 r=h>>8&7,p=R[r]; for(int i=0;i<8;i++) if(h>>i&1){ R[i]=rd32(p); p+=4; } if(!(h>>r&1))R[r]=p; break; }
      case 26: case 27:{ u32 k=h>>8&15; if(k>=14){ bad(4,h); break; } if(cond(k))R[15]=pc+4+(u32)((s32)(s8)(h&255)*2); break; }
      case 28: R[15]=pc+4+(u32)(((s32)(h<<21))>>20); break; default: bad(4,h); }
    if(fault){ faultpc=pc; ncyc=n; return 3; } }
  ncyc=n; return 0; }