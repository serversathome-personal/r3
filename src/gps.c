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
#define RELEASE_M (*(volatile int*)REL_ADDR)
#define BAN 0xB10Cu
#define BANS 0x74000u          /* owner-unlocked spots, kept apart so new sightings never push them out */
#define BAN_SLOTS 512u
#define BAN_M 800
#define WINDOW 30
#define TAG 0xA5
#define NEAR_M 120
#define BASE 0x70000u
#define SLOTS 1024u
#define MAGIC 0xA55Au
struct rec { u32 lat, lon; u16 f, d1, d2, magic; };
static int near_f(u32 a, u32 f){ int t = f<1500?5: f<2500?3:10; int d=(int)a-(int)f; return d<=t && -d<=t; }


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

static void delete_auto(void){
  for(u32 i=FIRST;i<NEXT;i++){
    if(i==FIRST||!(i&15)){ load_flags(i); wdt(); }
    if(is_live(i&15)){ u8 t; fl_rd(rec_addr(i)+10,&t,1); if(t==TAG) rec_drop(i); }
  }
  rec_first(); clear_active();
  for(u32 s=0;s<6;s++){ wdt(); fl_er(BASE+s*4096); }      /* sightings and the do-not-learn list */
}

static int blank_slot(const struct rec*r){ return r->magic==0xffff && r->f==0xffff && r->lat==0xffffffff && r->lon==0xffffffff; }
static int same_spot(const struct rec*r,u32 f,int radius){
  if(!near_f(r->f,f)) return 0;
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
static void kill(u32 i){ u16 z=0; fl_wr(BASE+i*16+14,&z,2); }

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
  u32 seen_only=f&0x1000;
  f&=0xfff; FREQ=(u16)f;
  if(!f){ delete_auto(); return; }
  if(FIX[0]!=1) return;
  volatile u8*a=ACT; int hit=0;
  for(u32 i=0;i<10;i++,a+=16) if(a[0]==1 && near_f(*(volatile u16*)(a+4),f)){ a[7]=1; hit=1; }
  if(hit||seen_only) return;
  struct rec r;
  for(u32 i=0;i<BAN_SLOTS;i++){             /* whole list first: an unlock always wins */
    if(!(i&63)) wdt();
    fl_rd(BANS+i*16,&r,16);
    if(r.magic==BAN && same_spot(&r,f,BAN_M)) return;
  }
  u32 day=today(), d1=day, d2=0xffff; int blank=-1;
  for(u32 i=0;i<SLOTS;i++){
    if(!(i&63)) wdt();
    fl_rd(BASE+i*16,&r,16);
    if(blank_slot(&r)){ if(blank<0) blank=(int)i; continue; }
    if(r.magic!=MAGIC || !same_spot(&r,f,LEARN_M)) continue;
    if(r.d1==day||r.d2==day) return;        /* one count per day */
    if(day-r.d1>WINDOW){                    /* first sighting too old (or clock went backwards): start over */
      kill(i);
      if(r.d2!=0xffff && day-r.d2<=WINDOW){ d1=r.d2; d2=day; }
      continue;
    }
    if(r.d2==0xffff){ u16 d=(u16)day; fl_wr(BASE+i*16+12,&d,2); return; }
    if(STORED>=480 || NACT>=10) return;     /* never push out a saved lockout */
    kill(i);
    save_lockout();
    { u8 t=TAG; fl_wr(rec_addr(NEXT-1u)+10,&t,1); }
    clear_last(); *(volatile u8*)(ACT+(NACT-1u)*16+7)=1;
    return;
  }
  r.lat=*(volatile u32*)(FIX+8); r.lon=*(volatile u32*)(FIX+12); r.f=(u16)f; r.d1=(u16)d1; r.d2=(u16)d2; r.magic=MAGIC;
  put(BASE,SLOTS,blank,&r);
}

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
  volatile u8*e=ACT;
  for(u32 i=0;i<10;i++,e+=16) if(e[0]==1){
    int y=lat_m(fsub(*(volatile u32*)(e+8),*(volatile u32*)(FIX+8)));
    int x=lon_m(fsub(*(volatile u32*)(e+12),*(volatile u32*)(FIX+12)),*(volatile u32*)(FIX+16));
    int d=dist_m(y,x);
    if(d<=NEAR_M) e[6]=1;
    if(d>RELEASE_M){ judge(e); *(volatile u16*)(e+6)=0; }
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
