// A scoped startup-presentation timer replacement. No detours or external runtime.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>
#include <d3d9.h>
#include <xmmintrin.h>
static inline LONG f2l(float f) {return _mm_cvtt_ss2si(_mm_set_ss(f));}   // CRT-free float->int

// CRT-free build: the compiler may emit memset for zero-initialised locals.
extern "C" void* __cdecl memset(void*,int,size_t);
#pragma function(memset)
extern "C" void* __cdecl memset(void* d,int v,size_t n) {
    volatile BYTE* p=(volatile BYTE*)d; while(n--) *p++=(BYTE)v; return d;
}
extern "C" int _fltused = 0;   // CRT-free build with floating point (overlay geometry)
static HMODULE self;
static bool option(const char* key,int fallback);
static const float short_legal_seconds = 0.05f;
static BYTE hash_buffer[65536];
// Accepted executables. All share build stamp 0x4b22c67e; every address this mod reads or patches
// was byte-compared between them (differences are only GOG's FOV caves, save-folder strings, the
// CPU-count loop byte at 0xdf64d0 and section padding).
struct exe_id { DWORD size; const char* name; BYTE sha[32]; };
static const exe_id accepted_exes[] = {
    {14834176,"GOG",          {0x7c,0x72,0x24,0x94,0xcb,0xae,0x05,0x6c,0x4b,0x3c,0xf3,0x9d,0x3b,0x71,0xde,0xea,0xaa,0xf3,0xc9,0x1c,0xaf,0xcc,0x92,0xc8,0x05,0x82,0x34,0x7c,0x2f,0xfa,0x7e,0x50}},
    {14839808,"Steam",        {0xc0,0xaf,0x25,0xea,0xdc,0x46,0xaf,0xa2,0x09,0xd2,0xc0,0xcb,0xc2,0xbd,0x6b,0xdf,0xca,0xf0,0xa9,0xd1,0xc7,0x60,0xd5,0x6f,0xa0,0xb6,0x59,0x28,0xaa,0x56,0x39,0x00}},
    {14839808,"Steam+CPUfix", {0x96,0xfc,0x1f,0x38,0xce,0xda,0x7e,0xf5,0x27,0xeb,0xb2,0xc8,0x21,0x5b,0x4b,0xd5,0x80,0xd5,0x2b,0x86,0x0c,0x89,0x56,0xba,0xad,0xa3,0x0e,0xb8,0xd1,0xec,0x14,0x05}},
};
static const char* exe_name = "unknown";
// CPU-count loop: GetSystemInfo -> one table slot per logical CPU, written past the end of a
// fixed-size table on many-thread CPUs (start-up crash, e.g. 16 threads). GOG ships 76 18 -> EB 18.
static const BYTE cpu_loop_gate[] = {0x8b,0x44,0x24,0x3c,0x33,0xf6,0x85,0xc0,0x89,0x45,0x44,0x76,0x18,0x8d,0x7d,0x48};
static const char* cpu_fix_result = "HIGHCORE: not attempted.\r\n";
static const BYTE timer_gate[] = {0x8b,0x0d,0x14,0x9b,0x4a,0x01,0x6a,0x02,0xe8,0xb5,0x63,0x20,0x00,0xd9,0x05,0xa8,0x58,0xff,0x00,0x8b,0x4e,0x04,0xd9,0x5e,0x08,0x89,0x0e,0xc7,0x46,0x04,0xff,0xff,0xff,0xff,0x5e};
static const BYTE tick_gate[] = {0xd9,0xee,0xd8,0x5e,0x08,0xdf,0xe0,0xf6,0xc4,0x01,0x75,0x15,0x83,0x3e,0x04,0x75,0x10,0xd9,0x05,0xa8,0x58,0xff,0x00,0xc7,0x46,0x04,0x05,0x00,0x00,0x00,0xd9,0x5e,0x08};
static const BYTE fade_in_gate[] = {0xd9,0x05,0x8c,0xb7,0xf7,0x00,0x8b,0x54,0x24,0x18,0x83,0xec,0x08,0x89,0x95,0xc8,0x00,0x00,0x00,0xd9,0x5c,0x24,0x04,0xc6,0x85,0xbc,0x00,0x00,0x00,0x00,0x8b,0xc4,0xc7,0x00,0x00,0x00,0x00,0xff,0x8b,0x0d,0x14,0x9b,0x4a,0x01,0x89,0x64,0x24,0x18,0xe8,0x0c,0xe9,0xfe,0xff};
static const BYTE fade_out_gate[] = {0xd9,0xee,0x83,0xec,0x10,0xd9,0x54,0x24,0x0c,0x8d,0x4c,0x24,0x4c,0xd9,0x54,0x24,0x08,0xd9,0x54,0x24,0x04,0xd9,0x1c,0x24,0xe8,0xd9,0xa0,0xa5,0xff,0xd9,0x05,0x8c,0xb7,0xf7,0x00,0x8b,0x10,0x51,0xd9,0x1c,0x24,0x52,0x8b,0xce,0xe8,0xb5,0xe5,0xfe,0xff};
static const BYTE preroll_gate[] = {0x8b,0x0d,0x40,0xdb,0x47,0x01,0xb2,0x08,0x84,0x91,0x13,0x03,0x00,0x00,0x75,0x1f,0xd9,0xee,0xd8,0x5e,0x5c,0xdf,0xe0,0xf6,0xc4,0x05,0x0f,0x8b,0x42,0xfe,0xff,0xff,0xd9,0x05,0xbc,0xd3,0xf7,0x00,0x08,0x91,0x13,0x03,0x00,0x00,0xd9,0x5e,0x5c};
static const BYTE preroll_init_gate[] = {0xd9,0x05,0xbc,0xd3,0xf7,0x00,0x0c,0x80,0xd9,0x5e,0x5c,0x88,0x86,0xf6,0x01,0x00,0x00};

static bool same(const BYTE* a, const BYTE* b, DWORD n) {
    for (DWORD i=0;i<n;++i) if (a[i]!=b[i]) return false;
    return true;
}
static bool read_at(ULONG_PTR a, void* b, SIZE_T n) {
    SIZE_T got=0;
    return ReadProcessMemory(GetCurrentProcess(),(void*)a,b,n,&got) && got==n;
}
static bool gate(ULONG_PTR address,const BYTE* expected,SIZE_T size) {
    BYTE actual[64];
    return size<=sizeof(actual) && read_at(address,actual,size) && same(actual,expected,(DWORD)size);
}
static void log(const char* msg) {
    char path[MAX_PATH];
    DWORD n=GetModuleFileNameA(self,path,MAX_PATH);
    if (!n || n>MAX_PATH-30) return;
    while(n && path[n-1]!='\\') --n;
    const char name[]="SaboteurSkipIntro.log";
    for (DWORD i=0;i<sizeof(name);++i) path[n+i]=name[i];
    HANDLE f=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE) return;
    DWORD len=0,w=0; while(msg[len]) ++len;
    WriteFile(f,msg,len,&w,0); CloseHandle(f);
}
static void log_hex(const BYTE* b,DWORD n) {
    char t[80]; const char* h="0123456789abcdef"; DWORD k=0;
    for(DWORD i=0;i<n && k+2<sizeof(t);++i) {t[k++]=h[b[i]>>4]; t[k++]=h[b[i]&15];}
    t[k]=0; log(t);
}
static void log_u32(const char* label,DWORD v) {
    BYTE be[4]={(BYTE)(v>>24),(BYTE)(v>>16),(BYTE)(v>>8),(BYTE)v};
    log(label); log("0x"); log_hex(be,4); log("\r\n");
}
static bool exe_identity() {
    if ((ULONG_PTR)GetModuleHandleW(0)!=0x400000) {log("IDENTITY: image base is not 0x400000.\r\n"); return false;}
    char path[MAX_PATH];
    if(!GetModuleFileNameA(0,path,MAX_PATH)) {log_u32("IDENTITY: GetModuleFileName failed, error ",GetLastError()); return false;}
    // Share everything: Steam, overlays or antivirus may hold the exe open; we only read it.
    HANDLE f=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE) {log("IDENTITY: cannot open "); log(path); log_u32(", error ",GetLastError()); return false;}
    HCRYPTPROV prov=0; HCRYPTHASH hash=0;
    bool ok=CryptAcquireContextW(&prov,0,0,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)!=0;
    if(!ok) log_u32("IDENTITY: CryptAcquireContext failed, error ",GetLastError());
    if(ok) {ok=CryptCreateHash(prov,CALG_SHA_256,0,0,&hash)!=0; if(!ok) log_u32("IDENTITY: CryptCreateHash failed, error ",GetLastError());}
    DWORD got=0,total=0;
    while(ok) {
        if(!ReadFile(f,hash_buffer,sizeof(hash_buffer),&got,0)) {log_u32("IDENTITY: ReadFile failed, error ",GetLastError()); ok=false;break;}
        if(!got) break;
        total+=got;
        if(!CryptHashData(hash,hash_buffer,got,0)) {log_u32("IDENTITY: CryptHashData failed, error ",GetLastError()); ok=false;}
    }
    BYTE digest[32]; DWORD size=32;
    if(ok) ok=CryptGetHashParam(hash,HP_HASHVAL,digest,&size,0) && size==32;
    if(ok) {
        ok=false;
        for(DWORD i=0;i<sizeof(accepted_exes)/sizeof(accepted_exes[0]);++i)
            if(total==accepted_exes[i].size && same(digest,accepted_exes[i].sha,32)) {exe_name=accepted_exes[i].name; ok=true; break;}
        if(!ok) {log("IDENTITY: unknown exe "); log(path); log_u32(" size ",total); log("IDENTITY: sha256 "); log_hex(digest,32); log("\r\n");}
    }
    if(hash) CryptDestroyHash(hash);
    if(prov) CryptReleaseContext(prov,0);
    CloseHandle(f); return ok;
}
static bool operand(ULONG_PTR address,LONG expected,LONG replacement) {
    DWORD old=0,unused=0;
    if(!VirtualProtect((void*)address,4,PAGE_EXECUTE_READWRITE,&old)) return false;
    LONG prior=InterlockedCompareExchange((volatile LONG*)address,replacement,expected);
    BOOL restored=VirtualProtect((void*)address,4,old,&unused);
    FlushInstructionCache(GetCurrentProcess(),(void*)(address-2),6);
    if(!restored) log("WARNING: code-page protection restoration failed.\r\n");
    return prior==expected;
}
static const BYTE storage_wait_gate[] = {0xd9,0x05,0x8c,0xb7,0xf7,0x00,0xd8,0x9e,0x84,0xe7,0x02,0x00,0xdf,0xe0,0xf6,0xc4,0x41,0x7b,0x0c,0x38,0x9e,0x61,0xe7,0x02,0x00,0x0f,0x84,0x2b,0x04,0x00,0x00};
static const BYTE storage_clear_gate[] = {0x80,0xbd,0x5d,0xe7,0x02,0x00,0x00,0xc6,0x85,0x61,0xe7,0x02,0x00,0x00};
static const BYTE frontend_storage_gate[] = {0xa1,0xb8,0xf4,0x20,0x01,0x33,0xf6,0x39,0xb0,0x48,0xe7,0x02,0x00,0x0f,0x85,0x84,0x15,0x00,0x00};
static void skip_startup_storage_minimum() {
    // Frontend state3 (UI.Start_LOADING) waits for save-manager op1 to finish.
    // Op1's sub-states5/7 hold it until a 2.0s minimum display timer elapses
    // unless byte +0x2e761 is set; WSLoadingMonitorTask (0x439142) sets the same
    // byte natively. Op completion (0x42e6b0) clears it, so later in-game save
    // operations keep their normal minimum. All async storage jobs still run.
    ULONGLONG end=GetTickCount64()+45000;
    while(GetTickCount64()<end) {
        ULONG_PTR game=0,save=0; LONG front=-1,op=-1,sub=-1; BYTE skip=0;
        if(!read_at(0x14a9d78,&game,4) || !game || !read_at(game+0x154,&front,4)) {Sleep(2);continue;}
        if(front>3) {log("STORAGE: frontend passed state3; no write.\r\n");return;}
        if(front!=3 || !read_at(0x120f4b8,&save,4) || !save || !read_at(save+0x2e748,&op,4) || op!=1 ||
           !read_at(save+0x2e750,&sub,4) || sub<1 || sub>7 || !read_at(save+0x2e761,&skip,1)) {Sleep(2);continue;}
        if(skip) {log("STORAGE: native skip flag already set.\r\n");return;}
        ULONG_PTR confirm=0; LONG confirm_op=-1;
        if(!read_at(0x120f4b8,&confirm,4) || confirm!=save || !read_at(save+0x2e748,&confirm_op,4) || confirm_op!=1) continue;
        *(volatile BYTE*)(save+0x2e761)=1;
        log("STORAGE: startup profile op1 minimum-display wait skipped via native flag +0x2e761.\r\n");
        return;
    }
    log("STORAGE: bounded observation expired; native behavior retained.\r\n");
}
static const BYTE splash_fade_gate[] = {0x0f,0x84,0x14,0x01,0x00,0x00,0xd9,0xe8,0x83,0xec,0x08,0x8b,0xc4,0xd9,0x5c,0x24,0x04,0xc7,0x00,0x00,0x00,0x00,0xff,0x8b,0x0d,0x14,0x9b,0x4a,0x01,0x89,0x64,0x24,0x18,0xe8,0x49,0xe7,0xfe,0xff};
static const BYTE debounce_set_gate[] = {0x8b,0x44,0x24,0x18,0x50,0xe8,0xab,0x35,0x69,0x00,0xd9,0x05,0x3c,0xb1,0xf7,0x00,0x83,0xc4,0x04,0xd9,0x9e,0x14,0x03,0x00,0x00,0x5f,0x89,0x86,0x1c,0x03,0x00};
static const BYTE debounce_tick_gate[] = {0xd9,0xee,0xd8,0x9e,0x14,0x03,0x00,0x00,0x83,0xc4,0x0c,0xdf,0xe0,0xf6,0xc4,0x05,0x7a,0x18,0xd9,0x86,0x14,0x03,0x00,0x00,0xd8,0xa4,0x24,0x88,0x01,0x00,0x00,0xd9,0x9e,0x14,0x03,0x00,0x00};
static const BYTE limiter_init_gate[] = {0xd9,0x05,0x20,0x99,0xfb,0x00,0xa2,0xa4,0x1c,0x4e,0x01,0xd9,0x1d,0x9c,0x1c,0x4e,0x01};
static const BYTE limiter_tick_gate[] = {0x83,0xec,0x10,0x56,0x8b,0xf1,0xd9,0x46,0x18,0x0f,0xb6,0x46,0x54,0xd9,0x5e,0x50,0x51,0xd9,0x46,0x4c,0xd9,0x1c,0x24,0x50,0xe8,0x63,0xfd,0xff,0xff};
static const BYTE limiter_sleep_gate[] = {0x6a,0x01,0xff,0x15,0x2c,0x11,0xf7,0x00};
static const BYTE tip_gate[] = {0xd9,0x05,0x00,0x7c,0xf8,0x00,0xd8,0x99,0xdc,0x00,0x00,0x00,0xdf,0xe0,0xf6,0xc4,0x05,0x7a,0x06,0xb8,0x01,0x00,0x00,0x00,0xc3,0x33,0xc0,0xc3};
static const BYTE tip_state6_gate[] = {0x39,0xb7,0x50,0x01,0x00,0x00,0x0f,0x85,0xac,0x0e,0x00,0x00,0x8b,0xcd,0xe8,0xbc,0xf0,0xff,0xff,0x84,0xc0};
static const BYTE tip_tick_gate[] = {0xd9,0x86,0xdc,0x00,0x00,0x00,0xd8,0xa4,0x24,0x38,0x02,0x00,0x00,0xd9,0x5c,0x24,0x10,0xd9,0x44,0x24,0x10,0xd9,0x96,0xdc,0x00,0x00,0x00};
static bool uncap_enabled=false, tip_enabled=false, exposure_enabled=false, prefetch_enabled=false;
static const BYTE device_gate[] = {0x8b,0x0d,0xe8,0xff,0x5c,0x01,0x8b,0x81,0x68,0x5f,0x00,0x00};   // 0x7c93af mov ecx,[0x15cffe8]; mov eax,[ecx+0x5f68]
static const BYTE notice_gate[] = {0x38,0x5d,0x08,0x75,0x09,0x8b,0xcd,0xe8,0x3b,0xe6,0xff,0xff,0xeb,0x32,0x88,0x5d,0x08,0xeb,0x2d};
static const BYTE request_gate[] = {0x8b,0x44,0x24,0x10,0x8b,0x54,0x24,0x0c,0x50,0x8b,0x44,0x24,0x0c,0x52,0x8b,0x54,0x24,0x0c,0x50,0x51,0x8b,0xc4,0x89,0x10,0xe8,0x33,0xff,0xff,0xff,0xc2,0x10,0x00};
static const BYTE enqueue_gate[] = {0x56,0x68,0xa0,0xb1,0x4a,0x01,0x8b,0xf1,0xff,0x15,0x3c,0x11,0xf7,0x00,0x8b,0x8e,0xf8,0xd5,0x00,0x00,0x83,0xf9,0x28,0x7c};
// 0x7c9420: when byte 0x143cef5 is set, exposure is computed from constants instead of the
// per-frame GetRenderTargetData+LockRect luminance readback (0x7c9340) that serialises CPU/GPU.
static const BYTE exposure_gate[] = {0x83,0xec,0x48,0x80,0x3d,0xf5,0xce,0x43,0x01,0x00};
// ---- Startup logo overlay (INI LogoOverlay=1) ----------------------------------------------------------
// Chains IDirect3DDevice9::Present (vtable slot 17). While overlay_on, every presented frame is cleared to
// black and the Saboteur logo is composited on top, so the 3D menu scene initialises underneath unexposed.
// Animation reproduces the legal-screen movie measured from captures (2026-12-01, capanim): the red fleur
// starts bright and fades in ~0.39 s, then a slow glow ("breathing", period 1.69 s, peak 14 %) while the text
// stays. frame = dim + a(t)*(bright-dim), blended in fixed function (BLENDFACTORALPHA, TEXTUREFACTOR alpha=a);
// t = QueryPerformanceCounter time since the first overlay frame (independent of engine frame cadence).
// Both key frames (scripts\SaboteurSkipIntro_logo_bright.raw / _logo_dim.raw, BGRA) are read once at load.
// overlay_on is cleared by the monitor thread on the first poll where all native readiness conditions hold.
static bool overlay_enabled=false, overlay_hooked=false, notice_enabled=false;
static volatile LONG overlay_on=0;
typedef HRESULT (__stdcall* PresentFn)(IDirect3DDevice9*,const RECT*,const RECT*,HWND,const RGNDATA*);
static PresentFn orig_present=0;
static BYTE *logo_px=0,*dim_px=0; static DWORD logo_w=0,logo_h=0;
static IDirect3DTexture9 *logo_tex=0,*dim_tex=0;
static LARGE_INTEGER qpf, anim_start, last_present; static bool anim_started=false;
static volatile LONG present_frames=0, present_slow=0, present_max_us=0, presenter_frames=0, presenter_inscene=0;
struct LogoVertex {float x,y,z,rhw,u,v;};
static BYTE* read_raw(const char* name,DWORD* w,DWORD* h) {
    char path[MAX_PATH]; DWORD n=GetModuleFileNameA(self,path,MAX_PATH); if(!n || n>MAX_PATH-40) return 0;
    while(n && path[n-1]!='\\') --n;
    DWORD i=0; for(;name[i];++i) path[n+i]=name[i]; path[n+i]=0;
    HANDLE f=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0); if(f==INVALID_HANDLE_VALUE) return 0;
    DWORD hdr[2]={0,0},got=0; BYTE* px=0;
    if(ReadFile(f,hdr,8,&got,0) && got==8 && hdr[0] && hdr[1] && hdr[0]<=4096 && hdr[1]<=4096) {
        DWORD bytes=hdr[0]*hdr[1]*4; px=(BYTE*)VirtualAlloc(0,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if(px && !(ReadFile(f,px,bytes,&got,0) && got==bytes)) px=0;
        *w=hdr[0]; *h=hdr[1];
    }
    CloseHandle(f); return px;
}
static void load_logo() {
    DWORD w2=0,h2=0;
    logo_px=read_raw("SaboteurSkipIntro_logo_bright.raw",&logo_w,&logo_h);
    dim_px=read_raw("SaboteurSkipIntro_logo_dim.raw",&w2,&h2);
    if(!logo_px || !dim_px || w2!=logo_w || h2!=logo_h) {logo_px=0; log("OVERLAY: logo key frames missing.\r\n");}
    QueryPerformanceFrequency(&qpf);
}
static float cos_approx(float x) {   // CRT-free cosine, |error| < 1e-3 on [-pi,pi]
    const float pi=3.14159265f, tau=6.2831853f;
    while(x>pi) x-=tau; while(x<-pi) x+=tau;
    float x2=x*x; return 1.0f-x2*(0.5f-x2*(1.0f/24.0f-x2*(1.0f/720.0f-x2/40320.0f)));
}
static float anim_weight(float t) {
    float intro=1.0f-t/0.39f; if(intro<0) intro=0;
    float breath=0.0f; if(t>0.39f) breath=0.07f*(1.0f-cos_approx(6.2831853f*(t-0.39f)/1.69f));
    return intro>breath?intro:breath;
}
static IDirect3DTexture9* make_texture(IDirect3DDevice9* d,const BYTE* px) {
    IDirect3DTexture9* t=0;
    if(FAILED(d->CreateTexture(logo_w,logo_h,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&t,0))) return 0;
    D3DLOCKED_RECT lr;
    if(SUCCEEDED(t->LockRect(0,&lr,0,0))) {
        for(DWORD y=0;y<logo_h;++y) {
            BYTE* dst=(BYTE*)lr.pBits+y*lr.Pitch; const BYTE* src=px+y*logo_w*4;
            for(DWORD x=0;x<logo_w*4;++x) dst[x]=src[x];
        }
        t->UnlockRect(0);
    }
    return t;
}
static void draw_overlay(IDirect3DDevice9* d) {
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    if(!anim_started) {anim_start=now; last_present=now; anim_started=true;}
    LONG gap_us=f2l((float)(LONG)(now.QuadPart-last_present.QuadPart)*1000000.0f/(float)(LONG)qpf.QuadPart); last_present=now;
    InterlockedIncrement(&present_frames); if(gap_us>20000) InterlockedIncrement(&present_slow);
    if(gap_us>present_max_us) present_max_us=gap_us;
    float t=(float)(LONG)(now.QuadPart-anim_start.QuadPart)/(float)(LONG)qpf.QuadPart;
    float a=anim_weight(t); if(a<0) a=0; if(a>1) a=1;
    IDirect3DStateBlock9* sb=0; if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&sb))) return;
    IDirect3DSurface9 *bb=0,*oldrt=0,*oldds=0;
    d->GetRenderTarget(0,&oldrt); d->GetDepthStencilSurface(&oldds);
    if(SUCCEEDED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb))) {
        D3DSURFACE_DESC desc; bb->GetDesc(&desc);
        d->SetRenderTarget(0,bb); d->SetDepthStencilSurface(0);
        D3DVIEWPORT9 vp={0,0,desc.Width,desc.Height,0.0f,1.0f}; d->SetViewport(&vp);
        d->Clear(0,0,D3DCLEAR_TARGET,0xff000000,1.0f,0);
        if(!logo_tex && logo_px) logo_tex=make_texture(d,logo_px);
        if(!dim_tex && dim_px) dim_tex=make_texture(d,dim_px);
        if(logo_tex && dim_tex && SUCCEEDED(d->BeginScene())) {
            d->SetVertexShader(0); d->SetPixelShader(0); d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
            d->SetRenderState(D3DRS_ZENABLE,FALSE); d->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
            d->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE); d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
            d->SetRenderState(D3DRS_LIGHTING,FALSE); d->SetRenderState(D3DRS_FOGENABLE,FALSE);
            d->SetRenderState(D3DRS_STENCILENABLE,FALSE); d->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);
            d->SetRenderState(D3DRS_COLORWRITEENABLE,0xf); d->SetRenderState(D3DRS_SRGBWRITEENABLE,FALSE);
            d->SetRenderState(D3DRS_CLIPPLANEENABLE,0);
            d->SetRenderState(D3DRS_TEXTUREFACTOR,((DWORD)f2l(a*255.0f+0.5f))<<24);
            d->SetTexture(0,logo_tex); d->SetTexture(1,dim_tex);
            d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1); d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
            d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1); d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);
            d->SetTextureStageState(0,D3DTSS_TEXCOORDINDEX,0);
            d->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_BLENDFACTORALPHA);   // bright*a + dim*(1-a)
            d->SetTextureStageState(1,D3DTSS_COLORARG1,D3DTA_CURRENT); d->SetTextureStageState(1,D3DTSS_COLORARG2,D3DTA_TEXTURE);
            d->SetTextureStageState(1,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1); d->SetTextureStageState(1,D3DTSS_ALPHAARG1,D3DTA_CURRENT);
            d->SetTextureStageState(1,D3DTSS_TEXCOORDINDEX,0);
            d->SetTextureStageState(2,D3DTSS_COLOROP,D3DTOP_DISABLE);
            for(DWORD s=0;s<2;++s) {
                d->SetSamplerState(s,D3DSAMP_MINFILTER,D3DTEXF_LINEAR); d->SetSamplerState(s,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
                d->SetSamplerState(s,D3DSAMP_MIPFILTER,D3DTEXF_NONE); d->SetSamplerState(s,D3DSAMP_SRGBTEXTURE,FALSE);
                d->SetSamplerState(s,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP); d->SetSamplerState(s,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
            }
            float s=(float)desc.Height/1600.0f, w=logo_w*s, h=logo_h*s;
            float x0=(desc.Width-w)*0.5f-0.5f, y0=(desc.Height-h)*0.5f-0.5f;
            LogoVertex v[4]={{x0,y0,0,1,0,0},{x0+w,y0,0,1,1,0},{x0,y0+h,0,1,0,1},{x0+w,y0+h,0,1,1,1}};
            d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,v,sizeof(LogoVertex));
            d->EndScene();
        }
        bb->Release();
    }
    d->SetRenderTarget(0,oldrt); d->SetDepthStencilSurface(oldds);
    if(oldrt) oldrt->Release();
    if(oldds) oldds->Release();
    sb->Apply(); sb->Release();
}
static HRESULT __stdcall overlay_present(IDirect3DDevice9* d,const RECT* a,const RECT* b,HWND w,const RGNDATA* r) {
    static bool reported=false;
    if(!reported) {
        reported=true; D3DDEVICE_CREATION_PARAMETERS cp;
        if(SUCCEEDED(d->GetCreationParameters(&cp))) {
            char m[96]; int i=0; const char* p="OVERLAY: device behavior flags=0x"; while(*p) m[i++]=*p++;
            for(int k=7;k>=0;--k) m[i++]="0123456789abcdef"[(cp.BehaviorFlags>>(k*4))&15];
            p=" present_tid="; while(*p) m[i++]=*p++;
            DWORD tid=GetCurrentThreadId(); char dd[12]; int n=0; do{dd[n++]=(char)('0'+tid%10); tid/=10;}while(tid&&n<11); while(n) m[i++]=dd[--n];
            m[i++]='\r'; m[i++]='\n'; m[i]=0; log(m);
        }
    }
    if(overlay_on) draw_overlay(d);
    else if(logo_tex || dim_tex) {if(logo_tex) logo_tex->Release(); if(dim_tex) dim_tex->Release(); logo_tex=dim_tex=0;}
    return orig_present(d,a,b,w,r);
}
static void log_present_stats() {
    char m[160]; int i=0; const char* p="OVERLAY: presents=";
    LONG vals[5]={present_frames,present_slow,present_max_us/1000,presenter_frames,presenter_inscene}; const char* lab[5]={"OVERLAY: presents="," gaps>20ms="," max_gap_ms="," presenter_frames="," presenter_skipped_in_scene="};
    for(int k=0;k<5;++k) {
        p=lab[k]; while(*p) m[i++]=*p++;
        char d[12]; int n=0; LONG v=vals[k]; do{d[n++]=(char)('0'+v%10); v/=10;}while(v&&n<11);
        while(n) m[i++]=d[--n];
    }
    m[i++]='\r'; m[i++]='\n'; m[i]=0; log(m);
}
// ---- Independent logo presenter (V0.15b) ----------------------------------------------------------------
// The engine stops submitting frames for up to ~140 ms during synchronous loading (measured: 32-39 gaps
// > 20 ms per startup). The device is created with D3DCREATE_MULTITHREADED (flags 0x54), so a separate
// thread may present. BeginScene/EndScene (vtable 41/42) are chained to track whether the game is inside a
// scene; the critical section keeps the game from opening a scene while the presenter draws, and the
// presenter only draws when the game is outside a scene and has not presented for >= 12 ms.
static bool presenter_enabled=false;
typedef HRESULT (__stdcall* SceneFn)(IDirect3DDevice9*);
static SceneFn orig_begin=0, orig_end=0;
static CRITICAL_SECTION scene_cs; static volatile LONG game_in_scene=0, presenter_scene=0;
static IDirect3DDevice9* overlay_device=0;
static HRESULT __stdcall overlay_begin(IDirect3DDevice9* d) {
    if(!presenter_scene) {EnterCriticalSection(&scene_cs); game_in_scene=1; LeaveCriticalSection(&scene_cs);}
    return orig_begin(d);
}
static HRESULT __stdcall overlay_end(IDirect3DDevice9* d) {
    HRESULT hr=orig_end(d);
    if(!presenter_scene) game_in_scene=0;
    return hr;
}
static bool chain_slot(ULONG_PTR vtab,int slot,void* hook,ULONG_PTR* orig) {
    if(!read_at(vtab+slot*4,orig,4) || !*orig) return false;
    DWORD old=0,unused=0;
    if(!VirtualProtect((void*)(vtab+slot*4),4,PAGE_READWRITE,&old)) return false;
    bool ok=InterlockedCompareExchange((volatile LONG*)(vtab+slot*4),(LONG)hook,(LONG)*orig)==(LONG)*orig;
    VirtualProtect((void*)(vtab+slot*4),4,old,&unused);
    return ok;
}
static DWORD WINAPI presenter_thread(void*) {
    LARGE_INTEGER next; QueryPerformanceCounter(&next);
    const LONG f=(LONG)qpf.QuadPart; const LONGLONG period=f/60, idle=(f/1000)*12;   // 32-bit math (CRT-free)
    while(overlay_on) {
        LARGE_INTEGER now; QueryPerformanceCounter(&now);
        if(now.QuadPart<next.QuadPart) {Sleep(1); continue;}
        next.QuadPart+=period; if(next.QuadPart<now.QuadPart) next.QuadPart=now.QuadPart+period;
        if(!anim_started || now.QuadPart-last_present.QuadPart<idle) continue;
        EnterCriticalSection(&scene_cs);
        if(game_in_scene) InterlockedIncrement(&presenter_inscene);
        if(overlay_on && !game_in_scene && overlay_device) {
            presenter_scene=1;
            draw_overlay(overlay_device);
            HRESULT hr=orig_present(overlay_device,0,0,0,0);
            presenter_scene=0;
            if(SUCCEEDED(hr)) InterlockedIncrement(&presenter_frames);
        }
        LeaveCriticalSection(&scene_cs);
    }
    return 0;
}
static void install_presenter(IDirect3DDevice9* d,ULONG_PTR vtab) {
    InitializeCriticalSection(&scene_cs);
    ULONG_PTR ob=0,oe=0;
    if(!chain_slot(vtab,41,(void*)&overlay_begin,&ob)) {log("PRESENTER: BeginScene slot busy; presenter off.\r\n");return;}
    orig_begin=(SceneFn)ob;
    if(!chain_slot(vtab,42,(void*)&overlay_end,&oe)) {log("PRESENTER: EndScene slot busy; presenter off.\r\n");return;}
    orig_end=(SceneFn)oe; overlay_device=d;
    HANDLE t=CreateThread(0,0,presenter_thread,0,0,0);
    if(t) {SetThreadPriority(t,THREAD_PRIORITY_ABOVE_NORMAL); CloseHandle(t); log("PRESENTER: independent 60 Hz logo presenter active during engine stalls.\r\n");}
}
static void install_overlay_hook() {
    ULONG_PTR renderer=0,device=0,vtab=0,orig=0;
    if(!read_at(0x15cffe8,&renderer,4) || !renderer || !read_at(renderer+0x5f68,&device,4) || !device ||
       !read_at(device,&vtab,4) || !vtab || !read_at(vtab+17*4,&orig,4) || !orig) return;
    orig_present=(PresentFn)orig;
    DWORD old=0,unused=0;
    if(!VirtualProtect((void*)(vtab+17*4),4,PAGE_READWRITE,&old)) return;
    bool ok=InterlockedCompareExchange((volatile LONG*)(vtab+17*4),(LONG)&overlay_present,(LONG)orig)==(LONG)orig;
    VirtualProtect((void*)(vtab+17*4),4,old,&unused);
    overlay_hooked=true;
    log(ok?"OVERLAY: Present chained; animated logo composited above the initialising scene.\r\n":"OVERLAY: Present slot changed concurrently; overlay not installed.\r\n");
    if(!ok) overlay_on=0;
    else if(presenter_enabled) install_presenter((IDirect3DDevice9*)device,vtab);
}
static bool menu_scene_ready(ULONG_PTR game,ULONG_PTR hud,ULONG_PTR screen) {
    // All native conditions at once (caller already checked frontend>=16 and StartScreen mode1):
    // dispatched mode1, input lockout elapsed, HUD fade inactive and clear, no cinematic pending
    // (frontend flags bit0), streamer idle (SS_NONE = step 18: no pending textures/meshes/actors).
    LONG disp=-1; ULONG deb=1,alpha=1; BYTE fade_active=1,fflags=1; ULONG_PTR rm=0; LONG step=-1;
    if(!read_at(screen+0x60,&disp,4) || disp!=1) return false;
    if(!read_at(screen+0x314,&deb,4) || ((LONG)deb>0)) return false;
    if(!read_at(hud+0xbba8,&fade_active,1) || fade_active) return false;
    if(!read_at(hud+0xbbb8,&alpha,4) || (alpha&0x7fffffff)>0x3a83126f) return false;
    if(!read_at(game+0x15c,&fflags,1) || (fflags&1)) return false;
    if(!read_at(0x14ab260,&rm,4) || !rm || !read_at(rm+0xc480,&step,4) || step!=18) return false;
    return true;
}
// UI sound gate (INI SilentLogo=1). 0x91ae20 plays a UI sound event (thiscall on the UI channel
// [0x1442928]+0x1010, ret 0x10): menu movie UI_transStart/UI_transEnd "page" sounds, the frontend state16
// activation sound, loading-widget transitions. While the logo overlay is up, calls on that channel return
// -1 (no sound) without triggering anything; all other channels and all calls after the reveal are untouched.
static const BYTE ui_sound_gate[] = {0x56,0x57,0x8b,0x7c,0x24,0x0c,0x85,0xff};
static void install_ui_sound_gate() {
    if(!gate(0x91ae20,ui_sound_gate,sizeof(ui_sound_gate))) {log("SILENT: UI sound entry mismatch; gate off.\r\n");return;}
    BYTE* st=(BYTE*)VirtualAlloc(0,64,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE); if(!st) return;
    BYTE code[]={
        0x83,0x3d,0,0,0,0,0x00,               // cmp dword [overlay_on],0
        0x74,0x17,                            // je original (offset 9 -> 32)
        0xa1,0,0,0,0,                         // mov eax,[0x1442928]
        0x05,0x10,0x10,0x00,0x00,             // add eax,0x1010
        0x39,0xc1,                            // cmp ecx,eax
        0x75,0x09,                            // jne original (offset 23 -> 32)
        0x83,0xc8,0xff,                       // or eax,-1
        0xc2,0x10,0x00,                       // ret 0x10
        0x90,0x90,0x90,                       // pad
        0x56,0x57,0x8b,0x7c,0x24,0x0c,        // original: push esi; push edi; mov edi,[esp+0xc]
        0xe9,0,0,0,0};                        // jmp 0x91ae26
    *(ULONG*)(code+2)=(ULONG)&overlay_on;
    *(ULONG*)(code+10)=0x1442928;
    *(LONG*)(code+39)=(LONG)(0x91ae26-((ULONG_PTR)st+43));
    for(DWORD i=0;i<sizeof(code);++i) st[i]=code[i];
    FlushInstructionCache(GetCurrentProcess(),st,64);
    // je original: from offset 9 to offset 31 -> 0x16; jne original: from offset 23 to 31 -> 0x08
    LONGLONG expected=*(volatile LONGLONG*)0x91ae20, repl=expected; BYTE* r=(BYTE*)&repl;
    r[0]=0xe9; *(LONG*)(r+1)=(LONG)((ULONG_PTR)st-(0x91ae20+5)); r[5]=0x90;   // bytes 6,7 (85 ff) kept
    DWORD old=0,unused=0;
    if(!VirtualProtect((void*)0x91ae20,8,PAGE_EXECUTE_READWRITE,&old)) return;
    bool ok=InterlockedCompareExchange64((volatile LONGLONG*)0x91ae20,repl,expected)==expected;
    VirtualProtect((void*)0x91ae20,8,old,&unused); FlushInstructionCache(GetCurrentProcess(),(void*)0x91ae20,8);
    log(ok?"SILENT: UI sound events suppressed while the logo is shown.\r\n":"SILENT: UI sound entry busy; gate off.\r\n");
}
// ---- Fast exit (INI FastExit=1) ------------------------------------------------------------------------
// Quit runs the engine teardown 0x429950 (called from the main loop at 0x429e1f when quit byte 0x120f462 is
// set). It shuts down every subsystem one by one; the sound-system shutdown can wait >10 s (main thread in
// 0x913de0 <- 0x9191b9 <- 0x90a58f). The patched entry keeps only the parts with effects outside the process,
// in native order: DestroyWindow([0x120f458]) (window teardown; plugins watching the window see it) and the
// three SystemParametersInfoA calls that restore StickyKeys/ToggleKeys/FilterKeys (0x3b/0x35/0x33 with the
// structs saved at startup), then ExitProcess(0): Windows ends the other threads, every loaded DLL still gets
// DLL_PROCESS_DETACH (plugin logs/clean-shutdown markers), and the OS releases the device and restores the display.
typedef BOOL (WINAPI* SpiFn)(UINT,UINT,PVOID,UINT);
typedef BOOL (WINAPI* DestroyFn)(HWND);
static void fast_exit() {
    log("EXIT: fast exit (window destroyed, accessibility keys restored, ExitProcess).\r\n");
    DestroyFn destroy=*(DestroyFn*)0xf7134c; SpiFn spi=*(SpiFn*)0xf71370;
    HWND hwnd=*(HWND*)0x120f458;
    if(hwnd) destroy(hwnd);
    spi(0x3b,8,(PVOID)0x11116c8,0);
    spi(0x35,8,(PVOID)0x11116d0,0);
    spi(0x33,0x18,(PVOID)0x11116d8,0);
    ExitProcess(0);
}
static const BYTE teardown_gate[] = {0xe8,0x6b,0x22,0x99,0x00,0xe8,0x86,0xea};
static const BYTE teardown_tail_gate[] = {0xa1,0x58,0xf4,0x20,0x01,0x50,0xff,0x15,0x4c,0x13,0xf7,0x00,0x8b,0x35,0x70,0x13,0xf7,0x00,
                                          0x6a,0x00,0x68,0xc8,0x16,0x11,0x01,0x6a,0x08,0x6a,0x3b,0xff,0xd6};
static void apply_fast_exit() {
    if(!option("FastExit",0)) return;
    if(!gate(0x429950,teardown_gate,sizeof(teardown_gate)) || !gate(0x4299ee,teardown_tail_gate,sizeof(teardown_tail_gate))) {
        log("EXIT: teardown identity mismatch; fast exit off.\r\n"); return;
    }
    LONGLONG expected=*(volatile LONGLONG*)0x429950, repl=expected; BYTE* r=(BYTE*)&repl;
    r[0]=0xe9; *(LONG*)(r+1)=(LONG)((ULONG_PTR)&fast_exit-(0x429950+5));   // bytes 5..7 unchanged
    DWORD old=0,unused=0;
    if(!VirtualProtect((void*)0x429950,8,PAGE_EXECUTE_READWRITE,&old)) return;
    bool ok=InterlockedCompareExchange64((volatile LONGLONG*)0x429950,repl,expected)==expected;
    VirtualProtect((void*)0x429950,8,old,&unused); FlushInstructionCache(GetCurrentProcess(),(void*)0x429950,8);
    log(ok?"EXIT: fast exit armed.\r\n":"EXIT: teardown entry busy; fast exit off.\r\n");
}
static DWORD WINAPI uncap_startup_frames(void*) {
    // Startup loading widget 0x22 (UI.Start_LOADING) reloads its tip timer +0xdc to 15.0 and
    // frontend state6 (0x9cc8b0) refuses to leave until it is <= 12.0: a fixed 3s minimum per
    // loading screen even after loading completed. While frontend state6 is active during boot,
    // lower an above-threshold timer to 12.0. Only startup; the thread exits at the main menu.
    bool tipped=false, exposed=false, prefetched=false, notice_armed=false; ULONG_PTR notice_save=0;
    // The engine frame limiter (0xdb6c90; clock object 0x14e1c50, enable byte +0x54, target +0x4c
    // owned by SaboteurPerformance) Sleep(1)-loops each frame. Startup loading advances per frame,
    // so the loading screens mostly sleep. Hold the enable byte at 0 only until the main menu is
    // active, then restore 1 so menu/gameplay keep the configured cap. Bounded; restores on expiry.
    volatile BYTE* flag=(volatile BYTE*)0x14e1ca4;
    bool held=false; ULONGLONG end=GetTickCount64()+45000;
    while(GetTickCount64()<end) {
        ULONG_PTR game=0,hud=0,screen=0; LONG front=-1,mode=-1; ULONG vt=0;
        if(read_at(0x14a9d78,&game,4) && game && read_at(game+0x154,&front,4) && front>=16 &&
           read_at(0x14a9b14,&hud,4) && hud && read_at(hud+0xb0,&screen,4) && screen &&
           read_at(screen,&vt,4) && vt==0xff4c64 && read_at(screen+0x318,&mode,4) && mode==1) {
            if(held && *flag==0) {*flag=1; held=false; log("UNCAP: frame limiter restored at main menu.\r\n");}
            if(!overlay_enabled || !overlay_on) break;
            if(menu_scene_ready(game,hud,screen)) {overlay_on=0; log("OVERLAY: native menu readiness reached; logo removed.\r\n"); log_present_stats(); break;}
        }
        if(uncap_enabled && *flag==1) {*flag=0; if(!held) log("UNCAP: startup frame limiter suspended until main menu.\r\n"); held=true;}
        if(exposure_enabled && *(volatile BYTE*)0x143cef5==0) {
            *(volatile BYTE*)0x143cef5=1;
            if(!exposed) log("EXPOSURE: startup luminance readback suspended until main menu.\r\n");
            exposed=true;
        }
        if(overlay_enabled && !overlay_hooked) install_overlay_hook();
        if(notice_enabled) {
            // Native one-shot suppress byte save+8 (SetOperation 0x42df09): no "Loading content." storage notice.
            ULONG_PTR save=0; LONG op=-1; BYTE sup=1;
            if(read_at(0x120f4b8,&save,4) && save && read_at(save+0x2e748,&op,4) && op==0 && read_at(save+8,&sup,1) && sup==0) {
                *(volatile BYTE*)(save+8)=1; if(!notice_armed) log("NOTICE: startup storage notice suppressed (native save+8).\r\n");
                notice_armed=true; notice_save=save;
            }
        }
        BYTE global_loading=1;
        // Only after WSLoadGlobalTask finished (byte 0x1111748 == 0): an earlier CommonUI arrival let a UI
        // object initialise before global data existed (null deref at 0x6a8f04, 1 of 3 runs).
        if(prefetch_enabled && !prefetched && front>=3 && read_at(0x1111748,&global_loading,1) && global_loading==0) {
            // Same request frontend state9 issues for CommonUI (0x9cdb3f..0x9cdb60), issued at state3 so it
            // loads alongside boot/world streaming. 0x9eda50 -> 0x9ed9a0 enqueues under the streamer's critical
            // section 0x14ab1a0 and de-duplicates by hash; state9 keeps its native readiness check.
            ULONG_PTR rm=0; ULONG ui=0;
            if(read_at(0x14a9b14,&hud,4) && hud && read_at(hud+0xa84,&ui,4) && ui && read_at(0x14ab260,&rm,4) && rm) {
                typedef void(__fastcall* Request)(void* rm,void* unused,ULONG hash,int a,int b,int c);
                ((Request)0x9eda50)((void*)rm,0,ui,1,-1,0);
                prefetched=true; log("PREFETCH: CommonUI requested at frontend state3.\r\n");
            }
        }
        ULONG_PTR loading=0; ULONG tbits=0;
        if(tip_enabled && front==6 && read_at(0x14a9b14,&hud,4) && hud && read_at(hud+0xbc,&loading,4) && loading &&
           read_at(loading+0xdc,&tbits,4) && tbits>0x41400000 && tbits<=0x41700000) {   // 12.0 < t <= 15.0
            InterlockedCompareExchange((volatile LONG*)(loading+0xdc),0x41400000,(LONG)tbits);
            if(!tipped) log("TIPS: startup loading-screen 3s minimum released (tip timer -> 12.0).\r\n");
            tipped=true;
        }
        Sleep(2);
    }
    if(held && *flag==0) {*flag=1; log("UNCAP: frame limiter restored at main menu.\r\n");}
    if(overlay_on) {overlay_on=0; log("OVERLAY: bounded observation ended; logo removed.\r\n");}
    if(notice_armed && notice_save) {BYTE sup=0; if(read_at(notice_save+8,&sup,1) && sup==1) *(volatile BYTE*)(notice_save+8)=0;}
    if(exposed && *(volatile BYTE*)0x143cef5==1) {*(volatile BYTE*)0x143cef5=0; log("EXPOSURE: luminance readback restored at main menu.\r\n");}
    return 0;
}
// Loading screen (WSHudLoadingScreen, HUD template3 UI.Start_LOADING) start routine 0x785e50 unloads the
// previous SLS_Splash_<n> and requests SLS_Splash_<n>: the 3D sniper/watchtower splash scene rendered behind
// "Loading content" with its own ambience. INI NoLoadingSplash=1: the `je` at 0x785f0e becomes `jmp`, so
// the splash scene is never requested, decoded or rendered. Menu backdrop/world loading is untouched.
static const BYTE splash_request_gate[] = {0x39,0x9e,0xb0,0x00,0x00,0x00,0x0f,0x84,0xb1,0x00,0x00,0x00,0x8b,0x86,0xe4,0x00,0x00,0x00,0x39,0x86,0xe0,0x00,0x00,0x00,0x0f,0x84,0x9f,0x00,0x00,0x00,0x50,0x8d,0x54,0x24,0x18};
static const BYTE splash_prefetch_gate[] = {0x8b,0x15,0x7c,0x9d,0x4a,0x01,0x51,0x8b,0xc4,0x89,0x10,0x8b,0x0d,0x60,0xb2,0x4a,0x01,0x89,0x64,0x24,0x14,0xe8,0x41,0x4f,0x02,0x00,0x85,0xc0,0x0f,0x84,0x24,0x01,0x00,0x00,0x8d,0x48,0x18,0xe8,0xc1,0x21,0xa7,0xff,0x84,0xc0,0x0f,0x84,0x14,0x01,0x00,0x00};
static void apply_no_loading_splash() {
    if(!option("NoLoadingSplash",0)) return;
    if(!gate(0x785f08,splash_request_gate,sizeof(splash_request_gate))) {log("SPLASH: identity mismatch; skipped.\r\n");return;}
    const BYTE j[6]={0x90,0xe9,0xb1,0x00,0x00,0x00};   // nop; jmp 0x785fc5
    DWORD old=0,unused=0;
    if(!VirtualProtect((void*)0x785f0e,6,PAGE_EXECUTE_READWRITE,&old)) return;
    for(int i=0;i<6;++i) ((volatile BYTE*)0x785f0e)[i]=j[i];
    VirtualProtect((void*)0x785f0e,6,old,&unused); FlushInstructionCache(GetCurrentProcess(),(void*)0x785f0e,6);
    log("SPLASH: loading-screen SLS_Splash scene request disabled.\r\n");
    // Frontend state9 prefetches SLS_Splash_1 (0x9cd9a5..0x9cda01) so the NEXT loading screen's splash is
    // resident. Its only consumers are the loading widget's splash request/residency checks
    // (0x785f2b/0x785f63/0x7861a2), disabled above, so skip the prefetch: jmp 0x9cd9d5 -> 0x9cda07.
    // CommonUI readiness (0x9cd968..0x9cd99a) stays native.
    if(gate(0x9cd9d5,splash_prefetch_gate,sizeof(splash_prefetch_gate))) {
        BYTE p[5]={0xe9,0,0,0,0}; *(LONG*)(p+1)=(LONG)(0x9cda07-(0x9cd9d5+5));
        if(VirtualProtect((void*)0x9cd9d5,5,PAGE_EXECUTE_READWRITE,&old)) {
            for(int i=0;i<5;++i) ((volatile BYTE*)0x9cd9d5)[i]=p[i];
            VirtualProtect((void*)0x9cd9d5,5,old,&unused); FlushInstructionCache(GetCurrentProcess(),(void*)0x9cd9d5,5);
            log("SPLASH: frontend SLS_Splash_1 prefetch skipped (no remaining consumer).\r\n");
        }
    } else log("SPLASH: prefetch identity mismatch; prefetch kept.\r\n");
}
// INI LogoLoadingScreen=1: frontend states 2-6 request HUD template 3 (UI.Start_LOADING: rainy Eiffel
// rooftop scene, "Loading content", tips; its widget 0x785e50 also starts loading music/sound) every frame via
// `push 3; call 0x9bc2a0`. Request template 2 (LegalInfo: static Saboteur logo on black) instead, so the
// loading widget is never activated. The game-start loading screen from the menu (0x9cdfec) is unchanged.
static void apply_logo_loading_screen() {
    if(!option("LogoLoadingScreen",0)) return;
    const ULONG_PTR sites[]={0x9cd092,0x9cd0d1,0x9cd6f1,0x9cd746,0x9cd7ab};
    const BYTE pre[]={0x8b,0x0d,0x14,0x9b,0x4a,0x01,0x6a,0x03,0xe8};
    for(int i=0;i<5;++i) if(!gate(sites[i]-6,pre,sizeof(pre))) {log("LOGO: identity mismatch; loading screen unchanged.\r\n");return;}
    for(int i=0;i<5;++i) {
        DWORD old=0,unused=0; void* at=(void*)(sites[i]+1);
        if(!VirtualProtect(at,1,PAGE_EXECUTE_READWRITE,&old)) {log("LOGO: protect failed.\r\n");return;}
        *(volatile BYTE*)at=0x02;
        VirtualProtect(at,1,old,&unused); FlushInstructionCache(GetCurrentProcess(),at,1);
    }
    log("LOGO: startup loading screen -> static logo (HUD template 2); loading widget/scene/tips never shown.\r\n");
}
static void clear_first_menu_debounce() {
    // StartScreen ActionScript mode callback (0x7b254e) sets a 0.5s input lockout (+0x314) on
    // every mode change. Only the first boot activation of the main screen (mode1) is cleared;
    // later menu navigation keeps the native lockout. The game thread decrements the float
    // non-atomically, so re-store 0 until a nonpositive value is observed (bounded).
    ULONGLONG end=GetTickCount64()+45000;
    while(GetTickCount64()<end) {
        ULONG_PTR hud=0,screen=0,game=0; ULONG vt=0,bits=0; LONG mode=-1,disp=-1,front=-1;
        if(!read_at(0x14a9d78,&game,4) || !game || !read_at(game+0x154,&front,4) ||
           !read_at(0x14a9b14,&hud,4) || !hud || !read_at(hud+0xb0,&screen,4) || !screen ||
           !read_at(screen,&vt,4) || vt!=0xff4c64 || !read_at(screen+0x318,&mode,4) || !read_at(screen+0x60,&disp,4) ||
           !read_at(screen+0x314,&bits,4)) {Sleep(2);continue;}
        if(front<16 || mode!=1 || disp!=1) {Sleep(2);continue;}
        if((LONG)bits<=0 || bits>0x3f000000) {log("MENU: first activation lockout already elapsed.\r\n");return;}
        for(int i=0;i<50;++i) {
            ULONG now=0; if(!read_at(screen+0x314,&now,4)) break;
            if((LONG)now<=0) {log("MENU: first main-screen input lockout 0.5 -> 0 seconds.\r\n");return;}
            *(volatile ULONG*)(screen+0x314)=0;
            Sleep(1);
        }
        log("MENU: lockout clear not confirmed; native countdown continues.\r\n"); return;
    }
    log("MENU: bounded observation expired; native behavior retained.\r\n");
}
static void shorten_menu_music_preroll() {
    // Observe only until the verified startup music-cue wait exists. All native
    // actor, bank, terrain, renderer and cinematic readiness checks still run.
    ULONGLONG end=GetTickCount64()+45000;
    while(GetTickCount64()<end) {
        ULONG_PTR game=0,cin_manager=0,cin=0,save=0;
        LONG front=-1,banks=-1,save_state=-1;
        BYTE flags=0,music_state=0;
        ULONG music=0,cin_identity=0,time_bits=0;
        if(!read_at(0x14a9d78,&game,4) || !game || !read_at(game+0x154,&front,4)) {Sleep(10);continue;}
        if(front>10) {log("PREROLL: startup phase passed; no further timer writes.\r\n");return;}
        if(front!=10 || !read_at(0x147da44,&banks,4) || banks!=0 ||
           !read_at(0x147db40,&cin_manager,4) || !cin_manager ||
           !read_at(cin_manager+0x238,&cin,4) || !cin || (cin&3) ||
           !read_at(cin+0x1f6,&flags,1) || (flags&0xc0)!=0xc0 ||
           !read_at(cin_manager+0x313,&music_state,1) || (music_state&8) ||
           !read_at(cin+0x10,&cin_identity,4) || cin_identity!=0x7d36a51c ||
           !read_at(cin+0x194,&music,4) || music!=0xa2391ed2 ||
           !read_at(0x12e85c4,&save,4) || !save || !read_at(save+0x3a4,&save_state,4) || save_state!=0 ||
           !read_at(cin+0x5c,&time_bits,4)) {Sleep(10);continue;}
        // Positive normal floats: bound is 0.05 < countdown <= 10.0 seconds.
        if(time_bits<=0x3d4ccccd || time_bits>0x41200000) {Sleep(10);continue;}
        ULONG_PTR confirm=0; LONG confirm_front=-1;
        if(!read_at(cin_manager+0x238,&confirm,4) || confirm!=cin ||
           !read_at(game+0x154,&confirm_front,4) || confirm_front!=10) continue;
        if(InterlockedCompareExchange((volatile LONG*)(cin+0x5c),0x3d4ccccd,(LONG)time_bits)==(LONG)time_bits) {
            log("PREROLL: shortened startup-only music-cue timeout to 0.05 seconds; completed sound banks retained.\r\n");
            return;
        }
        Sleep(10);
    }
    log("PREROLL: bounded observation expired; native behavior retained.\r\n");
}
// Present-parameter setup 0xdf5fdc..0xdf6017: Windowed=0 ... mov eax,[esi+0x14]; mov [ecx+0x5bc],eax (refresh).
static const BYTE present_gate[] = {0xc7,0x81,0xac,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x1b,0xd2,0x81,0xe2,0x01,0x00,0x00,0x80,0x81,0xc2,0x00,0x00,0x00,0x80,0x89,0x91,0xc0,0x05,0x00,0x00,0x8b,0x46,0x14,0x89,0x81,0xbc,0x05,0x00,0x00,0xc7,0x81,0xb0,0x05,0x00,0x00,0x01,0x00,0x00,0x00,0xc7,0x81,0xb4,0x05,0x00,0x00,0x4b,0x00,0x00,0x00};
static bool option(const char* key,int fallback) {
    char path[MAX_PATH]; DWORD n=GetModuleFileNameA(self,path,MAX_PATH);
    if(!n || n>MAX_PATH-30) return fallback!=0;
    while(n && path[n-1]!='\\') --n;
    const char name[]="SaboteurSkipIntro.ini";
    for(DWORD i=0;i<sizeof(name);++i) path[n+i]=name[i];
    return GetPrivateProfileIntA("SkipIntro",key,fallback,path)!=0;
}
static void match_desktop_refresh() {
    // Exclusive fullscreen at the desktop resolution but a different refresh rate forces a
    // display-mode switch inside IDirect3D9::CreateDevice (~1-2s, and again on exit). When the
    // game's chosen mode has the desktop's width/height, request the desktop refresh instead.
    // Resolution, exclusive fullscreen, vsync interval and all other parameters are unchanged.
    if(!option("MatchDesktopRefresh",0)) {log("REFRESH: disabled by ini.\r\n");return;}
    if((ULONG_PTR)GetModuleHandleW(0)!=0x400000 || !gate(0xdf5fdc,present_gate,sizeof(present_gate))) {log("REFRESH: identity mismatch; skipped.\r\n");return;}
    DEVMODEW dm; for(DWORD i=0;i<sizeof(dm);++i) ((BYTE*)&dm)[i]=0; dm.dmSize=sizeof(dm);
    if(!EnumDisplaySettingsW(0,ENUM_CURRENT_SETTINGS,&dm) || dm.dmDisplayFrequency<=1) {log("REFRESH: desktop mode unreadable; skipped.\r\n");return;}
    BYTE* stub=(BYTE*)VirtualAlloc(0,64,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!stub) return;
    BYTE code[]={0x8b,0x46,0x14,                         // mov eax,[esi+0x14]   (game's refresh)
                 0x81,0x7e,0x04,0,0,0,0,                 // cmp dword [esi+4],desk_w
                 0x75,0x0e,                              // jne store
                 0x81,0x7e,0x08,0,0,0,0,                 // cmp dword [esi+8],desk_h
                 0x75,0x05,                              // jne store
                 0xb8,0,0,0,0,                           // mov eax,desk_hz
                 0x89,0x81,0xbc,0x05,0x00,0x00,          // store: mov [ecx+0x5bc],eax
                 0x83,0x04,0x24,0x04,                    // add dword [esp],4 -> resume at 0xdf6003
                 0xc3};
    *(DWORD*)(code+6)=dm.dmPelsWidth; *(DWORD*)(code+15)=dm.dmPelsHeight; *(DWORD*)(code+22)=dm.dmDisplayFrequency;
    for(DWORD i=0;i<sizeof(code);++i) stub[i]=code[i];
    DWORD old=0; VirtualProtect(stub,64,PAGE_EXECUTE_READ,&old);
    FlushInstructionCache(GetCurrentProcess(),stub,64);
    // Atomic aligned qword 0xdf5ff8..0xdf5fff: keep bytes 0..1, put call rel32 at 0xdf5ffa.
    volatile LONGLONG* q=(volatile LONGLONG*)0xdf5ff8;
    LONGLONG expected=*(LONGLONG*)q, replacement=expected;
    BYTE* r=(BYTE*)&replacement; r[2]=0xe8; *(LONG*)(r+3)=(LONG)((ULONG_PTR)stub-(0xdf5ffa+5));
    if(((BYTE*)&expected)[2]!=0x8b) {log("REFRESH: site changed; skipped.\r\n");return;}
    if(!VirtualProtect((void*)q,8,PAGE_EXECUTE_READWRITE,&old)) return;
    bool ok=InterlockedCompareExchange64(q,replacement,expected)==expected;
    DWORD unused=0; VirtualProtect((void*)q,8,old,&unused); FlushInstructionCache(GetCurrentProcess(),(void*)q,8);
    log(ok?"REFRESH: fullscreen refresh follows desktop when resolution matches (no mode switch).\r\n":"REFRESH: site busy; native refresh retained.\r\n");
}
static DWORD WINAPI initialize(void*) {
    log("SaboteurSkipIntro 1.2.2: validating executable and startup presentation.\r\n");
    log(cpu_fix_result);
    match_desktop_refresh();
    if(!exe_identity()) {log("REFUSED: executable SHA256 or base mismatch.\r\n");return 0;}
    log("EXE: "); log(exe_name); log(" build accepted.\r\n");
    if(!gate(0x7b5ede,timer_gate,sizeof(timer_gate)) || !gate(0x7b5f8e,tick_gate,sizeof(tick_gate)) ||
       !gate(0x9cd82f,fade_in_gate,sizeof(fade_in_gate)) || !gate(0x9cdb8a,fade_out_gate,sizeof(fade_out_gate)) ||
       !gate(0x947c57,preroll_gate,sizeof(preroll_gate)) || !gate(0x947b82,preroll_init_gate,sizeof(preroll_init_gate))) {
        log("REFUSED: startup instruction identity mismatch (possible hook conflict).\r\n");return 0;
    }
    ULONG_PTR legal=0; LONG state=-1;
    if(!read_at(0x143cd30,&legal,4) || (legal && (!read_at(legal,&state,4) || state>=2))) {
        log("REFUSED: startup already reached resource/legal phase or state unreadable.\r\n");return 0;
    }
    // Pin our private constant for process lifetime; unloading a referenced DLL is unsafe.
    HMODULE pinned=0;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                         (LPCWSTR)&short_legal_seconds,&pinned)) {log("REFUSED: cannot pin module.\r\n");return 0;}
    const ULONG_PTR sites[]={0x7b5eed,0x9cd831,0x9cdba9};
    const LONG original[]={0xff58a8,0xf7b78c,0xf7b78c};
    for(DWORD i=0;i<3;++i) {
        if(!operand(sites[i],original[i],(LONG)&short_legal_seconds)) {
            for(DWORD n=0;n<i;++n) operand(sites[n],(LONG)&short_legal_seconds,original[n]);
            log("REFUSED: presentation operand write failed; earlier substitutions rolled back.\r\n");
            return 0;
        }
    }
    log("ACTIVE: legal timer 4.5 -> 0.05; startup fade-to-black and fade-to-clear 2 -> 0.05 seconds.\r\n");
    log("Native Bink completion, fonts, resource readiness, cinematic pre-roll and HUD callbacks retained.\r\n");
    if(option("UncapStartupFrames",0)) {
        uncap_enabled=gate(0xf641f1,limiter_init_gate,sizeof(limiter_init_gate)) && gate(0xdb6f10,limiter_tick_gate,sizeof(limiter_tick_gate)) &&
                      gate(0xdb6d61,limiter_sleep_gate,sizeof(limiter_sleep_gate));
        if(!uncap_enabled) log("UNCAP: instruction identity mismatch; step skipped.\r\n");
    }
    tip_enabled=gate(0x9cc8b0,tip_gate,sizeof(tip_gate)) && gate(0x9cd7e1,tip_state6_gate,sizeof(tip_state6_gate)) &&
                gate(0x78669f,tip_tick_gate,sizeof(tip_tick_gate));
    if(!tip_enabled) log("TIPS: instruction identity mismatch; step skipped.\r\n");
    if(option("StartupFixedExposure",0)) {
        exposure_enabled=gate(0x7c9420,exposure_gate,sizeof(exposure_gate));
        if(!exposure_enabled) log("EXPOSURE: instruction identity mismatch; step skipped.\r\n");
    }
    if(option("PrefetchCommonUI",0)) {
        prefetch_enabled=gate(0x9eda50,request_gate,sizeof(request_gate)) && gate(0x9ed9a0,enqueue_gate,sizeof(enqueue_gate));
        if(!prefetch_enabled) log("PREFETCH: identity mismatch; skipped.\r\n");
    }
    overlay_enabled=option("LogoOverlay",0) && gate(0x7c93af,device_gate,sizeof(device_gate));
    if(overlay_enabled) {load_logo(); if(logo_px) overlay_on=1; else overlay_enabled=false;}
    presenter_enabled=overlay_enabled && option("LogoPresenter",0);
    if(overlay_enabled && option("SilentLogo",0)) install_ui_sound_gate();
    notice_enabled=option("NoStorageNotice",0) && gate(0x42df09,notice_gate,sizeof(notice_gate));
    if(uncap_enabled || tip_enabled || exposure_enabled || prefetch_enabled || overlay_enabled || notice_enabled) {HANDLE u=CreateThread(0,0,uncap_startup_frames,0,0,0); if(u) CloseHandle(u);}
    apply_no_loading_splash();
    apply_logo_loading_screen();
    apply_fast_exit();
    if(gate(0x42f304,storage_wait_gate,sizeof(storage_wait_gate)) && gate(0x42e6a9,storage_clear_gate,sizeof(storage_clear_gate)) &&
       gate(0x9cd102,frontend_storage_gate,sizeof(frontend_storage_gate))) skip_startup_storage_minimum();
    else log("STORAGE: instruction identity mismatch; step skipped.\r\n");
    // Frontend state9 fade-to-black: fld1 (1.0s) -> fldz; zero duration copies target colour at once.
    if(gate(0x9cda01,splash_fade_gate,sizeof(splash_fade_gate))) {
        DWORD old=0,unused=0;
        if(VirtualProtect((void*)0x9cda08,1,PAGE_EXECUTE_READWRITE,&old)) {
            *(volatile BYTE*)0x9cda08=0xee;
            VirtualProtect((void*)0x9cda08,1,old,&unused); FlushInstructionCache(GetCurrentProcess(),(void*)0x9cda07,2);
            log("FADE: frontend splash fade-to-black 1.0 -> 0 seconds.\r\n");
        }
    } else log("FADE: instruction identity mismatch; step skipped.\r\n");
    shorten_menu_music_preroll();
    if(gate(0x7b254e,debounce_set_gate,sizeof(debounce_set_gate)) && gate(0x7b30ff,debounce_tick_gate,sizeof(debounce_tick_gate)))
        clear_first_menu_debounce();
    else log("MENU: instruction identity mismatch; step skipped.\r\n");
    return 0;
}
// Runs inside DllMain (the ASI loader loads plugins before the game's entry point), so only
// kernel32 calls: an INI read, a 16-byte compare and a single byte write.
static void apply_high_core_fix() {
    if(!option("HighCoreFix",1)) {cpu_fix_result="HIGHCORE: disabled by ini.\r\n";return;}
    if((ULONG_PTR)GetModuleHandleW(0)!=0x400000) {cpu_fix_result="HIGHCORE: base mismatch; skipped.\r\n";return;}
    const ULONG_PTR site=0xdf64c5, jcc=site+11;
    BYTE actual[sizeof(cpu_loop_gate)];
    if(!read_at(site,actual,sizeof(actual))) {cpu_fix_result="HIGHCORE: site unreadable; skipped.\r\n";return;}
    BYTE fixed[sizeof(cpu_loop_gate)];
    for(DWORD i=0;i<sizeof(fixed);++i) fixed[i]=cpu_loop_gate[i];
    fixed[11]=0xeb;
    if(same(actual,fixed,sizeof(fixed))) {cpu_fix_result="HIGHCORE: already fixed in this exe.\r\n";return;}
    if(!same(actual,cpu_loop_gate,sizeof(actual))) {cpu_fix_result="HIGHCORE: instruction identity mismatch; skipped.\r\n";return;}
    DWORD old=0,unused=0;
    if(!VirtualProtect((void*)jcc,1,PAGE_EXECUTE_READWRITE,&old)) {cpu_fix_result="HIGHCORE: VirtualProtect failed.\r\n";return;}
    *(volatile BYTE*)jcc=0xeb;
    VirtualProtect((void*)jcc,1,old,&unused);
    FlushInstructionCache(GetCurrentProcess(),(void*)jcc,1);
    cpu_fix_result="HIGHCORE: CPU-count loop skipped in memory (many-thread start-up crash fix).\r\n";
}
extern "C" BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        self=module; DisableThreadLibraryCalls(module);
        apply_high_core_fix();   // must run before the game's system init, so not on the thread
        HANDLE t=CreateThread(0,0,initialize,0,0,0);
        if(t) CloseHandle(t);
    }
    return TRUE;
}
