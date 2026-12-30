#pragma once
// Gachettes d'une manette PlayStation (USB ou Bluetooth), lues dans un fil a part, seulement quand on le demande.
#include <windows.h>
#include <hidsdi.h>
#include <setupapi.h>
#include <atomic>
#include <thread>
#include <vector>
#include <string>
#include <cstring>
struct ManettePS{std::atomic<bool>veut{false},fin{false},la{false};bool sense=true;std::atomic<int>l2{0},r2{0},rapport{0},lus{0};std::thread fil;
 HANDLE ouvre(USHORT&taille){GUID g;HidD_GetHidGuid(&g);HDEVINFO s=SetupDiGetClassDevsW(&g,nullptr,nullptr,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);if(s==INVALID_HANDLE_VALUE)return s;HANDLE ok=INVALID_HANDLE_VALUE;SP_DEVICE_INTERFACE_DATA d{sizeof d};
  for(DWORD i=0;ok==INVALID_HANDLE_VALUE&&SetupDiEnumDeviceInterfaces(s,nullptr,&g,i,&d);i++){alignas(8)BYTE b[2048];auto*t=(SP_DEVICE_INTERFACE_DETAIL_DATA_W*)b;t->cbSize=sizeof *t;if(!SetupDiGetDeviceInterfaceDetailW(s,&d,t,sizeof b,nullptr,nullptr))continue;
   std::wstring p=t->DevicePath;for(auto&c:p)c=towlower(c);if(p.find(L"054c")==p.npos)continue;HANDLE h=CreateFileW(t->DevicePath,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);if(h==INVALID_HANDLE_VALUE)continue;
   PHIDP_PREPARSED_DATA q;HIDP_CAPS c{};if(HidD_GetPreparsedData(h,&q)){HidP_GetCaps(q,&c);HidD_FreePreparsedData(q);}if(c.UsagePage==1&&(c.Usage==5||c.Usage==4)&&c.InputReportByteLength>=10&&c.InputReportByteLength<=1024){taille=c.InputReportByteLength;sense=p.find(L"05c4")==p.npos&&p.find(L"09cc")==p.npos;ok=h;}else CloseHandle(h);}
  SetupDiDestroyDeviceInfoList(s);return ok;}
 void lit(){HANDLE e=CreateEventW(nullptr,TRUE,FALSE,nullptr);while(!fin){if(!veut){Sleep(30);continue;}USHORT n=0;HANDLE h=ouvre(n);if(h==INVALID_HANDLE_VALUE){for(int i=0;i<60&&!fin;i++)Sleep(30);continue;}HidD_SetNumInputBuffers(h,4);la=true;std::vector<BYTE>b(n);
   while(!fin&&veut){OVERLAPPED o{};o.hEvent=e;ResetEvent(e);DWORD k=0;if(!ReadFile(h,b.data(),n,&k,&o)){if(GetLastError()!=ERROR_IO_PENDING)break;if(WaitForSingleObject(e,300)!=WAIT_OBJECT_0){CancelIoEx(h,&o);GetOverlappedResult(h,&o,&k,TRUE);l2=r2=0;continue;}if(!GetOverlappedResult(h,&o,&k,FALSE))break;}
    // place de L2 (R2 suit) : DualSense 31 = 6, 01 en USB = 5 ; DualShock 4 11 = 10, 01 = 8 ; 01 court en Bluetooth = 8
    int a=b[0]==0x31?6:b[0]==0x11?10:b[0]==0x01?(sense&&n<=64?5:8):-1;
    rapport=b[0]|n<<8;lus++;if(a>0&&a+1<n){l2=b[a];r2=b[a+1];}}
   CloseHandle(h);la=false;l2=r2=0;}CloseHandle(e);}
 void demande(bool v){veut=v;if(v&&!fil.joinable())fil=std::thread([this]{lit();});}
 void arrete(){fin=true;if(fil.joinable())fil.join();}
};
