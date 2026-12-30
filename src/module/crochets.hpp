#pragma once
// Tient un os du squelette dans la pose voulue, au moment ou le jeu refait tout le squelette (0x4DA5740 = remise au repos, 0x4DA4DB0 = calcul de tous les os).
#include <windows.h>
#include <tlhelp32.h>
#include <atomic>
#include <vector>
#include <cstdint>
#include <cstring>
namespace crochets{
struct Pose{std::atomic<void*>s{nullptr};std::atomic<uint32_t>seq{0};int b=0,m=0;float v[8]{};};
static Pose pose; static std::atomic<int> passes{0};
static uint8_t*jeu=nullptr; using F4=void*(*)(void*,void*,void*,void*);
struct Crochet{size_t rva;uint8_t octets[24];int n;uint8_t*pont=nullptr;};
static Crochet A{0x4DA5740,{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xEC,0x28,0x01,0,0},19};
static Crochet B{0x4DA4DB0,{0x56,0x57,0x48,0x83,0xEC,0x28,0x8B,0x81,0xD4,0x01,0,0,0x85,0xC0},14};
static bool mets(void*s,int&b){__try{float v[8];int m;uint32_t a;int essais=0;do{a=pose.seq.load(std::memory_order_acquire);b=pose.b;m=pose.m;memcpy(v,pose.v,32);std::atomic_thread_fence(std::memory_order_acquire);if(++essais>1000)return false;}while((a&1)||a!=pose.seq.load(std::memory_order_relaxed));
 int nb=*(int*)((uint8_t*)s+0x1D4),n=*(int*)((uint8_t*)s+0x1D8);auto d=*(uint8_t**)s;if(!d||b>=nb||m>=n||*(int16_t*)(d+(size_t)n*96+0x30+b*2)!=m)return false;
 memcpy(d+(size_t)m*48,v,16);memcpy(d+(size_t)m*48+16,v+4,12);passes.fetch_add(1,std::memory_order_relaxed);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
static void*apres(void*s,void*x,void*y,void*z){void*r=((F4)A.pont)(s,x,y,z);int b;if(s&&s==pose.s.load(std::memory_order_acquire)&&mets(s,b))((void(*)(void*,int))(jeu+0x4DA4E20))(s,b);return r;}
static void*avant(void*s,void*x,void*y,void*z){int b;if(s&&s==pose.s.load(std::memory_order_acquire))mets(s,b);return((F4)B.pont)(s,x,y,z);}
static void vise(void*s,int b,int m,const float*q,const float*p){pose.seq.fetch_add(1,std::memory_order_acq_rel);std::atomic_thread_fence(std::memory_order_release);pose.b=b;pose.m=m;memcpy(pose.v,q,16);memcpy(pose.v+4,p,12);pose.seq.fetch_add(1,std::memory_order_release);pose.s.store(s,std::memory_order_release);}
static void lache(){pose.s.store(nullptr,std::memory_order_release);}
// ecrit pendant que les autres fils sont arretes, aucun d'eux n'etant dans les octets changes
static bool ecrit(uint8_t*const*ou,const uint8_t(*quoi)[14],const int*lon,int k){std::vector<HANDLE>f;f.reserve(1024);HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);if(s==INVALID_HANDLE_VALUE)return false;THREADENTRY32 e{sizeof e};
 for(BOOL ok=Thread32First(s,&e);ok;ok=Thread32Next(s,&e))if(e.th32OwnerProcessID==GetCurrentProcessId()&&e.th32ThreadID!=GetCurrentThreadId())if(HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT,FALSE,e.th32ThreadID))f.push_back(h);CloseHandle(s);
 DWORD v[4];for(int i=0;i<k;i++)if(!VirtualProtect(ou[i],32,PAGE_EXECUTE_READWRITE,&v[i])){for(int j=0;j<i;j++)VirtualProtect(ou[j],32,v[j],&v[j]);for(auto h:f)CloseHandle(h);return false;}
 bool fait=false;for(int t=0;t<50&&!fait;t++){size_t n=0;bool libre=true;for(;n<f.size();n++){if(SuspendThread(f[n])==(DWORD)-1)continue;alignas(16)CONTEXT c;c.ContextFlags=CONTEXT_CONTROL;if(GetThreadContext(f[n],&c))for(int i=0;i<k;i++)if(c.Rip>=(uintptr_t)ou[i]&&c.Rip<(uintptr_t)ou[i]+lon[i])libre=false;}
  if(libre){for(int i=0;i<k;i++)memcpy(ou[i],quoi[i],14);fait=true;}for(auto h:f)ResumeThread(h);if(!fait)Sleep(1);}
 for(int i=0;i<k;i++){VirtualProtect(ou[i],32,v[i],&v[i]);FlushInstructionCache(GetCurrentProcess(),ou[i],32);}for(auto h:f)CloseHandle(h);return fait;}
static void saut(uint8_t*o,const void*a){o[0]=0xFF;o[1]=0x25;memset(o+2,0,4);memcpy(o+6,&a,8);}
static int etat_=0; // 1 pose, -1 impossible
static int pose_les(uint8_t*g){if(etat_)return etat_;etat_=-1;jeu=g;for(auto*c:{&A,&B})if(memcmp(g+c->rva,c->octets,c->n))return -1;auto p=(uint8_t*)VirtualAlloc(nullptr,0x1000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!p)return -1;
 int i=0;uint8_t q[2][14];uint8_t*ou[2];int lon[2];for(auto*c:{&A,&B}){c->pont=p+i*64;memcpy(c->pont,c->octets,c->n);saut(c->pont+c->n,g+c->rva+c->n);ou[i]=g+c->rva;lon[i]=c->n;saut(q[i],i?(void*)avant:(void*)apres);i++;}
 FlushInstructionCache(GetCurrentProcess(),p,0x1000);if(ecrit(ou,q,lon,2))etat_=1;return etat_;}
static void enleve(){lache();if(etat_!=1)return;uint8_t q[2][14];uint8_t*ou[2]={jeu+A.rva,jeu+B.rva};int lon[2]={A.n,B.n};memcpy(q[0],A.octets,14);memcpy(q[1],B.octets,14);if(ecrit(ou,q,lon,2)){etat_=0;Sleep(60);}} // le pont reste : un fil peut encore y etre
}
