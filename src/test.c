#define LIVE
#define main helper_main
#include "jx_street_trash_godmode.c"
#undef main
#define SET(a,t,x) (*(t*)(a)=(x))
#define TEST(e) do{if(!(e)){printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
static void cls(Addr off,Addr tag){
 SET(program+off+16,Addr,tag);
 SET(program+off+0x50,Addr,program);
}
int main(void){
 game=GetCurrentProcess(); copy=malloc(ARENA);
 Addr base=(Addr)VirtualAlloc(NULL,ARENA,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
 program=(Addr)VirtualAlloc(NULL,0x100000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
 TEST(base && program && copy);
 Addr r=base+256,p=base+1024,h=base+2048;
 SET(program+16,U32,SURVIVOR);
 cls(ROOT_CLASS,0x84be93cb0f358d93ULL);
 cls(PLAYER_CLASS,0xb758940ba8bbb827ULL);
 cls(HEALTH_CLASS,0xbf9d9ff248177e6aULL);
 SET(r,Addr,program+ROOT_CLASS);SET(r+16,U32,SURVIVOR);
 SET(p,Addr,program+PLAYER_CLASS);SET(h,Addr,program+HEALTH_CLASS);
 SET(p+0x40,Addr,h);SET(r+0x70,Addr,h);SET(h+16,Addr,base+4096);
 SET(h+0x34,float,100);SET(h+76,float,100);SET(h+80,float,65);
 Addr round=base+12000,timer=base+13000,tclass=base+14000;
 Addr mgr=base+15000,ctx=base+16000,sess=base+17000,events=base+18000;
 Addr list=base+19000,component=base+20000,owner=base+21000,sw=base+22000;
 SET(r+8,Addr,ctx);SET(round+8,Addr,ctx);SET(p+96,Addr,round);
 SET(p+16,Addr,mgr);SET(mgr+40,Addr,p);
 SET(sess,Addr,program+0xa8db0);SET(sess+8,Addr,round);SET(sess+24,Addr,events);
 SET(events+8,Addr,list);SET(list+48,Addr,component);
 SET(p+0x90,Addr,base+23000);SET(base+23008,Addr,owner);
 SET(component,Addr,base+24000);SET(base+24016,Addr,0x90c9eb514c990a47ULL);
 SET(component+8,Addr,owner);SET(component+24,Addr,sw);
 for(int j=0;j<2;j++){
    Addr cb=base+25000+128*j;SET(component+32+8*j,Addr,cb);
    SET(cb+32,Addr,program);SET(cb+24,U32,j?0x3ebc3:0x3ebcf);
 }
 SET(sw,Addr,tclass);SET(sw+8,U32,1);SET(sw+12,U32,15781726);
 keys(1,0,0,0);keys(0,0,0,0);TEST(god_enabled);
 keys(1,0,0,1);keys(1,0,0,1);TEST(!god_enabled && freeze_requested);
 TEST(locate()==1 && *(float*)(h+80)==65);
 keys(0,0,0,1);keys(1,0,0,1);keys(0,0,0,1);
 TEST(locate()==2 && *(float*)(h+76)==300 && *(float*)(h+80)==300);
 SET(h+80,float,50); // A 250 HP hit.
 TEST(refill()==2 && *(float*)(h+80)==300);
 SET(h+76,float,325);
 TEST(refill()==2 && *(float*)(h+76)==375 && *(float*)(h+80)==375);
 keys(1,0,0,1);keys(0,0,0,1);
 TEST(refill()==1 && *(float*)(h+76)==125 && *(float*)(h+80)==125);
 keys(1,0,0,1);keys(0,0,0,1);
 TEST(refill()==2 && *(float*)(h+76)==375);
 SET(h+76,float,100);SET(h+80,float,100);
 TEST(refill()==2 && *(float*)(h+76)==300);
 puts("PASS 3x HP, 250 damage, additive upgrade, disable, re-enable, new round");
 TEST(refill()==1);
 SET(h+76,float,125);SET(h+80,float,30);
 TEST(refill()==2 && *(float*)(h+80)==375);
 SET(h+80,float,0);TEST(refill()==1 && *(float*)(h+80)==0);
 SET(h+80,float,40);SET(p+64,Addr,base+8192);
 TEST(!refill() && *(float*)(h+80)==40);
 memcpy((void*)(base+8192),(void*)h,96);SET(r+112,Addr,0);
 TEST(locate()==2 && *(float*)(base+8192+80)==375 && *(float*)(h+80)==40);
 Addr rate=base+30000;
 cls(RATE_CLASS,RATE_TAG);
 SET(rate,Addr,program+RATE_CLASS);SET(rate+16,Addr,base+4096);
 SET(rate+24,float,1.125f);
 TEST(fire_rate() && fire_rate() && *(float*)(rate+24)==4.5f);
 keys(0,0,1,0);keys(0,0,0,1);TEST(rapid);
 SET(rate+24,float,4.625f);
 TEST(fire_rate() && *(float*)(rate+24)==5);
 memcpy((void*)(rate+128),(void*)rate,32);SET(rate,Addr,0);rate+=128;
 TEST(fire_rate() && *(float*)(rate+24)==5);
 keys(0,0,1,1);keys(0,0,1,1);keys(0,0,0,1);
 TEST(!rapid && fire_rate() && *(float*)(rate+24)==1.25f);
 keys(0,0,1,1);keys(0,0,0,1);
 TEST(rapid && fire_rate() && *(float*)(rate+24)==5);
 SET(rate+24,float,1);TEST(fire_rate() && *(float*)(rate+24)==4);
 SET(rate+16,Addr,base+4097);SET(rate+24,float,1);
 TEST(!fire_rate() && *(float*)(rate+24)==1);
 puts("PASS rapid fire, focus, upgrades, relocation, release, reset and owner mismatch");
 U32 now=16700989;
 clock_addr=(Addr)&now;
 cls(ROUND_CLASS,0x42021901cba1fd1fULL);
 SET(p+0x60,Addr,round);SET(round,Addr,program+ROUND_CLASS);
 SET(round+0x70,Addr,timer);SET(round+0x80,U32,15781747);
 SET(timer,Addr,tclass);SET(tclass+16,Addr,0xae6f955df5893d4bULL);
 SET(timer+8,U32,1);SET(timer+12,U32,15781747);SET(timer+20,U32,ROUND_MS);
 TEST(countdown() && !holding);
 now+=100758;
 TEST(countdown() && !holding && *(U32*)(timer+12)==15781747);
 now+=1;
 TEST(countdown() && holding && frozen_ms==59999);
 for(int i=0;i<44000;i++){
   now+=27;
   TEST(countdown() && now-*(U32*)(timer+12)==ROUND_MS-59999);
   TEST(now-*(U32*)(round+128)==ROUND_MS-59999);
   TEST(now-*(U32*)(sw+12)==ROUND_MS-59978);
 }
 U32 previous=*(U32*)(timer+12);
 keys(0,1,0,1);keys(0,1,0,1);TEST(god_enabled && !freeze_requested);keys(0,0,0,1);now+=3500;
 TEST(!countdown() && *(U32*)(timer+12)==previous);
 keys(0,1,0,1);keys(0,0,0,1);
 TEST(countdown() && frozen_ms==56499);
 SET(timer+20,U32,30000);now+=15;
 TEST(!countdown() && *(U32*)(timer+12)==previous);
 TEST(*(U32*)(round+0x80)==previous);
 SET(timer+20,U32,ROUND_MS);SET(sw+20,U32,5000);
 TEST(!countdown() && *(U32*)(timer+12)==previous);
 SET(sw+20,U32,0);SET(sw+12,U32,now-21);
 SET(round+128,U32,now);SET(timer+12,U32,now);
 TEST(countdown() && !holding);
 puts("PASS freeze, resume, re-freeze and unrelated timer exclusion");
 SET(r+16,U32,123);TEST(!refill() && !locate());
 puts("PASS initial refill, full, max upgrade, zero, mismatch, relocation, script exit");
 return 0;
}

