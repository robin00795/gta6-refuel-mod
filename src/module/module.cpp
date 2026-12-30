#define _CRT_SECURE_NO_WARNINGS
// Plein d'essence : prendre le pistolet a la pompe, tirer le tuyau (vraie corde du jeu), remplir, raccrocher.
#include <string>
#include "manette_ps.hpp"
#include "crochets.hpp"
#include <windows.h>
#include <xaudio2.h>
#include <vise.hpp>
#include <vise_game.hpp>
#include <filesystem>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdarg>
#include <cstring>
namespace G=vise::game; namespace NN=vise::natives; using H=vise::NativeHandle; using V=vise::Vec3;
static V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} static V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};} static V operator*(V a,float k){return{a.x*k,a.y*k,a.z*k};}
static float L(V a){return std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);} static float L2(V a){return std::sqrt(a.x*a.x+a.y*a.y);}
static V X(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct M3{V x,y,z;V operator*(V v)const{return x*v.x+y*v.y+z*v.z;}};
static V euler(const M3&m){return{std::asin(std::clamp(m.y.z,-1.f,1.f)),std::atan2(-m.x.z,m.z.z),std::atan2(-m.y.x,m.y.y)};} // Rz Rx Ry
static constexpr float RD=G::kDegToRad;

static vise::Host hote{nullptr}; static vise_handle_t tick_h{}; static std::filesystem::path dossier; static HMODULE moi;
static void dit(const char*f,...){char b[600];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);SYSTEMTIME t;GetLocalTime(&t);
 if(FILE*o=_wfopen((dossier/L"plein_essence.log").c_str(),L"a")){fprintf(o,"%02d:%02d:%02d.%03d %s\n",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,b);fclose(o);}}

// ---- reglages, relus en jeu ----
struct Reg{float longueur=5,gris_tuyau=.12f,portee_pompe=1.7f,portee_trappe=1.5f,duree_plein=45,duree_mini=3,volume=.45f,mx=.0411f,my=-.1207f,mz=-.0779f,rx=9.98f,ry=-110.89f,rz=85.82f,enfonce=.09f,penche=15,t_prise=.7f,d_prise=1.5f,t_met=.8f,d_met=1.3f,t_raccroche=.8f,d_raccroche=1.4f,jet_taille=1.8f,flaque=.5f,retard=.15f,compteur_x=.5f,compteur_y=.88f,doigts=62,fuite=20;int jet=1,compteur=1,trappe=1,bras=1,actif=1,gestes=1,prise_jeu=1,cache_tuyau=1,corde=1;}R;
static bool fr_=true;static const char*T_(const char*f,const char*e){return fr_?f:e;}
static FILETIME reg_t{};
static bool lis_reg(){auto f=dossier/L"plein_essence.ini";WIN32_FILE_ATTRIBUTE_DATA a;if(!GetFileAttributesExW(f.c_str(),GetFileExInfoStandard,&a)||!CompareFileTime(&a.ftLastWriteTime,&reg_t))return false;reg_t=a.ftLastWriteTime;
 auto l=[&](const wchar_t*k,float d,float mi,float ma){wchar_t b[64];GetPrivateProfileStringW(L"plein",k,L"",b,64,f.c_str());wchar_t*e;float v=wcstof(b,&e);return e==b||!std::isfinite(v)?d:std::clamp(v,mi,ma);};Reg d;
 {wchar_t b[16];GetPrivateProfileStringW(L"plein",L"langue",L"auto",b,16,f.c_str());fr_=!_wcsnicmp(b,L"fr",2)||(_wcsnicmp(b,L"en",2)&&PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_FRENCH);}
 #define P(n,mi,ma) R.n=l(L#n,d.n,mi,ma)
 P(longueur,2.5f,12);P(gris_tuyau,0,1);P(portee_pompe,.8f,4);P(portee_trappe,.6f,4);P(duree_plein,2,120);P(duree_mini,0,30);P(volume,0,1);P(mx,-1,1);P(my,-1,1);P(mz,-1,1);P(rx,-360,360);P(ry,-360,360);P(rz,-360,360);P(enfonce,-.3f,.4f);P(penche,-60,80);P(t_prise,0,5);P(d_prise,.1f,8);P(t_met,0,5);P(d_met,.1f,8);P(t_raccroche,0,5);P(d_raccroche,.1f,8);P(jet_taille,.3f,6);P(flaque,.1f,3);P(retard,0,3);P(doigts,0,95);P(fuite,0,120);P(compteur_x,.05f,.95f);P(compteur_y,.05f,.97f);R.jet=l(L"jet",1,0,1)>.5f;R.prise_jeu=l(L"prise_jeu",1,0,1)>.5f;R.bras=l(L"bras",1,0,1)>.5f;R.compteur=l(L"compteur",1,0,1)>.5f;R.trappe=l(L"trappe",1,0,1)>.5f;
 R.actif=l(L"actif",1,0,1)>.5f;R.gestes=l(L"gestes",1,0,1)>.5f;R.corde=l(L"corde",1,0,1)>.5f;R.cache_tuyau=l(L"cache_tuyau",1,0,1)>.5f;return true;}

// ---- sons ----
struct Son{std::vector<BYTE>d;WAVEFORMATEX f{};}; static Son sons[8]; static IXAudio2*xa; static IXAudio2MasteringVoice*xm; static IXAudio2SourceVoice*vx[8]; static bool son_essaye;
static const wchar_t*noms[8]={L"decroche.wav",L"raccroche.wav",L"coule.wav",L"clac.wav",L"trappe_ouvre.wav",L"trappe_ferme.wav",L"arrache.wav",L"coule.wav"};
static void son_init(){if(son_essaye)return;son_essaye=true;if(FAILED(XAudio2Create(&xa))||FAILED(xa->CreateMasteringVoice(&xm))){dit("son : pas de sortie audio");xa=nullptr;return;}
 for(int i=0;i<8;i++){FILE*o=_wfopen((dossier/L"plein_essence"/noms[i]).c_str(),L"rb");if(!o){dit("son : %ls manque",noms[i]);continue;}std::vector<BYTE>b(4<<20);b.resize(fread(b.data(),1,b.size(),o));fclose(o);
  if(b.size()<44||memcmp(b.data(),"RIFF",4))continue;for(size_t p=12;p+8<=b.size();){DWORD n;memcpy(&n,&b[p+4],4);if(n>b.size()-p-8)break;if(!memcmp(&b[p],"fmt ",4)&&n>=16)memcpy(&sons[i].f,&b[p+8],16);if(!memcmp(&b[p],"data",4))sons[i].d.assign(b.begin()+p+8,b.begin()+p+8+n);p+=8+n+(n&1);}
  if(sons[i].f.wFormatTag!=1||sons[i].d.empty()||FAILED(xa->CreateSourceVoice(&vx[i],&sons[i].f)))vx[i]=nullptr;}}
static void son(int i){son_init();if(!vx[i])return;vx[i]->Stop();vx[i]->FlushSourceBuffers();XAUDIO2_BUFFER b{};b.AudioBytes=(UINT32)sons[i].d.size();b.pAudioData=sons[i].d.data();b.Flags=XAUDIO2_END_OF_STREAM;if(i==2||i==7)b.LoopCount=XAUDIO2_LOOP_INFINITE;vx[i]->SetVolume(R.volume);vx[i]->SubmitSourceBuffer(&b);vx[i]->Start();}
static void son_fin(int i){if(vx[i]){vx[i]->Stop();vx[i]->FlushSourceBuffers();}} static void son_vol(int i,float dist){if(vx[i])vx[i]->SetVolume(R.volume/(1+dist*dist*.12f));}

// ---- etat ----
enum Etat{REPOS,PRISE,MAIN,MET,PLEIN,RETIRE,RACCROCHE,TRAINE}; static const char*nom_etat[]={"repos","prise","en main","insertion","plein","retrait","raccroche","tuyau arrache"};
struct Invite{int id=0;V p{};std::string t;bool avant=false;double vu=0;};
static bool arrache,coupe;static V trappe0;static float tire0;
// ce qui reste apres l'arrachement : la pompe sans tuyau qui fuit, le pistolet par terre avec sa corde
static struct Fuite{H pompe;V l;float sens;int id;double t0,essai,pas_;bool va;}FU; static struct Bris{H pompe,pist,corde;int cote;double t0,tombe;V d;bool vu;}BR;static void fuite_part();static Etat etat=REPOS; static double temps,depuis,cherche_t,veh_t; static H ped,pompe,pistolet,corde,voiture; static int cote; static bool demande,en_main,geste_joue,homme=true,tuyau_cache; static V depart_local,pose_local,demande_p; static Invite inv_pompe,inv_trappe; static uint64_t pompe_modele; static uint32_t dict,clip; static float niveau0,niveau,capacite,verse; static bool rempli; static V trappe,trappe_l; static int verif,ordre_i,essais; static const int ORDRES[]={2,0,1,3,4,5}; static uint64_t h_texte,h_objet; static bool pret,casse,corde_faite; static int genre; // 0 berline 1 suv 2 moto
static V ancre_p,ancre_r,vise_l; static int os_chassis; static G::NativeInvoker J;

template<class T=void,class...A>static T N(uint64_t h,A...a){return J.call<T>(h,a...);}
static bool existe(H h){return h.valid()&&N<bool>(NN::ENTITY::DOES_ENTITY_EXIST,h);}
static V monde(H h,V o){return N<V>(NN::ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,h,o);} static V local(H h,V p){return N<V>(NN::ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS,h,p);}
static int os(H h,const char*n){return N<int32_t>(NN::ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME,h,G::joaat32(n));} static V os_monde(H h,int i){return N<V>(NN::ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE,h,i);}
static V lieu(H h){return N<V>(NN::ENTITY::GET_ENTITY_COORDS,h,false);}
static void va(Etat e){dit("%s -> %s",nom_etat[etat],nom_etat[e]);etat=e;depuis=temps;geste_joue=false;}

static void oublie(Invite&i){if(i.id)N(NN::PLAYER::_UNREGISTER_STANDALONE_INTERACTION,i.id);i=Invite{};}
static void texte(Invite&i,const std::string&t){if(i.t==t||!h_texte)return;i.t=t;N(h_texte,i.id,(const void*)i.t.c_str());}
static bool invite(Invite&i,V p,const std::string&t){
 if(i.id&&(L(i.p-p)>.25f||(temps-i.vu>1&&!N<bool>(NN::PLAYER::IS_PLAYER_CONTROL_ON,i.id))))oublie(i);
 if(!i.id){if(temps<i.vu)return false;i.id=N<int32_t>(NN::PLAYER::_REGISTER_STANDALONE_INTERACTION,(int32_t)0x86466347,p,H{},V{},false,false,int32_t{0},false);if(!i.id){i.vu=temps+1;return false;}i.p=p;i.t.clear();i.vu=temps;texte(i,t);N(NN::PLAYER::_GRANT_INTERACTION,i.id);return false;}
 if(temps-i.vu>1)i.vu=temps;texte(i,t);bool a=N<bool>(NN::PLAYER::_GET_HAS_INTERACTION_BEEN_COMPLETED,i.id),r=a&&!i.avant;i.avant=a;return r;}

struct alignas(16) Anim{BYTE b[0x90];}; static_assert(sizeof(Anim)==0x90);
static void anime(H h,uint32_t d,const char*c,uint64_t fl,float vite=1,float fondu=.25f,uint32_t filtre=0){Anim a{};auto w=[&](int o,auto v){memcpy(a.b+o,&v,sizeof v);};w(8,d);w(0xc,G::joaat32(c));w(0x14,vite);w(0x18,1.f);w(0x1c,filtre);if(filtre)w(0x40,uint64_t{1});w(0x20,fondu);w(0x24,fondu);w(0x28,int32_t{-1});w(0x38,fl);w(0x50,-1.f);N(NN::TASK::PLAY_ENTITY_SCRIPTED_ANIM,h,(const void*)&a);}
static uint32_t D(const char*q){return G::joaat32(std::string("scripted@businesses@shop@gas_refuel@")+q);}
static void geste(const char*c){if(!R.gestes)return;std::string n=c;n+=homme?"_jason":"_lucia";uint32_t d=D(homme?"jason":"lucia");if(!N<bool>(NN::STREAMING::HAS_ANIM_DICT_LOADED,d)){dit("geste %s : pas encore charge",n.c_str());return;}dict=d;clip=G::joaat32(n);dit("geste %s",n.c_str());anime(ped,d,n.c_str(),2|0x10|0x20);geste_joue=true;}
// les doigts de la scene d'essence du jeu, seuls : le bras et la marche restent libres
static uint32_t dj_d,dj_c;static bool dj;
static void doigts_jeu(bool oui){if(oui==dj)return;if(!oui){dj=false;if(existe(ped)){N(NN::ENTITY::STOP_ENTITY_ANIM,ped,dj_c,dj_d,.25f);N(NN::ENTITY::STOP_ENTITY_ANIM,ped,dj_d,dj_c,.25f);N(NN::TASK::CLEAR_PED_SECONDARY_TASK,ped);}return;}
 const char*c=homme?"idle_sedan_r_jason":"idle_sedan_r_lucia";uint32_t d=D(homme?"jason":"lucia");if(!N<bool>(NN::STREAMING::HAS_ANIM_DICT_LOADED,d))return;dj=true;dj_d=d;dj_c=G::joaat32(c);anime(ped,d,c,1,1,.25f,G::joaat32("righthand_fingers_filter"));dit("doigts du jeu : %s",c);}
static void geste_fin(){if(!geste_joue)return;geste_joue=false;N(NN::ENTITY::STOP_ENTITY_ANIM,ped,clip,dict,.25f);N(NN::ENTITY::STOP_ENTITY_ANIM,ped,dict,clip,.25f);}
static void tuyau_pompe(bool cache){if(!R.cache_tuyau&&cache)return;if(cache==tuyau_cache||!existe(pompe))return;uint32_t d=D("lucia");if(!N<bool>(NN::STREAMING::HAS_ANIM_DICT_LOADED,d))return;
 dit("tuyau de la pompe %s",cache?"cache":"remis");anime(pompe,d,cache?(cote==1?"hose_01_ropestart_control_underground_gaspump":"hose_02_ropestart_control_underground_gaspump"):"pumphosereset_gaspump",2,1,0);tuyau_cache=cache;}

struct alignas(16) Fiche{BYTE b[0x100];}; struct alignas(16) Attaches{BYTE b[0x30+2*0xE0];};
static void cree_corde(){Fiche f{};Attaches a{};auto w=[](BYTE*b,int o,auto v){memcpy(b+o,&v,sizeof v);};BYTE*t=a.b+8;w(t,8,uint32_t{2});w(t,0x10,uint32_t{0xE0});
 H qui[2]={pompe,pistolet};V ou[2]={depart_local,V{}};for(int i=0;i<2;i++){BYTE*e=a.b+0x30+i*0xE0;w(e,0x80,qui[i]);e[0xA0]=1;w(e,0xB0,ou[i]);e[0xD0]=1;}
 f.b[0]=1;w(f.b,4,uint32_t{0xAE435F73});w(f.b,8,(uint64_t)t);f.b[0x10]=1;w(f.b,0x14,R.longueur);f.b[0x30]=1;for(int i=0;i<3;i++)w(f.b,0x40+4*i,R.gris_tuyau);w(f.b,0x4C,1.f);
 dit("corde : creation, %.1f m",R.longueur);corde=N<H>(NN::PHYSICS::_ROPE_CREATE,(const void*)&f);dit("corde : %s (%llx %llx)",corde.valid()?"faite":"REFUSEE",(unsigned long long)corde.lo,(unsigned long long)corde.hi);}
// la pompe lache la corde, le pistolet la garde
static void arrache_tuyau(float d){arrache=true;son_fin(2);son(6);oublie(inv_trappe);fuite_part();bool ok=false;if(corde.valid()){N(NN::PHYSICS::_ROPE_RELEASE_ENTITY,corde,pompe);ok=!N<bool>(NN::PHYSICS::_ROPE_IS_ATTACHED_TO_ENTITY,corde,pompe);
  if(!ok){alignas(16) H h=corde;N(NN::PHYSICS::_ROPE_DELETE,(const void*)&h);corde=H{};}}
 dit("tuyau arrache a %.1f m de la pompe : corde %s",d,ok?"libre, elle traine":R.corde?"RESTEE accrochee, effacee":"absente");}
static void efface_corde(){if(!corde.valid())return;alignas(16) H h=corde;N(NN::PHYSICS::_ROPE_DELETE,(const void*)&h);corde=H{};}

static M3 tourne_m(V r){float sx=std::sin(r.x),cx=std::cos(r.x),sy=std::sin(r.y),cy=std::cos(r.y),sz=std::sin(r.z),cz=std::cos(r.z);return{{cz*cy-sz*sx*sy,sz*cy+cz*sx*sy,-cx*sy},{-sz*cx,cz*cx,sx},{cz*sy+sz*sx*cy,sz*sy-cz*sx*cy,cx*cy}};}
static M3 tr(const M3&m){return{{m.x.x,m.y.x,m.z.x},{m.x.y,m.y.y,m.z.y},{m.x.z,m.y.z,m.z.z}};} static M3 operator*(const M3&a,const M3&b){return{a*b.x,a*b.y,a*b.z};}
static float P3(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static V U(V a){float l=L(a);return l>1e-5f?a*(1/l):V{0,0,1};}
// ---- trappe a essence : l'os fuel_cap tourne autour de sa charniere (modeles decoupes par trappe\trappe.py, fiches dans trappes.ini) ----
struct Volet{V pivot,axe,centre,n;float angle=0;};
static struct{H car;int os=-1;Volet f;float k=0,but=0,q0[4],p0[3],qv[4]={0,0,0,1};float*repos=nullptr;int m=-1;int crochet=0,tenu=0,vus=0,passe0=0;bool secours=false;double ferme=-1;bool pris=false,dit_=false;int ecrase=0,poses=0;}TR;
static uint8_t*jeu_base; static bool jeu_essai; extern "C" __declspec(dllexport) void essai_jeu(uint8_t*b){jeu_base=b;jeu_essai=true;}
// lit (ecrit=0) ou pose (ecrit=1) la place de l'os par rapport a la caisse ; adresses du jeu 1.0.2.1, verifiees avant tout appel
static int os_local(H h,int b,float*q,float*p,int ecrit){__try{alignas(16)H c=h;auto g=jeu_base?jeu_base:(uint8_t*)GetModuleHandleW(nullptr);static const uint8_t S1[]={0x56,0x48,0x83,0xEC,0x20,0xE8},S2[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xEC,0xD8};
 if(!jeu_essai&&(memcmp(g+0xC51680,S1,sizeof S1)||memcmp(g+0x4DA4E20,S2,sizeof S2)))return -8;
 auto e=((void*(*)(void*))(g+0xC51680))(&c);if(!e)return -1;auto s=((uint8_t*(*)(void*))(*(void***)e)[0xA8/8])(e);if(!s)return -2;int nb=*(int*)(s+0x1D4),n=*(int*)(s+0x1D8);auto d=*(uint8_t**)s;if(!d||b<0||b>=nb||nb>8192||n<=0||n>8192)return -3;int m=*(int16_t*)(d+(size_t)n*96+0x30+b*2);if(m<0||m>=n)return -4;
 auto t=(float*)(d+(size_t)m*48);float l=t[0]*t[0]+t[1]*t[1]+t[2]*t[2]+t[3]*t[3];if(!(l>.9f&&l<1.1f&&std::fabs(t[4])<20&&std::fabs(t[5])<20&&std::fabs(t[6])<20))return -5;
 if(!ecrit){memcpy(q,t,16);memcpy(p,t+4,12);return m;}memcpy(t,q,16);memcpy(t+4,p,12);((void(*)(void*,int))(g+0x4DA4E20))(s,b);return m;}__except(EXCEPTION_EXECUTE_HANDLER){return -9;}}
static uint8_t*jeu_(){return jeu_base?jeu_base:(uint8_t*)GetModuleHandleW(nullptr);}
static void*squelette(H h){__try{alignas(16)H c=h;auto g=jeu_();auto e=((void*(*)(void*))(g+0xC51680))(&c);return e?((void*(*)(void*))(*(void***)e)[0xA8/8])(e):nullptr;}__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}}
// secours : la pose de repos du modele, d'ou le jeu repart a chaque image (touche toutes les voitures de ce modele tant que la trappe est ouverte)
static float*repos_de(void*s,int b,const float*q,const float*p){__try{auto S=(uint8_t*)s;int n=*(int*)(S+0x14);if(n<1||n>16)return nullptr;for(int i=0;i<n;i++){auto d=*(uint8_t**)(S+0x18+i*8);int k=*(uint16_t*)(d+0x6C);if(b>=k){b-=k;continue;}auto f=(float*)(*(uint8_t**)(d+0x28)+(size_t)b*0x50);
  for(int j=0;j<4;j++)if(std::fabs(f[j]-q[j])>1e-3f)return nullptr;for(int j=0;j<3;j++)if(std::fabs(f[4+j]-p[j])>1e-3f)return nullptr;return f;}return nullptr;}__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}}
static bool repos_ecrit(float*f,const float*q,const float*p){__try{DWORD v;if(!VirtualProtect(f,32,PAGE_READWRITE,&v))return false;memcpy(f,q,16);memcpy(f+4,p,12);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
static bool volet_de(uint64_t modele,Volet&f){static bool lu=false;static std::vector<std::pair<uint64_t,Volet>>l;if(!lu){lu=true;auto fi=dossier/L"plein_essence"/L"trappes.ini";wchar_t noms_[8192]{};GetPrivateProfileSectionNamesW(noms_,8190,fi.c_str());
  for(wchar_t*q=noms_;*q;q+=wcslen(q)+1){Volet v;auto t3=[&](const wchar_t*k,V&o){wchar_t b[128];GetPrivateProfileStringW(q,k,L"",b,128,fi.c_str());return swscanf(b,L"%f %f %f",&o.x,&o.y,&o.z)==3;};wchar_t b[64];GetPrivateProfileStringW(q,L"angle",L"0",b,64,fi.c_str());v.angle=(float)_wtof(b);std::string nom;for(wchar_t*c=q;*c;c++)nom+=(char)*c;if(t3(L"pivot",v.pivot)&&t3(L"axe",v.axe)&&t3(L"centre",v.centre)&&t3(L"n",v.n)&&v.angle)l.push_back({G::model_hash64(nom.c_str()),v});}dit("trappes : %zu voitures",l.size());}
 for(auto&x:l)if(x.first==modele){f=x.second;return true;}return false;}
static bool trappe_a(H h){return TR.pris&&TR.car.lo==h.lo&&TR.car.hi==h.hi;}
static void trappe_pose(float k){float a=k*TR.f.angle*RD,c=std::cos(a),s=std::sin(a),h=std::sin(a*.5f);V u=U(TR.f.axe),v=TR.f.pivot,w=v*c+X(u,v)*s+u*(P3(u,v)*(1-c));float r[4]={u.x*h,u.y*h,u.z*h,std::cos(a*.5f)},*q=TR.q0,o[4]={r[3]*q[0]+r[0]*q[3]+r[1]*q[2]-r[2]*q[1],r[3]*q[1]-r[0]*q[2]+r[1]*q[3]+r[2]*q[0],r[3]*q[2]+r[0]*q[1]-r[1]*q[0]+r[2]*q[3],r[3]*q[3]-r[0]*q[0]-r[1]*q[1]-r[2]*q[2]},p[3]={TR.p0[0]+v.x-w.x,TR.p0[1]+v.y-w.y,TR.p0[2]+v.z-w.z};
 if(TR.poses){float vq[4],vp[3];if(os_local(TR.car,TR.os,vq,vp,0)>=0&&std::fabs(vq[0]-TR.qv[0])+std::fabs(vq[1]-TR.qv[1])+std::fabs(vq[2]-TR.qv[2])+std::fabs(vq[3]-TR.qv[3])>1e-3f)TR.ecrase++,TR.tenu=0;else TR.tenu++;TR.vus++;}
 if(TR.crochet>0){void*s_=squelette(TR.car);if(s_&&TR.m>=0)crochets::vise(s_,TR.os,TR.m,o,p);else crochets::lache();}
 // 12 images de suite remises par le jeu malgre le crochet : on change la pose de repos
 if(!TR.secours&&TR.vus>=12&&TR.ecrase>=10&&k>0){TR.secours=true;TR.repos=repos_de(squelette(TR.car),TR.os,TR.q0,TR.p0);dit("trappe : le jeu la referme (%d passages du crochet), secours %s",crochets::passes-TR.passe0,TR.repos?"oui":"IMPOSSIBLE");}
 if(TR.repos&&!repos_ecrit(TR.repos,k>0?o:TR.q0,k>0?p:TR.p0))TR.repos=nullptr;
 int e=os_local(TR.car,TR.os,o,p,1);memcpy(TR.qv,o,16);TR.poses++;if(e<0){dit("trappe : pose impossible (%d)",e);TR.pris=false;TR.k=TR.but=0;}}
static void trappe_lache(){crochets::lache();if(TR.repos){repos_ecrit(TR.repos,TR.q0,TR.p0);TR.repos=nullptr;}TR.pris=false;}
static void trappe_ouvre(H h){Volet f;if(!R.trappe||!volet_de(N<uint64_t>(NN::ENTITY::GET_ENTITY_MODEL,h),f))return;if(TR.pris&&!trappe_a(h)){trappe_pose(0);trappe_lache();}
 if(!TR.pris){TR.car=h;TR.f=f;TR.os=os(h,"fuel_cap");TR.k=0;TR.poses=TR.ecrase=0;TR.dit_=false;int e=os_local(h,TR.os,TR.q0,TR.p0,0);if(e<0){dit("trappe : os %d illisible (%d)",TR.os,e);return;}TR.pris=true;TR.m=e;TR.repos=nullptr;TR.secours=false;TR.tenu=TR.vus=0;TR.passe0=crochets::passes;TR.crochet=crochets::pose_les(jeu_());dit("trappe : ouverture, os %d case %d, repos (%.3f %.3f %.3f), crochet %s",TR.os,e,TR.p0[0],TR.p0[1],TR.p0[2],TR.crochet>0?"pose":"IMPOSSIBLE");}
 TR.but=1;TR.ferme=-1;son(4);}
static void trappe_suit(double dt){if(!TR.pris)return;if(!existe(TR.car)){trappe_lache();return;}if(TR.ferme>=0&&temps>=TR.ferme){TR.ferme=-1;TR.but=0;}float av=TR.k;TR.k=std::clamp(TR.k+(float)dt*(TR.but>.5f?2.6f:-3.4f),0.f,1.f);
 float k=TR.but>.5f?1-(1-TR.k)*(1-TR.k)*(1-TR.k):TR.k*(2-TR.k);trappe_pose(k);if(!TR.pris){trappe_lache();return;}if(TR.k>=1&&!TR.dit_&&TR.poses>60){TR.dit_=true;V p=os_monde(TR.car,TR.os);V l=local(TR.car,p);dit("trappe ouverte : os vu en (%.3f %.3f %.3f), remis par le jeu %d fois sur %d, tenue depuis %d images, %d passages du crochet%s",l.x,l.y,l.z,TR.ecrase,TR.poses,TR.tenu,crochets::passes-TR.passe0,TR.secours?", secours":"");}
 if(TR.but<.5f&&TR.k<=0){if(av>0)son(5);dit("trappe fermee");trappe_lache();}}

static V prise_p; static M3 prise_m; static bool orientee; // rotation actuelle du pistolet dans la main
static void en_main_(){orientee=false;prise_m=tourne_m({R.rx*RD,R.ry*RD,R.rz*RD});int i=os(ped,"SKEL_R_Hand");N(NN::ENTITY::ATTACH_ENTITY_TO_ENTITY,pistolet,ped,i,V{R.mx,R.my,R.mz},V{R.rx*RD,R.ry*RD,R.rz*RD},false,false,false,false,int32_t{ORDRES[ordre_i]});
 if(!en_main)dit("pistolet en main, os %d",i);prise_p={R.mx,R.my,R.mz};en_main=true;verif=0;}
// ---- le pistolet part de la place exacte de celui de la pompe (cale.py : nos triangles sur les siens, ecart < 2 mm) et y revient ----
static V pist_l; static M3 pist_m; static bool pist_ok; static float prise_d; static double prise_t=-1;
struct Place{const char*n;int c;V p,r;};
static const Place PLACES[]={{"prop_am_gaspump_247_01a",1,{.3946f,-.4674f,.6314f},{0,180,180}},{"prop_am_gaspump_247_01a",2,{-.3935f,.4797f,.6315f},{0,180,0}},{"prop_am_marina_gaspump_01a",1,{.8145f,-.1484f,.894f},{0,180,180}},{"prop_am_marina_gaspump_01a",2,{-.2074f,-.1484f,.894f},{0,180,180}},{"prop_am_gaspump_vintage_02a",1,{.4696f,.0303f,.7185f},{-11.36f,-180,-90}},{"prop_am_gaspump_vintage_02a",2,{},{}},{"prop_am_gaspump_vintage_01a",1,{},{}},{"prop_am_gaspump_vintage_01a",2,{},{}},{nullptr,1,{.4803f,-.3588f,.6209f},{0,180,180}},{nullptr,2,{-.4803f,.3585f,.621f},{0,180,0}}};
static void place_pistolet(const char*n,int c){for(auto&q:PLACES)if(q.c==c&&(!q.n||!strcmp(q.n,n))){pist_ok=L(q.p)>.01f;pist_l=q.p;pist_m=tourne_m(q.r*RD);return;}}
static M3 axes(H h){V o=monde(h,V{});return{U(monde(h,V{1,0,0})-o),U(monde(h,V{0,1,0})-o),U(monde(h,V{0,0,1})-o)};}
static M3 mele(const M3&a,const M3&b,float k){M3 d=b*tr(a);float c=std::clamp((d.x.x+d.y.y+d.z.z-1)*.5f,-1.f,1.f),w=std::acos(c);if(w<1e-3f)return b;V u{d.y.z-d.z.y,d.z.x-d.x.z,d.x.y-d.y.x};if(L(u)<1e-3f)u={std::sqrt(std::max(0.f,(d.x.x+1)*.5f)),std::sqrt(std::max(0.f,(d.y.y+1)*.5f)),std::sqrt(std::max(0.f,(d.z.z+1)*.5f))};u=U(u);float s=std::sin(w*k),q=std::cos(w*k);auto t=[&](V v){return v*q+X(u,v)*s+u*(P3(u,v)*(1-q));};return{t(a.x),t(a.y),t(a.z)};}
static V poignee_pompe(){return monde(pompe,pist_l+pist_m*(tr(tourne_m({R.rx*RD,R.ry*RD,R.rz*RD}))*V{-R.mx,-R.my,-R.mz}));} // ou la main doit se fermer
static int os_main(){return os(ped,"SKEL_R_Hand");}
static void main_vers_pompe(){if(!pist_ok||!R.bras)return;V q=poignee_pompe();if(L(q-lieu(ped))<1.4f)N(NN::PED::SET_IK_TARGET,ped,int32_t{4},H{},int32_t{-1},q,int32_t{0},int32_t{200},int32_t{250});}
// k = 0 : sur la pompe, 1 : dans la main. Le repere de la main se lit sur le pistolet, deja accroche (prise_m, prise_p)
static void glisse(float k){M3 b=tourne_m({R.rx*RD,R.ry*RD,R.rz*RD}),mn=axes(pistolet)*tr(prise_m);V ma=monde(pistolet,V{})-mn*prise_p;M3 c=tr(mn)*(axes(pompe)*pist_m);V p=tr(mn)*(monde(pompe,pist_l)-ma);k=std::clamp(k,0.f,1.f);k=k*k*(3-2*k);
 M3 m=mele(c,b,k);V q=p*(1-k)+V{R.mx,R.my,R.mz}*k;if(!G::is_finite(q)||!G::is_finite(m.x)||L(q)>2)return;prise_m=m;prise_p=q;N(NN::ENTITY::ATTACH_ENTITY_TO_ENTITY,pistolet,ped,os_main(),q,euler(m),false,false,false,false,int32_t{ORDRES[ordre_i]});}
static void doigts_fin(); static bool tir_av;
static constexpr V BOUT{0,-.225f,-.445f};
static void attache_trappe(){N(NN::ENTITY::ATTACH_ENTITY_TO_ENTITY,pistolet,voiture,os_chassis,ancre_p,ancre_r,false,false,false,false,int32_t{ORDRES[ordre_i]});en_main=false;verif=3;doigts_fin();}
static void pose_trappe(){V l=trappe_l;Volet vo;bool av_=trappe_a(voiture);if(av_){vo=TR.f;l=l+vo.centre;}V jp=local(voiture,lieu(ped));bool dessus=std::fabs(l.x)<.35f;float s=dessus?(jp.x<0?-1.f:1.f):(l.x<0?-1.f:1.f),t=(dessus?68:R.penche)*RD;V o{s,0,0},u{0,0,1};
 V d=o*-std::cos(t)-u*std::sin(t),e=o*std::sin(t)-u*std::cos(t);float en=R.enfonce;if(av_){d=U(vo.n)*-1.f;V b=u*-1.f;e=U(b-d*P3(d,b));en-=.025f;}// e : cote de la poignee
 M3 m;m.y=d*-.8f+e*-.6f;m.z=d*-.6f+e*.8f;m.x=X(m.y,m.z);V p=l+d*en-m*BOUT;vise_l=l+d*en;
 os_chassis=os(voiture,"chassis");V c=os_chassis>=0?local(voiture,os_monde(voiture,os_chassis)):V{};if(os_chassis<0)os_chassis=0;ancre_p=p-c;ancre_r=euler(m);
 dit("pistolet dans la trappe (%.2f %.2f %.2f), chassis %d",l.x,l.y,l.z,os_chassis);essais=0;attache_trappe();}

// ---- jet d'essence : viser, puis tirer ----
static constexpr uint32_t J_PAQUET=G::joaat32("scr_ie_gfu"),J_EFFET=G::joaat32("scr_ie_gfu_petrol_spray_nozzle"),C_VISE=G::joaat32("INPUT_AIM"),C_COUPS[]={G::joaat32("INPUT_ATTACK"),G::joaat32("INPUT_ATTACK2"),G::joaat32("INPUT_MELEE_ATTACK"),G::joaat32("INPUT_MELEE_MODIFIER")};
static int jet_id; static bool jet_paquet,trace,vise_av; static double jet_t,jet_rate,flaque_t,flaque_fixe,vise_t; static V trace_p; static int trace_n,bras_v,flaque_n;
static void trace_fin(){if(trace){N(NN::GRAPHICS::END_PETROL_TRAIL_DECALS);trace=false;}trace_n=0;}
static void jet_fin(){if(jet_id){N(NN::GRAPHICS::STOP_PARTICLE_FX_LOOPED,int32_t{jet_id},false);N(NN::GRAPHICS::REMOVE_PARTICLE_FX,int32_t{jet_id},false);if(existe(pistolet))N(NN::GRAPHICS::REMOVE_PARTICLE_FX_FROM_ENTITY,pistolet);jet_id=0;son_fin(2);dit("jet coupe apres %.1f s, %d flaques",temps-jet_t,flaque_n);}trace_fin();}
// vitesse des gouttes : l'effet la lit en trois endroits (cle x 0.386 m x taille). On la monte pendant qu'on s'en sert, on la rend apres
static constexpr float FX_CLE[2]={2.9218f,3.f},FX_K=2.625f,FX_G=9.24f,FX_LENT=1.143f;static float jet_v=FX_LENT;
static int fx_vite(bool vite){__try{auto g=jeu_base?jeu_base:(uint8_t*)GetModuleHandleW(nullptr);static const uint8_t S[]={0x56,0x48,0x83,0xEC,0x60,0x89,0x4C,0x24,0x24,0x85,0xC9};if(!jeu_essai&&memcmp(g+0x2983B20,S,sizeof S))return -1;
 auto b=((uint8_t*(*)(uint32_t))(g+0x2983B20))(J_PAQUET);if(!b)return -2;if(*(uint8_t**)(b+0x10)!=b+0xC17C||memcmp(b+0xC17C,"scr_ie_gfu",11))return -3;
 float*k[3];int i=0;for(int o:{0x16B0,0x19B0,0x1CB0}){auto f=*(float**)(b+o);if(!f||*(uint16_t*)(b+o+8)!=1)return -4;k[i++]=f+4;}
 for(auto f:k)for(int j=0;j<2;j++)if(std::fabs(f[j]-FX_CLE[j])>.01f&&std::fabs(f[j]-FX_CLE[j]*FX_K)>.03f)return -5;
 for(auto f:k){DWORD v;if(!VirtualProtect(f,8,PAGE_READWRITE,&v))return -6;for(int j=0;j<2;j++)f[j]=vite?FX_CLE[j]*FX_K:FX_CLE[j];}return 1;}__except(EXCEPTION_EXECUTE_HANDLER){return -9;}}
static void fx_regle(){int r=fx_vite(true);jet_v=r==1?3.f:FX_LENT;static int vu=99;if(r!=vu){vu=r;dit("vitesse du jet : %s (%d)",r==1?"reglee":"celle du jeu",r);}}
static void jet_charge(bool oui){if(oui==jet_paquet)return;if(!oui){fx_vite(false);jet_v=FX_LENT;}jet_paquet=oui;N(oui?NN::STREAMING::REQUEST_NAMED_PTFX_ASSET:NN::STREAMING::REMOVE_NAMED_PTFX_ASSET,uint32_t{J_PAQUET});}
static ManettePS&ps=*new ManettePS;
struct Pad{DWORD n;WORD b;BYTE lt,rt;SHORT a[4];};
static void boutons(bool&v,bool&f){DWORD id=0;HWND w=GetForegroundWindow();if(w)GetWindowThreadProcessId(w,&id);bool ici=id==GetCurrentProcessId();
 using XI=DWORD(WINAPI*)(DWORD,Pad*);static HMODULE xm_=LoadLibraryW(L"xinput1_4.dll");static XI xi=xm_?(XI)GetProcAddress(xm_,"XInputGetState"):nullptr;static double pad_t=0;Pad p{};if(ici&&xi&&temps>=pad_t){if(xi(0,&p)){p={};pad_t=temps+2;}}
 // une touche coupee pendant l'image se lit « relachee » : on la rend, on la lit, jet() la recoupe ensuite
 auto touche=[](uint32_t c){N(NN::PAD::ENABLE_CONTROL_ACTION,int32_t{0},c,true);return N<bool>(NN::PAD::IS_CONTROL_PRESSED,int32_t{0},c);};
 int pl=ici?(int)ps.l2:0,pr=ici?(int)ps.r2:0;static int ps_vu=0;if(ps.la!=(ps_vu!=0)){ps_vu=ps.la;dit("manette PlayStation : %s",ps_vu?"lue directement":"fermee");}
 int sv=(ici&&(GetAsyncKeyState(VK_RBUTTON)&0x8000)?1:0)|(p.lt>60?2:0)|(pl>60?32:0)|(N<bool>(NN::PAD::IS_CONTROL_PRESSED,int32_t{0},uint32_t{C_VISE})?4:0),sf=(ici&&(GetAsyncKeyState(VK_LBUTTON)&0x8000)?1:0)|(p.rt>25?2:0)|(pr>25?32:0);v=sv!=0;
 if(v)for(int i=0;i<3;i++)if(touche(C_COUPS[i]))sf|=4<<i;f=sf!=0;
 static int av_v=0,av_f=0,lignes=0;if((sv!=av_v||sf!=av_f)&&lignes<200){lignes++;dit("touches : vise %d, tire %d, fenetre du jeu %s",sv,sf,ici?"oui":"NON");}av_v=sv;av_f=sf;}
static bool rayon(V a,V b,V&ou,V&nor){int q=N<int32_t>(NN::SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE,a,b,int32_t{511},ped,int32_t{7});if(!q)return false;alignas(32)BYTE hit[32]{};alignas(32)float o[8]{},n[8]{};alignas(32)H e[2]{};
 N(NN::SHAPETEST::GET_SHAPE_TEST_RESULT,q,(const void*)hit,(const void*)o,(const void*)n,(const void*)e,false);int t;memcpy(&t,hit,4);if(!t)return false;V d=U(b-a);auto pres=[&](V p){V k=p-a;float s=P3(k,d);return s>-.1f&&s<L(b-a)+.1f&&L(k-d*s)<.1f;};
 ou={o[0],o[1],o[2]};nor={n[0],n[1],n[2]};if(!pres(ou)){ou={o[0],o[2],o[4]};nor={n[0],n[2],n[4]};if(!pres(ou))return false;}return true;}
static void flaque(V p){auto pose=[&](V q){N(NN::GRAPHICS::ADD_PETROL_TRAIL_DECAL_INFO,q+V{0,0,.02f},R.flaque);trace_p=q;trace_n++;flaque_n++;flaque_fixe=temps;};auto ouvre=[&]{N(NN::GRAPHICS::START_PETROL_TRAIL_DECALS,int32_t{0},1.f);trace=true;trace_n=0;};
 static V centre;static int rond;if(trace&&L(p-trace_p)>1.2f)trace_fin();if(!trace){ouvre();centre=p;rond=2;pose(p);pose(p+V{.07f,.03f,0});pose(p+V{-.05f,.06f,0});return;}
 if(L(p-centre)>.15f){V d=trace_p;centre=p;rond=0;if(trace_n>=14){trace_fin();ouvre();pose(d);}pose(p);return;}
 if(rond<8&&temps-flaque_fixe>.25){float a=rond*2.4f,k=.08f+.035f*rond;rond++;pose(p+V{std::cos(a)*k,std::sin(a)*k,0});}}
static bool jet(V p,double dt){bool v,f;boutons(v,f);tir_av=v&&f;if(!R.jet||!en_main||!v){if(vise_av){jet_fin();vise_av=false;if(orientee)en_main_();dit("visee finie");}return false;}
 if(!vise_av){vise_av=true;vise_t=temps;dit("visee");oublie(inv_pompe);oublie(inv_trappe);}
 N(NN::PLAYER::DISABLE_PLAYER_FIRING,uint64_t{0},true);for(uint32_t c:C_COUPS)N(NN::PAD::DISABLE_CONTROL_ACTION,int32_t{0},uint32_t{c},true);
 V cam=N<V>(NN::CAMERA::GET_FINAL_RENDERED_CAM_COORD),cr=N<V>(NN::CAMERA::GET_FINAL_RENDERED_CAM_ROT,int32_t{2});V av{-std::sin(cr.z)*std::cos(cr.x),std::cos(cr.z)*std::cos(cr.x),std::sin(cr.x)};if(!G::is_finite(cam)||!G::is_finite(av))return true;
 float recul=std::clamp(P3(p-cam,av),0.f,8.f)+.5f;static V but;static double but_t=-1;V sol,n;if(temps-but_t>.05){but_t=temps;V a=cam+av*recul;but=rayon(a,a+av*9,sol,n)?sol:a+av*6;}
 // angle du tir : l'essence retombe, on releve juste ce qu'il faut pour toucher le point vise
 V bout=monde(pistolet,BOUT),d=but-bout;float vit=jet_v*R.jet_taille,g=FX_G,x=std::max(L2(d),.15f),k=vit*vit*vit*vit-g*(g*x*x+2*d.z*vit*vit),direct=std::atan2(d.z,x),haut=k>=0?std::atan((vit*vit-std::sqrt(k))/(g*x)):std::atan(vit*vit/(g*x));haut=std::clamp(std::min(haut,direct+.7f),-1.3f,1.1f);
 V plat=L2(d)>.3f?U({d.x,d.y,0}):U({av.x,av.y,0}),dir=plat*std::cos(haut)+V{0,0,std::sin(haut)};
 N(NN::PED::SET_PED_DESIRED_HEADING,ped,std::atan2(-av.x,av.y));
 V face=monde(ped,V{0,1,0})-lieu(ped);bool devant=P3(U(face),plat)>-.1f;
 if(R.bras&&devant){int e=os(ped,"SKEL_R_UpperArm"),h=os(ped,"SKEL_R_Hand");V ep=e>=0?os_monde(ped,e):p+V{0,0,.5f};V main_=ep+U(dir+V{0,0,-.12f})*.5f;
  if(bras_v==0)N(NN::PED::SET_IK_TARGET,ped,int32_t{4},H{},int32_t{-1},main_,int32_t{0},int32_t{200},int32_t{250});else if(bras_v==1)N(NN::PED::SET_IK_TARGET,ped,int32_t{4},ped,int32_t{-1},local(ped,main_),int32_t{0},int32_t{200},int32_t{250});
  static double vu=-1;if(temps-vise_t>1&&vu!=vise_t&&h>=0){vu=vise_t;float ec=L(os_monde(ped,h)-main_);dit("bras : ecart %.2f m, facon %d",ec,bras_v);if(ec>.3f&&bras_v<2)bras_v++;}}
 if(ORDRES[ordre_i]==2&&devant){V o=lieu(pistolet);M3 w{U(monde(pistolet,V{1,0,0})-o),U(monde(pistolet,V{0,1,0})-o),U(monde(pistolet,V{0,0,1})-o)},main_m=w*tr(prise_m);V bas=U(V{0,0,-1}-dir*(-dir.z));M3 m;m.y=dir*-.8f+bas*-.6f;m.z=dir*-.6f+bas*.8f;m.x=X(m.y,m.z);M3 c=tr(main_m)*m;
  float q=1-std::exp(-(float)dt*14);M3 a;a.y=U(prise_m.y*(1-q)+c.y*q);V z=prise_m.z*(1-q)+c.z*q;a.z=U(z-a.y*P3(z,a.y));a.x=X(a.y,a.z);if(G::is_finite(a.x)&&L(a.x)>.9f){M3 base=tourne_m({R.rx*RD,R.ry*RD,R.rz*RD});V paume{.08f,0,-.035f},pp=paume+a*(tr(base)*(V{R.mx,R.my,R.mz}-paume));prise_m=a;orientee=true;int i=os_main();
   N(NN::ENTITY::ATTACH_ENTITY_TO_ENTITY,pistolet,ped,i,pp,euler(a),false,false,false,false,int32_t{2});}}
 if(f&&!devant&&!jet_id&&temps>=jet_rate){jet_rate=temps+1;dit("tir ignore : le corps tourne le dos au but");}
 if(!f||!devant){jet_fin();return true;}
 if(!jet_id){if(temps<jet_rate)return true;if(!N<bool>(NN::STREAMING::HAS_NAMED_PTFX_ASSET_LOADED,uint32_t{J_PAQUET})){dit("jet : effet pas encore charge");jet_rate=temps+.5;return true;}fx_regle();N(NN::GRAPHICS::USE_PARTICLE_FX_ASSET,uint32_t{J_PAQUET});
  jet_id=N<int32_t>(NN::GRAPHICS::_START_PTFX_LOOPED_ON_ENTITY,uint32_t{J_EFFET},pistolet,BOUT,V{2.2143f,0,0},R.jet_taille,false,false,false,false,int32_t{0});if(!jet_id){dit("jet REFUSE par le jeu");jet_rate=temps+1;return true;}dit("jet lance (%d), but a %.1f m",jet_id,x);jet_t=temps;flaque_n=0;son(2);}
 if(temps>=flaque_t){flaque_t=temps+.05;V vrai=U(monde(pistolet,BOUT+V{0,-.8f,-.6f})-bout),a=bout,vv=vrai*vit;for(int i=0;i<14;i++){V b=a+vv*.09f+V{0,0,-g*.5f*.0081f};if(rayon(a,b,sol,n)){float vol=(i+(L(b-a)>1e-3f?L(sol-a)/L(b-a):0))*.09f;if(temps-jet_t<vol*R.retard)break;if(n.z>.6f)flaque(sol);else trace_fin();break;}a=b;vv.z-=g*.09f;}}
 return true;}

// ---- doigts refermes sur la poignee (ViceHook tourne les os ; l'axe et le sens sont mesures sur la main) ----
static int d_phase,d_axe=-1,d_attente,d_tag[4][3]; static bool d_pose; static float d_sens=1,d_c[4],d_mis[4],d_base,d_gain[3]; static double d_log;
static int(*os_tourne)(const void*,int,float,float,float); static int(*os_rend)(const void*,int);
static bool mesure_doigt(int f,float&ang){char n[24];V q[3];for(int j=0;j<3;j++){snprintf(n,24,"SKEL_R_Finger%d%d",f+1,j);int i=os(ped,n);if(i<0)return false;q[j]=os_monde(ped,i);}int a=os(ped,"SKEL_R_Finger10"),b=os(ped,"SKEL_R_Finger40"),t=os(ped,"SKEL_R_Finger02");if(a<0||b<0||t<0)return false;
 V u=U(q[1]-q[0]),v=U(q[2]-q[1]),w=os_monde(ped,b)-os_monde(ped,a);w=U(w-u*P3(w,u));V n_=X(w,u);// n_ perpendiculaire a la paume ; le pouce dit de quel cote elle est
 float cote_p=P3(os_monde(ped,t)-q[0],n_)>=0?1.f:-1.f;ang=std::atan2(P3(v,n_)*cote_p,P3(v,u))/RD;return std::isfinite(ang);}
static void tourne_os(int f,int j,float deg,int axe){alignas(16)H h=ped;os_tourne(&h,d_tag[f][j],axe==0?deg:0,axe==1?deg:0,axe==2?deg:0);d_pose=true;}
static void doigts_fin(){if(d_pose&&os_rend&&existe(ped)){alignas(16)H h=ped;for(auto&f:d_tag)for(int t:f)if(t)os_rend(&h,t);}d_pose=false;for(int i=0;i<4;i++)d_c[i]=0,d_mis[i]=-99;if(d_phase>1&&d_phase<9)d_phase=d_axe>=0?9:2;}
static void doigts(double dt){if(d_phase<0)return;if(!en_main||R.doigts<=0){if(d_pose)doigts_fin();return;}
 if(d_phase==0){HMODULE v=GetModuleHandleW(L"ViceHook.dll");if(v){os_tourne=(decltype(os_tourne))GetProcAddress(v,"pedBoneRotationSet");os_rend=(decltype(os_rend))GetProcAddress(v,"pedBoneRotationClear");}if(!os_tourne||!os_rend){dit("doigts : ViceHook ne tourne pas les os");d_phase=-1;return;}d_phase=1;d_attente=0;}
 if(d_phase==1){static int voulu[4][3],reste;static const int CONNUS[4][3]={{58867,64096,64097},{58868,64112,64113},{58869,64064,64065},{58870,64080,64081}};auto idx=[](int t){return N<int32_t>(NN::PED::GET_PED_BONE_INDEX,ped,int32_t{t});};
  if(!d_attente){reste=0;for(int f=0;f<4;f++)for(int j=0;j<3;j++){char n[24];snprintf(n,24,"SKEL_R_Finger%d%d",f+1,j);voulu[f][j]=os(ped,n);if(voulu[f][j]<0){dit("doigts : os %s absent",n);d_phase=-1;return;}d_tag[f][j]=idx(CONNUS[f][j])==voulu[f][j]?CONNUS[f][j]:0;reste+=!d_tag[f][j];}d_attente=1;dit("doigts : %d os sur 12 reconnus d'office",12-reste);}
  for(int k=0;k<2500&&reste&&d_attente<65536;k++,d_attente++){int i=idx(d_attente);if(i<0)continue;for(auto&a:voulu)for(int&x:a)if(x==i){int&t=d_tag[&a-voulu][&x-a];if(!t){t=d_attente;reste--;}}}
  if(reste){if(d_attente>=65536){dit("doigts : %d os sans numero",reste);d_phase=-1;}return;}d_phase=2;d_attente=0;return;}
 float a;if(d_phase<9){// mesure sur le majeur, articulation du milieu : repos, 50 degres par axe, repos entre deux ; moyenne sur la fin de chaque pas
  static double t0;static float som;static int nb,pas,essai;static float lu[7];
  if(d_phase==2){if(temps-depuis<1.2||etat!=MAIN||vise_av)return;d_phase=3;pas=0;som=0;nb=0;t0=temps;dit("doigts : mesure, os %d %d %d, numeros %d %d %d",os(ped,"SKEL_R_Finger20"),os(ped,"SKEL_R_Finger21"),os(ped,"SKEL_R_Finger22"),d_tag[1][0],d_tag[1][1],d_tag[1][2]);}
  if(etat!=MAIN||vise_av){doigts_fin();d_phase=2;return;}
  if(!mesure_doigt(1,a)){dit("doigts : mesure impossible");doigts_fin();d_phase=-1;return;}
  if(temps-t0>.15){som+=a;nb++;}if(temps-t0<.3||nb<3)return;lu[pas++]=som/nb;som=0;nb=0;t0=temps;
  if(pas<7){alignas(16)H h=ped;int rep;if(pas&1){int x=pas/2;rep=os_tourne(&h,d_tag[1][1],x==0?50.f:0.f,x==1?50.f:0.f,x==2?50.f:0.f);d_pose=true;}else rep=os_rend(&h,d_tag[1][1]);if(!rep)dit("doigts : ViceHook refuse, pas %d",pas);return;}
  for(int i=0;i<3;i++)d_gain[i]=lu[2*i+1]-(lu[2*i]+lu[2*i+2])*.5f;int m=0;for(int i=1;i<3;i++)if(std::fabs(d_gain[i])>std::fabs(d_gain[m]))m=i;
  dit("doigts : lu %.1f %.1f %.1f %.1f %.1f %.1f %.1f, axes %.1f %.1f %.1f",lu[0],lu[1],lu[2],lu[3],lu[4],lu[5],lu[6],d_gain[0],d_gain[1],d_gain[2]);doigts_fin();
  if(std::fabs(d_gain[m])<12){if(++essai<3){d_phase=2;return;}dit("doigts : l'effet ne se mesure pas, main laissee telle quelle");d_phase=-1;return;}
  d_axe=m;d_sens=d_gain[m]>0?1.f:-1.f;d_phase=9;return;}
 float vu[4]{};for(int f=0;f<4;f++){if(!mesure_doigt(f,a))return;vu[f]=a;float but=f?R.doigts:(tir_av?R.doigts*1.05f:R.doigts*.72f);d_c[f]=std::clamp(d_c[f]+std::clamp((but-a)*(float)dt*6,-6.f,6.f),0.f,95.f);if(std::fabs(d_c[f]-d_mis[f])<.6f)continue;d_mis[f]=d_c[f];float k[3]={.75f,1,.6f};for(int j=0;j<3;j++)tourne_os(f,j,d_sens*d_c[f]*k[j],d_axe);}
 if(d_log<depuis&&temps-depuis>1.2){d_log=temps;dit("doigts : pliage vu %.0f %.0f %.0f %.0f, ajoute %.0f %.0f %.0f %.0f",vu[0],vu[1],vu[2],vu[3],d_c[0],d_c[1],d_c[2],d_c[3]);}}

// ---- compteur ----
static void compteur(double dt){static HMODULE vh;static void(*rect)(float,float,float,float,uint32_t);static void(*txt)(const char*,float,float,float,uint32_t,int);static float(*larg)(const char*,float);static bool cherche;static float voile,vu;
 if(!cherche){cherche=true;vh=GetModuleHandleW(L"ViceHook.dll");if(vh){rect=(decltype(rect))GetProcAddress(vh,"drawRect");txt=(decltype(txt))GetProcAddress(vh,"drawText");larg=(decltype(larg))GetProcAddress(vh,"getTextWidth");}dit("compteur %s",rect&&txt&&larg?"pret":"IMPOSSIBLE : ViceHook ne dessine pas");}
 bool oui=R.compteur&&etat==PLEIN;voile=std::clamp(voile+(float)dt*(oui?5:-4),0.f,1.f);if(voile<=0||!rect||!txt||!larg)return;if(oui)vu=niveau;auto c=[&](uint32_t rgb,float a){return rgb<<8|(uint32_t)(a*voile*255);};
 float l=.055f,h=.0032f,x=R.compteur_x-l/2,y=R.compteur_y;char b[40];if(capacite>1)snprintf(b,40,"%.1f L",capacite*vu);else snprintf(b,40,"%.0f %%",vu*100);if(fr_)for(char*q=b;*q;q++)if(*q=='.')*q=',';
 float t=.0165f,w=larg(b,t);if(!(w>0&&w<.5f))w=0;uint32_t teinte=rempli?0x8FE3A0:0xFFFFFF;txt(b,R.compteur_x-w/2+.0004f,y-.0243f,t,c(0,.6f),0);txt(b,R.compteur_x-w/2,y-.025f,t,c(teinte,.95f),0);rect(x,y,l,h,c(0,.45f));if(vu>.002f)rect(x,y,l*std::min(1.f,vu),h,c(teinte,.95f));}

// la pompe arrachee : jet vers le sol, flaque inflammable du jeu
static void fuite_fin(){if(!FU.va)return;if(FU.id){N(NN::GRAPHICS::STOP_PARTICLE_FX_LOOPED,int32_t{FU.id},false);N(NN::GRAPHICS::REMOVE_PARTICLE_FX,int32_t{FU.id},false);if(existe(FU.pompe))N(NN::GRAPHICS::REMOVE_PARTICLE_FX_FROM_ENTITY,FU.pompe);dit("fuite finie apres %.1f s, %d flaques",temps-FU.t0,flaque_n);}
 trace_fin();son_fin(7);FU=Fuite{};if(etat==REPOS)jet_charge(false);}
static void bris_fin(){if(BR.corde.valid()){alignas(16)H h=BR.corde;N(NN::PHYSICS::_ROPE_DELETE,(const void*)&h);}if(BR.pist.valid()&&existe(BR.pist)){alignas(16)H h=BR.pist;N(NN::OBJECT::DELETE_OBJECT,(const void*)&h);dit("pistolet tombe efface");}BR.corde=BR.pist=H{};}
static void pompe_rend(){if(BR.pompe.valid()&&existe(BR.pompe)&&R.cache_tuyau){uint32_t d=D("lucia");if(!N<bool>(NN::STREAMING::HAS_ANIM_DICT_LOADED,d)){N(NN::STREAMING::REQUEST_ANIM_DICT,d);return;}anime(BR.pompe,d,"pumphosereset_gaspump",2,1,0);dit("pompe arrachee : tuyau remis");}BR.pompe=H{};}
static void fuite_part(){fuite_fin();bris_fin();if(BR.pompe.valid())pompe_rend();BR=Bris{};BR.pompe=pompe;BR.cote=cote;BR.t0=temps;tuyau_cache=false;if(R.fuite<=0||!R.jet)return;jet_charge(true);FU.va=true;FU.pompe=pompe;FU.l=depart_local;FU.sens=depart_local.x<0?-1.f:1.f;FU.t0=temps;flaque_n=0;}
static void bris_suit(V p){
 if(FU.va){if(!existe(FU.pompe)||temps-FU.t0>R.fuite)fuite_fin();else{V b=monde(FU.pompe,FU.l);
   if(!FU.id&&temps>=FU.essai){FU.essai=temps+.3;if(N<bool>(NN::STREAMING::HAS_NAMED_PTFX_ASSET_LOADED,uint32_t{J_PAQUET})){fx_regle();N(NN::GRAPHICS::USE_PARTICLE_FX_ASSET,uint32_t{J_PAQUET});FU.id=N<int32_t>(NN::GRAPHICS::_START_PTFX_LOOPED_ON_ENTITY,uint32_t{J_EFFET},FU.pompe,FU.l,V{0,2.3f*FU.sens,0},R.jet_taille,false,false,false,false,int32_t{0});dit("fuite a la pompe : %s",FU.id?"oui":"REFUSEE");if(FU.id)son(7);else if(temps-FU.t0>3)fuite_fin();}}
   if(FU.id){son_vol(7,L(b-p));if(temps>=FU.pas_){FU.pas_=temps+.05;V dir=U(monde(FU.pompe,FU.l+V{.7457f*FU.sens,0,-.6663f})-b),a=b+dir*.12f,vv=dir*(jet_v*R.jet_taille),so,n;for(int i=0;i<12;i++){V c=a+vv*.06f+V{0,0,-FX_G*.5f*.0036f};if(rayon(a,c,so,n)){if(n.z>.6f){float g=(float)(temps-FU.t0),k=.8f*std::sqrt(std::min(1.f,g/R.fuite));flaque(so+V{std::cos(g*1.2f)*k,std::sin(g*1.2f)*k,0});}break;}a=c;vv.z-=FX_G*.06f;}}}}}
 if(BR.pist.valid()){if(!existe(BR.pist)){BR.pist=H{};bris_fin();}else{V q=lieu(BR.pist);if(!BR.vu&&temps-BR.tombe>1.6){BR.vu=true;V so,n;bool sol=rayon(BR.d+V{0,0,.3f},BR.d-V{0,0,4},so,n);dit("pistolet tombe : parti de %.2f, arrive a %.2f, sol %s %.2f",BR.d.z,q.z,sol?"a":"INCONNU",sol?so.z:0);
    if(sol&&(q.z<so.z-.3f||q.z>so.z+.5f)){N(NN::ENTITY::SET_ENTITY_COORDS,BR.pist,so+V{0,0,.06f},false,false,false,0.f);N(NN::ENTITY::FREEZE_ENTITY_POSITION,BR.pist,true);dit("pistolet pose par terre a la main");}}
   if(L(q-p)>60||temps-BR.tombe>300)bris_fin();}}
 if(BR.pompe.valid()&&!FU.va){if(!existe(BR.pompe))BR.pompe=H{};else if(L(lieu(BR.pompe)-p)>60||temps-BR.t0>180)pompe_rend();}}
static void laisse_tomber(){V d=lieu(pistolet);N(NN::ENTITY::DETACH_ENTITY,pistolet,true,true);N(NN::ENTITY::SET_ENTITY_COLLISION,pistolet,true,true,false);N(NN::ENTITY::SET_ENTITY_DYNAMIC,pistolet,true);N(NN::PHYSICS::ACTIVATE_PHYSICS,pistolet);BR.pist=pistolet;BR.corde=corde;BR.tombe=temps;BR.d=d;BR.vu=false;pistolet=corde=H{};}
static void range(const char*pourquoi){dit("rangement : %s",pourquoi);TR.but=0;TR.ferme=-1;jet_fin();if(!FU.va)jet_charge(false);vise_av=tir_av=false;doigts_jeu(false);doigts_fin();son_fin(2);geste_fin();oublie(inv_pompe);oublie(inv_trappe);efface_corde();if(existe(pistolet)){N(NN::ENTITY::DETACH_ENTITY,pistolet,false,false);alignas(16) H h=pistolet;N(NN::OBJECT::DELETE_OBJECT,(const void*)&h);}
 pistolet=H{};tuyau_pompe(false);tuyau_cache=false;pompe=voiture=H{};demande=en_main=arrache=coupe=false;cherche_t=temps+1;if(etat!=REPOS)va(REPOS);}

static const char*POMPES[]={"prop_am_gaspump_01a","prop_am_gaspump_247_01a","prop_am_gaspump_arrow_01a","prop_am_gaspump_globe_01a","prop_am_gaspump_ltd_01a","prop_am_gaspump_ron_01a","prop_am_gaspump_xero_01a","prop_am_gaspump_vintage_01a","prop_am_gaspump_vintage_02a","prop_am_marina_gaspump_01a"};
static void cherche_pompe(V moi_p){static std::vector<uint64_t>m;if(m.empty())for(auto n:POMPES)m.push_back(G::model_hash64(n));H mieux{};float dm=9;uint64_t mm=0;
 auto essai=[&](H h,uint64_t k){float d=L2(lieu(h)-moi_p);if(d<dm)dm=d,mieux=h,mm=k;};
 // la recherche du jeu ignore les objets poses avec la carte : on lance des rayons autour du joueur et on lit le modele touche
 static float tour=0;static std::vector<uint64_t>dits;if(pompe.valid()&&existe(pompe)&&L2(lieu(pompe)-moi_p)<3.5f)essai(pompe,pompe_modele);
 else{tour+=.13f;for(int i=0;i<12;i++){float w=tour+i*.5236f;V a=moi_p,b=moi_p+V{std::cos(w)*3.2f,std::sin(w)*3.2f,0};a.z+=.1f;b.z+=.1f;int q=N<int32_t>(NN::SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE,a,b,int32_t{511},ped,int32_t{7});if(!q)continue;
  alignas(32)BYTE hit[32]{},fin[32]{},nor[32]{};alignas(32)H e[2]{};N(NN::SHAPETEST::GET_SHAPE_TEST_RESULT,q,(const void*)hit,(const void*)fin,(const void*)nor,(const void*)e,false);int touche;memcpy(&touche,hit,4);if(!touche||!e[0].valid()||!existe(e[0]))continue;
  uint64_t k=N<uint64_t>(NN::ENTITY::GET_ENTITY_MODEL,e[0]);if(std::find(m.begin(),m.end(),k)!=m.end())essai(e[0],k);else if(dits.size()<60&&std::find(dits.begin(),dits.end(),k)==dits.end()){dits.push_back(k);dit("vu autour : modele %016llx a %.1f m",(unsigned long long)k,L2(lieu(e[0])-moi_p));}}}
 if(!mieux.valid()){pompe=H{};return;}V l=local(mieux,moi_p);V a{.48f,-.325f,.848f},b{-.48f,.325f,.848f};int c=L2(l-a)<=L2(l-b)?1:2;
 if(!(pompe.lo==mieux.lo&&pompe.hi==mieux.hi)||c!=cote){pompe=mieux;cote=c;pompe_modele=mm;tuyau_cache=false;char q[40];snprintf(q,40,"Hose_%02d_RopeStart",c);int i=os(pompe,q);depart_local=i>=0?local(pompe,os_monde(pompe,i)):V{c==1?.615f:-.615f,c==1?.001f:-.001f,1.853f};
  snprintf(q,40,"Hose_%02d_RopeEnd",c);int k=os(pompe,q);pose_local=k>=0?local(pompe,os_monde(pompe,k)):(c==1?V{.48f,-.357f,.85f}:V{-.48f,.356f,.867f});if(L(depart_local)>4||L(pose_local)>4){depart_local={c==1?.615f:-.615f,0,1.853f};pose_local={c==1?.48f:-.48f,c==1?-.357f:.357f,.85f};}
  size_t n=0;while(m[n]!=mm)n++;place_pistolet(POMPES[n],c);dit("pompe %s cote %d, os %d/%d, tuyau (%.2f %.2f %.2f)",POMPES[n],c,i,k,depart_local.x,depart_local.y,depart_local.z);}}
static void cherche_voiture(V p){H h{};for(int f:{70,127,0}){h=N<H>(NN::VEHICLE::GET_CLOSEST_VEHICLE,p,6.f,uint64_t{0},int32_t{f});if(h.valid()&&existe(h))break;h=H{};}
 if(!h.valid()){voiture=H{};oublie(inv_trappe);return;}bool neuf=!(h.lo==voiture.lo&&h.hi==voiture.hi);voiture=h;int i=os(h,"fuel_cap");if(i>=0&&!trappe_a(h))trappe_l=local(h,os_monde(h,i));
 if(i<0||L(trappe_l)<.05f||L(trappe_l)>12){alignas(16)G::AlignedVec3 a,b;N(NN::MISC::GET_MODEL_DIMENSIONS,N<uint64_t>(NN::ENTITY::GET_ENTITY_MODEL,h),(const void*)&a,(const void*)&b);trappe_l={a.x*.93f,a.y*.62f,a.z+(b.z-a.z)*.6f};i=-1;}
 trappe=monde(h,trappe_l);genre=std::fabs(trappe_l.x)<.35f?2:trappe_l.z>.62f?1:0;if(neuf)dit("voiture proche, trappe os %d (%.2f %.2f %.2f) genre %d",i,trappe_l.x,trappe_l.y,trappe_l.z,genre);}
static std::string g_voiture(const char*q){static const char*g[]={"sedan","suv","bike"};return std::string(q)+"_"+g[genre]+"_"+(trappe_l.x<=0?"l":"r");}
static void tourne(V p){N(NN::TASK::TASK_TURN_PED_TO_FACE_COORD,ped,p,int32_t{700});}

static void demande_modeles(bool oui){static bool charge=false;if(charge==oui)return;charge=oui;for(auto q:{"jason","lucia"}){uint32_t d=D(q);N(oui?NN::STREAMING::REQUEST_ANIM_DICT:NN::STREAMING::REMOVE_ANIM_DICT,d);}}
static void pas(double dt){
 temps+=dt;compteur(dt);if(!pret){pret=true;if(hote.resolve_native_name("VISE::_SET_INTERACTION_PROMPT_TEXT",&h_texte)!=VISE_OK)h_texte=0;if(hote.resolve_native_name("VISE::_CREATE_OBJECT",&h_objet)!=VISE_OK)h_objet=0;dit("pret, texte d'invite %s, creation d'objet %s",h_texte?"oui":"NON",h_objet?"oui":"NON");}
 static double reg_v=-9;if(temps-reg_v>1){reg_v=temps;if(lis_reg()&&en_main&&existe(pistolet))en_main_();}
 trappe_suit(dt);if(!R.actif||!h_objet){fuite_fin();bris_fin();if(etat!=REPOS||inv_pompe.id)range("desactive");return;}
 ped=N<H>(NN::PLAYER::PLAYER_PED_ID);if(!existe(ped)){if(etat!=REPOS||inv_pompe.id)range("plus de personnage");return;}V p=lieu(ped);if(!G::is_finite(p))return;double t=temps-depuis;bris_suit(p);
 bool gene=N<bool>(NN::PED::IS_PED_IN_ANY_VEHICLE,ped,false,false,false)||N<bool>(NN::ENTITY::IS_ENTITY_DEAD,ped);
 if(etat==REPOS){if(temps<cherche_t&&!pompe.valid())return;if(gene){if(inv_pompe.id)oublie(inv_pompe);pompe=H{};cherche_t=temps+.7;return;}
  if(temps>=cherche_t){cherche_t=temps+.5;cherche_pompe(p);demande_modeles(pompe.valid()||BR.pompe.valid());}
  if(!pompe.valid()){oublie(inv_pompe);return;}V q=monde(pompe,pose_local);if(L2(q-p)>R.portee_pompe||BR.pompe.valid()&&BR.pompe.lo==pompe.lo&&BR.pompe.hi==pompe.hi&&BR.cote==cote){oublie(inv_pompe);return;}
  if(invite(inv_pompe,q,T_("Prendre le pistolet","Take the nozzle"))){oublie(inv_pompe);fuite_fin();homme=N<bool>(NN::PED::IS_PED_MALE,ped);tourne(q);demande_p=q;prise_t=-1;prise_d=9;demande=N<int32_t>(h_objet,G::model_hash64("prop_am_gaspump_handle_01a"),q,false)!=0;corde_faite=false;dit("pistolet demande : %s",demande?"oui":"REFUSE");jet_charge(R.jet);N(NN::WEAPON::SET_CURRENT_PED_WEAPON,ped,uint32_t{0xA2719263},true,int32_t{0},false,false,int32_t{0});va(PRISE);geste("enter");son_init();}
  return;}
 bool pl=existe(pompe);if(!pl&&!arrache){range("la pompe n'existe plus");return;}
 if(pistolet.valid()&&!existe(pistolet)){range("le pistolet n'existe plus");return;}
 V depart=pl?monde(pompe,depart_local):p;
 if(etat==PRISE){if(!pistolet.valid()){for(bool b:{true,false}){H h=N<H>(NN::OBJECT::GET_CLOSEST_OBJECT_OF_TYPE,demande_p,t<.4?.25f:1.f,G::model_hash64("prop_am_gaspump_handle_01a"),uint64_t{0},b);if(h.valid()&&existe(h)&&!(h.lo==BR.pist.lo&&h.hi==BR.pist.hi)){pistolet=h;break;}}
    if(pistolet.valid()){N(NN::ENTITY::SET_ENTITY_COLLISION,pistolet,false,false,false);N(NN::ENTITY::SET_ENTITY_VISIBLE,pistolet,false);dit("pistolet arrive en %.2f s",t);}else if(!demande||t>8||gene){range(gene?"interrompu":"le pistolet n'est pas venu");return;}else return;}
  if(gene){range("interrompu");return;}if(!en_main){if(t>.15)main_vers_pompe();bool la=t>=R.t_prise;if(pist_ok){float d=L(os_monde(ped,os_main())-poignee_pompe());if(t>.35&&prise_d<.3f&&d>prise_d+.012f)la=true;else if(t<R.t_prise+.25)la=la&&d<.06f;prise_d=std::min(prise_d,d);if(la)dit("prise a %.2f s, main a %.0f cm du pistolet de la pompe",t,d*100);}if(la)en_main_();return;}
  if(prise_t<0){prise_t=temps;if(pist_ok)glisse(0);N(NN::ENTITY::SET_ENTITY_VISIBLE,pistolet,true);tuyau_pompe(true);son(0);return;}if(pist_ok&&prise_t<1e9){float k=(float)(temps-prise_t)/.2f;if(k>=1){en_main_();prise_t=1e9;}else glisse(k);}
  if(R.corde&&!corde_faite&&prise_t>=1e9||R.corde&&!corde_faite&&!pist_ok){corde_faite=true;cree_corde();}if(en_main&&corde_faite+!R.corde&&t>=R.d_prise){if(pist_ok&&prise_t<1e9)en_main_();prise_t=1e9;geste_fin();va(MAIN);}return;}
 if(etat==RACCROCHE){if(pistolet.valid()&&pist_ok&&t<R.t_raccroche){main_vers_pompe();float k=(float)(R.t_raccroche-.05-t)/.2f;if(k<1){doigts_fin();glisse(k);}}if(t>=R.t_raccroche&&pistolet.valid()){doigts_fin();son(1);efface_corde();alignas(16)H h=pistolet;N(NN::ENTITY::DETACH_ENTITY,pistolet,false,false);N(NN::OBJECT::DELETE_OBJECT,(const void*)&h);pistolet=H{};en_main=false;tuyau_pompe(false);}if(t>=R.d_raccroche)range("raccroche");return;}
 V tenu=lieu(pistolet);float tire=L(tenu-depart);
 if(etat==PLEIN&&existe(voiture)){V o=monde(voiture,trappe_l);if(!coupe&&L(o-trappe0)>.25f){coupe=true;son_fin(2);dit("la voiture bouge : plein arrete");}
  if(coupe&&tire>std::max(R.longueur-.1f,tire0+.3f)){arrache_tuyau(tire);va(TRAINE);return;}}
 if(!arrache&&tire>std::max(R.longueur,etat==PLEIN?tire0+.3f:0)+.6f){range("tuyau trop tire");return;}
 if(en_main&&(gene||N<bool>(NN::PED::IS_PED_RAGDOLL,ped))){range("en voiture, tombe ou mort");return;}
 if(verif>0&&existe(voiture)&&--verif==0){V a=monde(voiture,vise_l),b=monde(pistolet,BOUT);float e=L(a-b);if(e>.06f){dit("pose : ecart %.2f m avec l'ordre %d",e,ORDRES[ordre_i]);if(++essais>=6)ordre_i=0;else ordre_i=(ordre_i+1)%6;attache_trappe();if(essais>=6){verif=0;dit("pose : aucun ordre ne tombe juste");}}else dit("pose : ecart %.3f m, ordre %d",e,ORDRES[ordre_i]);}
 ps.demande(en_main&&etat==MAIN&&R.jet&&!arrache);
 if(existe(ped)){doigts_jeu(R.prise_jeu&&en_main&&!geste_joue);if(!R.prise_jeu&&en_main)doigts(dt);}
 if(etat==MAIN){if(jet(p,dt))return;if(temps>=veh_t){veh_t=temps+.4;cherche_voiture(p);}V q=monde(pompe,pose_local);
  if(voiture.valid()&&existe(voiture)&&L2(trappe-p)<R.portee_trappe&&N<float>(NN::ENTITY::GET_ENTITY_SPEED,voiture)<.4f){if(invite(inv_trappe,trappe,T_("Mettre l'essence","Fill up"))){oublie(inv_trappe);oublie(inv_pompe);tourne(trappe);va(MET);trappe_ouvre(voiture);geste(g_voiture("put_nozzle").c_str());return;}}else oublie(inv_trappe);
  if(L2(q-p)<R.portee_pompe){if(invite(inv_pompe,q,T_("Raccrocher le pistolet","Hang up the nozzle"))){oublie(inv_trappe);oublie(inv_pompe);tourne(q);va(RACCROCHE);geste("exit");}}else oublie(inv_pompe);return;}
 if(!existe(voiture)){range("la voiture n'existe plus");return;}trappe=monde(voiture,trappe_l);
 if(etat==MET){if(en_main&&t>=R.t_met){pose_trappe();son(0);}if(!en_main&&t>=R.d_met){geste_fin();capacite=niveau=0;alignas(8)float c=0,n=0;N(NN::VEHICLE::_GET_VEHICLE_PETROL_CAPACITY_AND_LEVEL,voiture,(const void*)&c,(const void*)&n);capacite=c;niveau0=niveau=c>0&&std::isfinite(n)?std::clamp(n/c,0.f,1.f):.4f;verse=0;rempli=coupe=false;trappe0=trappe;tire0=tire;dit("reservoir %.1f, niveau %.1f (%.0f %%)",c,n,niveau*100);son(2);va(PLEIN);}return;}
 if(etat==TRAINE){if(L2(trappe-p)>80){range("voiture partie avec le tuyau");return;}
  if(!gene&&L2(trappe-p)<R.portee_trappe&&N<float>(NN::ENTITY::GET_ENTITY_SPEED,voiture)<.4f){if(invite(inv_trappe,trappe,T_("Retirer le pistolet","Remove the nozzle"))){oublie(inv_trappe);tourne(trappe);va(RETIRE);}}else oublie(inv_trappe);return;}
 if(etat==PLEIN){son_vol(2,L(trappe-p));if(!rempli&&!coupe){verse+=(float)dt;niveau=std::min(1.f,niveau+(float)dt/R.duree_plein);static double pose=0;if(temps-pose>.5||niveau>=1){pose=temps;N(NN::VEHICLE::_SET_PETROL_LEVEL_FRACTION,voiture,niveau);}if(niveau>=1&&verse>=R.duree_mini){rempli=true;son_fin(2);son(3);dit("plein fait en %.1f s",verse);}}
  if(L2(trappe-p)<R.portee_trappe&&!gene){char b[64];int pc=std::min(100,(int)(niveau*20+.001f)*5);if(rempli)snprintf(b,64,T_("Retirer le pistolet (plein)","Remove the nozzle (full)"));else if(R.compteur&&GetModuleHandleW(L"ViceHook.dll"))snprintf(b,64,T_("Retirer le pistolet","Remove the nozzle"));else snprintf(b,64,T_("Retirer le pistolet (%d %%)","Remove the nozzle (%d%%)"),pc);if(invite(inv_trappe,trappe,b)){oublie(inv_trappe);son_fin(2);N(NN::VEHICLE::_SET_PETROL_LEVEL_FRACTION,voiture,niveau);tourne(trappe);va(RETIRE);}}else oublie(inv_trappe);return;}
 if(etat==RETIRE){if(!en_main&&t>=.35){en_main_();son(0);TR.ferme=temps+.45;}if(en_main&&arrache){if(t>=.8){doigts_jeu(false);doigts_fin();en_main=false;laisse_tomber();range("pistolet arrache tombe par terre");}return;}if(en_main&&t>=.6)va(MAIN);return;}
}
static void VISE_CALL tick(void*,double dt){if(casse)return;try{J.bind(hote);if(!J.ready()||!std::isfinite(dt)||dt<=0)return;pas(std::min(dt,.25));}catch(...){casse=true;dit("ARRET : exception");}}
BOOL WINAPI DllMain(HMODULE m,DWORD r,void*){if(r==DLL_PROCESS_ATTACH){moi=m;DisableThreadLibraryCalls(m);}return TRUE;}
VISE_PLUGIN_ENTRY(const vise_host_api_v1*h,vise_plugin_info_v1*info){vise::Host a(h);if(auto s=a.check();s!=VISE_OK)return s;if(hote)return VISE_ERR_ALREADY_REGISTERED;if(!a.has_capability("script_tick"))return VISE_ERR_NOT_SUPPORTED;if(auto s=vise::fill_info(info,"plein-essence","1.8.0","Refuel Mod");s!=VISE_OK)return s;
 wchar_t b[1024];GetModuleFileNameW(moi,b,1024);dossier=std::filesystem::path(b).parent_path();if(dossier.filename()==L".vise-hot")dossier=dossier.parent_path();DeleteFileW((dossier/L"plein_essence.log").c_str());lis_reg();hote=a;if(auto s=a.register_tick(tick,nullptr,&tick_h);s!=VISE_OK){hote=vise::Host(nullptr);return s;}dit("plein-essence 1.8.0 charge");return VISE_OK;}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*h){if(hote.get()!=h)return;try{J.bind(hote);if(J.ready()&&(etat!=REPOS||inv_pompe.id))range("arret du plugin");if(J.ready()&&TR.pris&&existe(TR.car))trappe_pose(0);}catch(...){}trappe_lache();crochets::enleve();casse=true;(void)hote.unregister_tick(tick_h);ps.arrete();if(xa){for(auto&v:vx)if(v){v->DestroyVoice();v=nullptr;}if(xm)xm->DestroyVoice();xa->Release();xa=nullptr;}hote=vise::Host(nullptr);}
