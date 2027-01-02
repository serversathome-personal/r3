typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define FN(a) ((a)|1)
#define fsub   ((u32(*)(u32,u32))FN(0x558e))
#define lat_m  ((int(*)(u32))FN(0x6ca))
#define lon_m  ((int(*)(u32,u32))FN(0x748))
#define dist_m ((int(*)(int,int))FN(0x7c8))
#define fl_rd  ((void(*)(u32,void*,u32))FN(0x100e))
#define fl_wr  ((void(*)(u32,const void*,u32))FN(0x1196))
#define fl_er  ((void(*)(u32))FN(0xf6e))
#define wdt    ((void(*)(void))FN(0x212))
#define save_lockout ((void(*)(void))FN(0x280a))
#define manual_del   ((void(*)(void))FN(0x4d18))
#define manual_add   ((void(*)(void))FN(0x4cb8))
#define FREQ   (*(volatile u16*)0x20000068)
#define FIX    ((volatile u8*)0x2000054c)
#define STORED (*(volatile u16*)COUNT_ADDR)
#define NACT   (*(volatile u8*)0x20000067)
#define ACT    ((volatile u8*)0x20000624)
#define rec_base ((u32(*)(u32,u32))FN(0x2438))
#define rec_slot ((u32(*)(u32))FN(0x2414))
#define rec_drop ((void(*)(u32))FN(0x27d8))
#define rec_first ((void(*)(void))FN(0x278e))
#define load_flags ((void(*)(u32))FN(0x24be))
#define is_live ((int(*)(u32))FN(0x24f4))
#define clear_active ((void(*)(void))FN(0x1806))
#define stock_release ((void(*)(void))FN(0x3b36))
#define STORE (*(volatile u32*)0x20000040)
#define FIRST (*(volatile u16*)0x20000044)
#define NEXT  (*(volatile u16*)0x20000046)
/* Menu settings, sent by the UI chip every few seconds. Kept at the far end of the stack area, which stock clears at
   power-up and never gets near; without the key everything is at its default. */
#define CFG (*(volatile u32*)0x20000c00)
#define CFG_KEY 0x5e771e00u
#define SEEN (*(volatile u32*)0x20000c04)     /* bits 0-2 days heard for the latest signal, 3-4 a sequence number */
#define BAN 0xB10Cu
#define BANS 0x74000u          /* owner-unlocked spots, kept apart so new sightings never push them out */
#define BAN_SLOTS 512u
#define BAN_M 800
#define WINDOW 30
#define TAG 0xA5
#define NEAR_M 120
#define ASKED ((volatile u32*)0x20000c10)     /* the lockout the owner was asked about */
#define BASE 0x70000u
#define SLOTS 1024u
#define MAGIC 0xA55Au
struct rec { u32 lat, lon; u16 f, d1, d2, magic; };
static u32 cfg(void){ u32 v=CFG; return (v&~31u)==CFG_KEY?v&31u:0; }     /* bits 0-1 distance, 2-3 days (3 = learning off) */
/* same signal: X and K within 10 MHz, Ka 20. Must agree with TIGHT in the patcher, which narrows the stock checks */
static int near_f(u32 a, u32 f){ int t=f<3000?1:2, d=(int)a-(int)f; return d<=t && -d<=t; }
__attribute__((used)) int mute_m(void){ u32 d=cfg()&3; return d==1?600:d==2?200:400; }
__attribute__((used)) int release_m(void){ u32 d=cfg()&3; return d==1?675:d==2?250:475; }
static u32 need_days(void){ u32 d=cfg()>>2&3; return d==1?5:d==2?2:3; }


static u32 rec_addr(u32 i){ return rec_base(i,STORE)+rec_slot(i)*16+0x1f0; }
static u32 today(void){
  static const u16 cum[12]={0,31,59,90,120,151,181,212,243,273,304,334};
  u32 y=FIX[1], m=(FIX[2]-1u)&15; if(m>11) m=0;
  u32 d=y*365u+((y+3u)>>2)+cum[m]+FIX[3]+((m>1 && !(y&3))?1u:0u);
  if(FIX[4]<8) d--;                         /* new day starts 08:00 UTC, about 3 am Eastern */
  return d;                                  /* fits 16 bits: 2099 -> 36525 */
}
static void clear_last(void){ u32 n=NACT; if(n) *(volatile u16*)(ACT+(n-1)*16+6)=0; }
/* active entry spare bytes: [6]=passed close by, [7]=signal heard on this pass */

static void sweep(u32 one){            /* 0: every learned lockout, 1: the one the owner was asked about */
  for(u32 i=FIRST;i<NEXT;i++){
    if(i==FIRST||!(i&15)){ load_flags(i); wdt(); }
    if(is_live(i&15)){ union { u8 b[12]; u32 w[3]; } r; fl_rd(rec_addr(i),&r,12); if(one?r.w[0]==ASKED[0] && r.w[1]==ASKED[1] && r.b[10]!=TAG:r.b[10]==TAG) rec_drop(i); }
  }
  rec_first();
}
static void delete_auto(void){
  sweep(0); clear_active();
  for(u32 s=0;s<6;s++){ wdt(); fl_er(BASE+s*4096); }      /* sightings and the do-not-learn list */
}

static int blank_slot(const struct rec*r){ return r->magic==0xffff && r->f==0xffff && r->lat==0xffffffff && r->lon==0xffffffff; }
static int same_spot(const struct rec*r,int radius){
  int y=lat_m(fsub(r->lat,*(volatile u32*)(FIX+8))); if(y>radius||y<-radius) return 0;
  int x=lon_m(fsub(r->lon,*(volatile u32*)(FIX+12)),*(volatile u32*)(FIX+16)); if(x>radius||x<-radius) return 0;
  return dist_m(y,x)<=radius;
}
/* append to a ring of 4 KB sectors; the next sector is erased as soon as one fills, so blank space always follows */
static int put(u32 base,u32 slots,int blank,const struct rec*r){
  if(blank<0){ fl_er(base); blank=0; }
  fl_wr(base+(u32)blank*16,r,16);
  u32 n=((u32)blank+1)&(slots-1);
  if(!(n&255)){ wdt(); fl_er(base+n*16); }
  return (int)n;
}
static void seen(u32 n){ SEEN=((SEEN&24)+8&24)|n; }
static void kill(u32 i){ u16 z=0; fl_wr(BASE+i*16+14,&z,2); }

/* ---- habits: where each lockout's signal is usually heard, and how many passes it has been silent ----
   One 16-byte record per lockout, in a ring of its own; the newest wins. box: how far west, east, south and north of the
   lockout the signal has been heard, in steps of 8 m. */
struct hab { u32 lat, lon; u16 f; signed char box[4]; u8 st, magic; };       /* st: bits 0-1 passes heard (3 = enough to judge), 2-4 silent passes, 5 asked */
struct spot { u32 lat, lon; u16 f, last; signed char box[4], cur[4]; u8 st, fl; u16 pad; };   /* fl: 1 coming closer, 2 left the mute circle, 4 heard this time */
#define HABS 0x78000u
#define HAB_SLOTS 1024u
#define HAB_MAGIC 0x5C
#define SPOT ((volatile struct spot*)0x20000c20)    /* 11 of them, after our other words; the stack never comes near */
#define NSPOT 11
#define NOTE (*(volatile u16*)0x20000c08)     /* what the screen should add: 1 past usual, 2 too early, 3 drop mute? | amount << 2 | sequence << 7 */
#define NTTL (*(volatile u8*)0x20000c0a)      /* messages left to carry it */
#define NSEQ (*(volatile u8*)0x20000c0b)
#define EARS (*(volatile u8*)0x20000c0c)      /* something was heard since power-on, so silence means something */
#define FAR_M 1600
static int place(const volatile struct spot*h,int*p){       /* car, east and north of the lockout */
  p[0]=-lon_m(fsub(h->lon,*(volatile u32*)(FIX+12)),*(volatile u32*)(FIX+16)); p[1]=-lat_m(fsub(h->lat,*(volatile u32*)(FIX+8))); return dist_m(p[1],p[0]);
}
static volatile struct spot*spot_of(volatile u8*e){
  for(u32 i=0;i<NSPOT;i++) if(SPOT[i].f && SPOT[i].lat==*(volatile u32*)(e+8) && SPOT[i].lon==*(volatile u32*)(e+12)) return SPOT+i;
  return 0;
}
static void say(u32 kind,u32 v){ if(v>31) v=31; NOTE=(u16)(kind|v<<2|(NSEQ&7)<<7); NTTL=4; }
static void fresh(volatile struct spot*h){ for(u32 i=0;i<4;i++) h->cur[i]=i&1?-127:127; h->fl=0; h->last=0xffff; }
static void hab_load(volatile struct spot*h){
  struct hab r; h->st=0;
  for(u32 i=0;i<HAB_SLOTS;i++){ if(!(i&63)) wdt(); fl_rd(HABS+i*16,&r,16); if(r.magic==HAB_MAGIC && r.lat==h->lat && r.lon==h->lon){ h->st=r.st; for(u32 k=0;k<4;k++) h->box[k]=r.box[k]; } }
}
static void hab_save(volatile struct spot*h){
  struct hab r; int blank=-1; u16 z=0;
  for(u32 i=0;i<HAB_SLOTS;i++){
    if(!(i&63)) wdt(); fl_rd(HABS+i*16,&r,16);
    if(blank_slot((struct rec*)&r)){ if(blank<0) blank=(int)i; } else if(r.magic==HAB_MAGIC && r.lat==h->lat && r.lon==h->lon) fl_wr(HABS+i*16+14,&z,2);
  }
  r.lat=h->lat; r.lon=h->lon; r.f=h->f; for(u32 k=0;k<4;k++) r.box[k]=h->box[k]; r.st=h->st; r.magic=HAB_MAGIC; put(HABS,HAB_SLOTS,blank,(struct rec*)&r);
}
/* The screen chip reports this signal right now. Returns how far outside its usual area that is, in metres */
static int heard_at(volatile struct spot*h){
  int p[2], o[2]; place(h,p);
  for(u32 i=0;i<2;i++){
    int lo=h->box[2*i]*8, hi=h->box[2*i+1]*8, v=p[i]>>3; o[i]=p[i]<lo?lo-p[i]:p[i]>hi?p[i]-hi:0;
    if(!(h->fl&2)){ if(v<h->cur[2*i]) h->cur[2*i]=(signed char)v; if(v+1>h->cur[2*i+1]) h->cur[2*i+1]=(signed char)(v+1); }
  }
  h->fl|=4; if((h->st&3)!=3) return h->fl&2?FAR_M:0;       /* not known well enough: no opinion, and none from others while it is near */
  return dist_m(o[1],o[0]);
}
/* leaving the mute circle: what this pass adds to the habits */
static void pass_done(volatile struct spot*h,u32 heard,u32 close,u32 manual){
  u32 st=h->st, n=st&3, was=st, grew=0;
  if(heard){
    if(h->fl&4) for(u32 i=0;i<4;i++){
      int b=h->box[i], c=h->cur[i], d=c-b; if(!n){ h->box[i]=(signed char)c; continue; }
      if(i&1 ? d>1 : d<-1){ if(n==3){ if(d>8) d=8; if(d<-8) d=-8; } h->box[i]=(signed char)(b+d); grew=1; }      /* once known, it widens by at most 64 m a pass */
    }
    if(h->fl&4 && n<3) n++; st=n;
  }
  else if(close && manual && EARS && (st>>2&7)<5){ st+=4; if((st>>2&7)==5 && !(st&32)){ st|=32; ASKED[0]=h->lat; ASKED[1]=h->lon; NSEQ++; say(3,5); } }
  if(st!=was || grew){ h->st=(u8)st; hab_save(h); }
}
static void heard_all(u32 f){          /* and for lockouts just left behind, where the alert has its sound back */
  int least=FAR_M; u32 kind=0; EARS=1;
  for(u32 i=0;i<NSPOT;i++) if(SPOT[i].f && near_f(SPOT[i].f,f)){ int o=heard_at(SPOT+i); if(o<least){ least=o; kind=SPOT[i].fl&1?2:1; } }
  if(kind && least>60) say(kind,(u32)least*2185>>16);      /* in steps of 30 m */
}

__attribute__((used)) void add_hook(void){ manual_add(); clear_last(); }

static void ban_here(void){
  u32 f=FREQ; if(FIX[0]!=1 || f<1000 || f>3700) return;
  struct rec r; int blank=-1;
  for(u32 i=0;i<BAN_SLOTS;i++){ if(!(i&63)) wdt(); fl_rd(BANS+i*16,&r,16); if(blank_slot(&r)){ blank=(int)i; break; } }
  r.f=(u16)f; r.d1=r.d2=0; r.magic=BAN;
  volatile u8*a=ACT;
  for(u32 i=0;i<10;i++,a+=16) if(a[0]==1 && near_f(*(volatile u16*)(a+4),f)){      /* every lockout being unlocked */
    r.lat=*(volatile u32*)(a+8); r.lon=*(volatile u32*)(a+12); blank=put(BANS,BAN_SLOTS,blank,&r); }
  r.lat=*(volatile u32*)(FIX+8); r.lon=*(volatile u32*)(FIX+12); put(BANS,BAN_SLOTS,blank,&r);   /* and the car */
}

/* The UI's own messages travel as "unlock" with a frequency no lockout can have, so a GPS chip
   still running stock code finds nothing to unlock and ignores them. */
__attribute__((used)) void del_dispatch(void){
  u32 f=FREQ;
  if(!(f&0x2000)){ ban_here(); manual_del(); return; }
  if((f&0x3fc0)==0x3040){ CFG=CFG_KEY|(f&31); return; }      /* settings */
  if((f&0x3fff)==0x3080){ if(ASKED[0]){ sweep(1); ASKED[0]=0; } return; }      /* the owner said: drop it */
  u32 seen_only=f&0x1000;
  f&=0xfff; FREQ=(u16)f;
  if(!f){ delete_auto(); return; }
  if(FIX[0]!=1) return;
  heard_all(f);
  volatile u8*a=ACT; int hit=0;
  for(u32 i=0;i<10;i++,a+=16) if(a[0]==1 && near_f(*(volatile u16*)(a+4),f)){ a[7]=1; hit=1; }
  if(hit||seen_only) return;
  struct rec r;
  for(u32 i=0;i<BAN_SLOTS;i++){             /* whole list first: an unlock always wins */
    if(!(i&63)) wdt();
    fl_rd(BANS+i*16,&r,16);
    if(r.magic==BAN && near_f(r.f,f) && same_spot(&r,BAN_M)) return;
  }
  if((cfg()>>2&3)==3) return;                /* learning is off */
  u32 day=today(), first=day, more=0xffff, count=1; int blank=-1;
  for(u32 i=0;i<SLOTS;i++){
    if(!(i&63)) wdt();
    fl_rd(BASE+i*16,&r,16);
    if(blank_slot(&r)){ if(blank<0) blank=(int)i; continue; }
    if(r.magic!=MAGIC || !near_f(r.f,f) || !same_spot(&r,LEARN_M)) continue;
    /* days so far: the first, then up to three more. New records pack those as 5-bit offsets, 31 = not yet;
       records from builds up to 4 hold one plain day number, which has its top bit clear until 2089. */
    u32 d[5], n=0, k, live=0, today_in=0; d[n++]=r.d1;
    if(r.d2&0x8000){ for(k=0;k<15;k+=5){ u32 o=r.d2>>k&31; if(o!=31) d[n++]=r.d1+o; } }
    else d[n++]=r.d2;
    for(k=0;k<n;k++){ if(d[k]==day) today_in=1; if(day-d[k]<=WINDOW) d[live++]=d[k]; }     /* forget old ones, and any from the future */
    count=today_in?live:live+1;             /* days heard, today included */
    if(count>=need_days()){
      if(STORED>=480 || NACT>=10) return;   /* never push out a saved lockout */
      kill(i);
      save_lockout();
      { u8 t=TAG; fl_wr(rec_addr(NEXT-1u)+10,&t,1); }
      clear_last(); *(volatile u8*)(ACT+(NACT-1u)*16+7)=1;
      return;
    }
    if(today_in){ seen(count); return; }    /* one count per day */
    if(live==n && r.d2&0x8000){             /* room in the same record: writing only clears bits */
      u16 v=(u16)(r.d2&~((31u^(day-r.d1))<<(5*(n-1)))); fl_wr(BASE+i*16+12,&v,2); seen(count); return;
    }
    kill(i);                                /* otherwise start a fresh record with what is left */
    if(live){ first=d[0]; more=0xffff; d[live++]=day; for(k=1;k<live && k<4;k++) more&=~((31u^(d[k]-first))<<(5*(k-1))); }
  }
  r.lat=*(volatile u32*)(FIX+8); r.lon=*(volatile u32*)(FIX+12); r.f=(u16)f; r.d1=(u16)first; r.d2=(u16)more; r.magic=MAGIC;
  put(BASE,SLOTS,blank,&r); seen(count);
}

/* Two spare parts of the once-a-second status message to the screen chip, both ignored by stock:
   bit 5 of each active lockout's upper frequency byte = learned, and 5 bits beside the altitude = SEEN. */
__attribute__((used)) u32 list_c(u32 f,u32 i){
  volatile u8*e=ACT+i*16; u8 t=0;
  fl_rd(rec_addr(*(volatile u16*)(e+2))+10,&t,1);
  return (f>>7&31)|(t==TAG?32:0)|(NOTE>>i&1)<<6;
}
__attribute__((used)) u32 note_c(u32 i){ return (NOTE>>i&1)<<6; }                 /* empty places in the list carry their bit too */
__attribute__((used)) u32 alt_c(u32 h){ if(NTTL) NTTL--; else NOTE=0; return (h>>14&3)|(SEEN&31)<<2; }
/* ---- is the sun up? ---- Whole numbers only. Angles are 32-bit, 2^32 = one turn, so they wrap by themselves.
   The sun's place among the stars, turned by the rotation of the earth to where the car is. */
static int sn(u32 a){                      /* sine, 16384 = 1 */
  int z=(int)(a<<2>>18), y; if(a>>30&1) z=16384-z;
  y=z*z>>14; y=51472-(y*(21024-(y*2320>>14))>>14); y=z*(y>>1)>>14; return a>>31?-y:y;
}
#define cs(a) sn((a)+0x40000000u)
static u32 turn(u32 f){                    /* degrees in floating point to an angle; 1/256 degree is 46603 */
  u32 s=142-(f>>23&255), v=s>23?0:((f&0x7fffff)|0x800000)>>s; v*=46603u; return f>>31?0-v:v;
}
__attribute__((used)) u32 sun_up(void){    /* from sunrise to sunset, the upper edge of the sun at the horizon. Within about 3 minutes of an almanac, 5 in Alaska */
  static const u16 cum[12]={0,31,59,90,120,151,181,212,243,273,304,334};
  u32 y=FIX[1], m=(FIX[2]-1u)&15, t=FIX[4]*60u+FIX[5]; if(m>11) m=0;
  u32 d=y*365u+((y+3u)>>2)+cum[m]+FIX[3]-1u+((m>1 && !(y&3))?1u:0u);      /* since 2000 began */
  u32 g=0xfde4464eu+d*11758670u+t*8166u, l=0xc7167815u+d*11759232u+t*8166u+(u32)(sn(g)*1394+sn(2*g)*15);
  u32 h=0x471694e6u+d*11759231u+t*2990782u+turn(*(volatile u32*)(FIX+12)), a=turn(*(volatile u32*)(FIX+8));
  int q=sn(l), e=cs(a)*((cs(l)*cs(h)+(q*15032>>14)*sn(h))>>14)+sn(a)*(q*6517>>14);
  return e>-3902515;                       /* -0.833 degrees */
}
#define PART (*(volatile u8*)0x20000c0d)
#define HOLD (*(volatile u16*)0x20000c0e)
/* five more spare bits of that message; only filled in with a GPS fix. Bits 2-3: the sun. Bits 4-6: the number of saved
   lockouts, two bits at a time from the top, bit 6 marking the first piece */
__attribute__((used)) u32 sun_c(u32 v){
  u32 p=PART; if(p>4) p=0; if(!p) HOLD=STORED; PART=(u8)(p+1);
  return v|(sun_up()?4:8)|(HOLD>>(8-2*p)&3)<<4|(p?0:64);
}
__asm__(".section .text.stub4,\"ax\",%progbits\n.syntax unified\n.thumb\n.global sun_hook\n.thumb_func\nsun_hook:\n adds r0,r0,r1\n push {r4,lr}\n bl sun_c\n ldr r1,=0x200007c4\n pop {r4,pc}\n .pool\n");
__asm__(".section .text.stub3,\"ax\",%progbits\n.syntax unified\n.thumb\n"
".global list_hook\n.thumb_func\nlist_hook:\n mov r1,r5\n push {r4,lr}\n bl list_c\n pop {r4,pc}\n"
".global note_hook\n.thumb_func\nnote_hook:\n mov r0,r5\n push {r4,lr}\n bl note_c\n ldr r1,=0x200007c4\n pop {r4,pc}\n .pool\n"
".global alt_hook\n.thumb_func\nalt_hook:\n push {r1,lr}\n bl alt_c\n pop {r1,pc}\n");

static void judge(volatile u8*e){
  u32 heard=e[7], close=e[6], i=*(volatile u16*)(e+2);
  if(!heard && !close) return;
  union { u8 b[16]; u32 w[4]; u16 h[8]; } r;
  u32 at=rec_addr(i);
  { u16 fl; fl_rd(rec_base(i,STORE)+rec_slot(i)*2+0x10,&fl,2); if(fl!=0xff00) return; }   /* already deleted */
  fl_rd(at,&r,16);
  if(r.b[10]!=TAG || r.h[4]!=*(volatile u16*)(e+4) || r.w[0]!=*(volatile u32*)(e+8) || r.w[1]!=*(volatile u32*)(e+12)) return;
  if(heard){                                /* X/K: a good pass forgives a miss. Ka: misses always count */
    if(r.h[4]<3300) for(u32 k=11;k<16;k++) if(r.b[k]!=0xff && r.b[k]&0x80){ u8 v=r.b[k]&0x7f; fl_wr(at+k,&v,1); }
    return;
  }
  u32 d=(today()&63)|0x80;             /* never 0xFF */
  u32 slot=0;
  for(u32 k=11;k<16;k++){
    if(r.b[k]==0xff){ if(!slot) slot=k; continue; }
    if(r.b[k]==d) return;                   /* already counted today */
    if(r.b[k]&0x80){ slot=0; break; }       /* second miss */
  }
  if(slot){ u8 v=(u8)d; fl_wr(at+slot,&v,1); return; }
  rec_drop(i); if(i==FIRST) rec_first();
}

__attribute__((used)) void release_hook(void){
  volatile u8*e=ACT; volatile struct spot*h;
  for(u32 i=0;i<NSPOT;i++){ h=SPOT+i; if(h->f){ int p[2]; u32 d=(u32)place(h,p); if(d>FAR_M) h->f=0; else { h->fl=(u8)((h->fl&6)|(d<h->last)); h->last=(u16)d; } } }
  for(u32 i=0;i<10;i++,e+=16) if(e[0]==1){
    h=spot_of(e);
    if(!h){ for(h=SPOT;h<SPOT+NSPOT-1 && h->f && !(h->fl&2);h++){} h->lat=*(volatile u32*)(e+8); h->lon=*(volatile u32*)(e+12); h->f=*(volatile u16*)(e+4); fresh(h); hab_load(h); }
    else if(h->fl&2) fresh(h);
    int y=lat_m(fsub(*(volatile u32*)(e+8),*(volatile u32*)(FIX+8)));
    int x=lon_m(fsub(*(volatile u32*)(e+12),*(volatile u32*)(FIX+12)),*(volatile u32*)(FIX+16));
    int d=dist_m(y,x);
    if(d<=NEAR_M) e[6]=1;
    if(d>release_m()){ u8 t; fl_rd(rec_addr(*(volatile u16*)(e+2))+10,&t,1); pass_done(h,e[7],e[6],t!=TAG); h->fl|=2; judge(e); *(volatile u16*)(e+6)=0; }
  }
  stock_release();
}

/* stock compaction copies 10 of 16 bytes; carry the tag and miss log across too */
__attribute__((used)) void compact_c(u32 dst,const void*buf,u32 n,u32 src){
  u8 x[6]; fl_wr(dst,buf,n);
  fl_rd(rec_addr(src)+10,x,6);
  if(x[0]==TAG) fl_wr(dst+10,x,6);
}
__asm__(".section .text.stub,\"ax\",%progbits\n.syntax unified\n.thumb\n.global compact_hook\n.thumb_func\ncompact_hook:\n mov r3,r4\n push {r4,lr}\n bl compact_c\n pop {r4,pc}\n");

/* Radius checks. Each replaces a compare and branch: returning normally runs the branch after it, returning 2 bytes on skips it. */
__asm__(".section .text.stub2,\"ax\",%progbits\n.syntax unified\n.thumb\n"
".global mute_r1\n.thumb_func\nmute_r1:\n mov r0,r1\n"
".global mute_r0\n.thumb_func\nmute_r0:\n push {r1,r4,lr}\n mov r4,r0\n bl mute_m\n b 1f\n"
".global delete_r1\n.thumb_func\ndelete_r1:\n mov r0,r1\n"
".global delete_r0\n.thumb_func\ndelete_r0:\n push {r1,r4,lr}\n mov r4,r0\n bl release_m\n"
"1: cmp r4,r0\n bgt 3f\n"
"2: ldr r0,[sp,#8]\n adds r0,#2\n str r0,[sp,#8]\n"
"3: pop {r1,r4,pc}\n"
".global release_r6\n.thumb_func\nrelease_r6:\n push {r1,r4,lr}\n bl release_m\n cmp r6,r0\n bgt 2b\n b 3b\n");
