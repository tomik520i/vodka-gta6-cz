/* CZ interface, story mode 1.0.2.1 / VODKA 0.7.5. Immutable UTF-8 pool.
 * A label must match both its ID and original spelling. No save or archive I/O. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

typedef unsigned char byte;
#include "fingerprint.h"

typedef struct { uint32_t hash,en,cs; } Label;
typedef struct { char magic[4]; uint32_t n,bytes,crc; } Header;
static const Header *db;
static const Label *labels;
static const char *pool;
/* Separate optional table of complete dialogue labels. The original UI
 * dictionary can still be used by itself. Each lookup checks ID and SHA-256. */
static const Header *dialog;
static const Label *dialog_labels;
static const char *dialog_pool;
static volatile LONG dialog_hits;
static BOOL trace_ids;
static wchar_t dir[2048];
static volatile LONG hits[2];

static SRWLOCK fileLock=SRWLOCK_INIT;

static HANDLE beside(const wchar_t *file, DWORD access, DWORD create) {
    wchar_t path[2200];
    wcscpy(path,dir);
    wcscat(path,file);
    return CreateFileW(path,access,FILE_SHARE_READ,NULL,create,FILE_ATTRIBUTE_NORMAL,NULL);
}
static void logline(const char *s,BOOL reset) {
    AcquireSRWLockExclusive(&fileLock);
    HANDLE f=beside(L"RozhraniCZ.log",FILE_APPEND_DATA,reset?CREATE_ALWAYS:OPEN_ALWAYS);
    if(f!=INVALID_HANDLE_VALUE){
        DWORD n; WriteFile(f,s,(DWORD)strlen(s),&n,NULL); CloseHandle(f);
    }
    ReleaseSRWLockExclusive(&fileLock);
}
static uint32_t crc32_bytes(const byte *buf,size_t len) {
    uint32_t lut[256],c=~0u;
    for(uint32_t i=0;i<256;++i){
        uint32_t x=i;
        for(int j=0;j<8;++j) x=(x>>1)^((x&1)?0xedb88320u:0);
        lut[i]=x;
    }
    for(size_t i=0;i<len;++i)c=(c>>8)^lut[(c^buf[i])&255];
    return ~c;
}

static BOOL parse(const Header *h,DWORD size) {
    if(size<sizeof(Header)||memcmp(h->magic,"UIH1",4)||h->n==0||h->n>500000||!h->bytes)return FALSE;
    size_t expected=sizeof(Header)+sizeof(Label)*h->n+h->bytes;
    if(expected!=size || crc32_bytes((const byte*)(h+1),size-sizeof(Header))!=h->crc)return FALSE;
    const Label *a=(const Label*)(h+1);
    const char *p=(const char*)(a+h->n);
    if(p[h->bytes-1])return FALSE;
    for(uint32_t i=0;i<h->n;++i){
        if(h->bytes<32||a[i].en>h->bytes-32||a[i].cs>=h->bytes||!p[a[i].cs])return FALSE;
        if(strnlen(p+a[i].cs,32769)>32768)return FALSE;
        if(i && (a[i-1].hash>a[i].hash ||
           (a[i-1].hash==a[i].hash && memcmp(p+a[i-1].en,p+a[i].en,32)>=0)))return FALSE;
    }
    db=h;labels=a;pool=p;
    return TRUE;
}
static BOOL load_file(const wchar_t *filename) {
    if(!open_hash())return FALSE;
    HANDLE f=beside(filename,GENERIC_READ,OPEN_EXISTING);
    if(f==INVALID_HANDLE_VALUE)return FALSE;
    LARGE_INTEGER size;
    BOOL ok=FALSE;
    if(GetFileSizeEx(f,&size)&&size.QuadPart>20&&size.QuadPart<=256*1024*1024){
        Header *p=HeapAlloc(GetProcessHeap(),0,size.LowPart);
        DWORD got;
        if(p){
            ok=ReadFile(f,p,size.LowPart,&got,NULL)&&got==size.LowPart&&parse(p,got);
            if(!ok)HeapFree(GetProcessHeap(),0,p);
        }
    }
    CloseHandle(f); return ok;
}

static BOOL load_db(void) {return load_file(L"RozhraniCZ.csb");}
static BOOL load_dialog(void) {
    const Header *ui=db;
    const Label *a=labels;
    const char *p=pool;
    if(!ui||!load_file(L"DialogyCZ.csb"))return FALSE;
    dialog=db;dialog_labels=labels;dialog_pool=pool;
    db=ui;labels=a;pool=p;
    return TRUE;
}
static const char *search_labels(const Header *table,const Label *index,const char *data,
                                 uint32_t hash,const char *en) {
    byte key[32];BOOL ready=FALSE;
    uint32_t lo=0,hi=table->n;
    while(lo<hi){
        uint32_t m=lo+((hi-lo)>>1);
        const Label *row=index+m;
        if(hash<row->hash)hi=m;
        else if(hash>row->hash)lo=m+1;
        else{
            if(!ready){if(!fingerprint(en,key))return en;ready=TRUE;}
            int cmp=memcmp(key,data+row->en,32);
            if(cmp<0)hi=m;
            else if(cmp>0)lo=m+1;
            else return data+row->cs;
        }
    }
    return en;
}
static const char *lookup(uint32_t hash,const char *en,unsigned route) {
    if(!en||!*en||!db)return en;
    const char *cs=search_labels(db,labels,pool,hash,en);
    if(cs!=en){
        if(!hits[route]&&InterlockedCompareExchange(hits+route,1,0)==0)
            logline(route?"Prvni preklad widgetu OK.\r\n":"Prvni preklad textu OK.\r\n",FALSE);
        return cs;
    }
    if(!dialog)return en;
    cs=search_labels(dialog,dialog_labels,dialog_pool,hash,en);
    if(cs!=en){
        LONG n=InterlockedIncrement(&dialog_hits);
        if(n<=8||n%100==0||(trace_ids&&n<=5000)){
            char msg[100];
            snprintf(msg,sizeof(msg),"DialogyCZ %ld, ID %08X, cesta %u.\r\n",n,hash,route);
            logline(msg,FALSE);
        }
    }
    return cs;
}
typedef const char *(*GetText)(void*,uint32_t,uintptr_t);
typedef uint8_t (*Resolve)(void*,uintptr_t,void*);
static GetText original;
static const char *get_text(void *ctx,uint32_t h,uintptr_t opt){
    return lookup(h,original(ctx,h,opt),0);
}
static uint8_t widget(void *entry,uintptr_t opt,void *out,uint32_t h) {
    const byte *vtable;
    Resolve resolve;
    memcpy(&vtable,entry,sizeof vtable);
    memcpy(&resolve,vtable+8,sizeof resolve);
    uint8_t status=resolve(entry,opt,out);
    if(status&&out){
        const char *en;
        memcpy(&en,(byte*)out+0x18,sizeof en);
        const char *cs=lookup(h,en,1);
        if(cs!=en)memcpy((byte*)out+0x18,&cs,sizeof cs);
    }
    return status;
}
#define TEXT_RVA 0x375d280
#define WIDGET_RVA 0xc3f494
static const byte textSig[]={
    0x56,0x57,0x53,0x48,0x83,0xec,0x40,0x45,0x31,0xc9,0x31,0xf6,0xe8,0x3f,0xae,0xff,
    0xff,0x48,0x85,0xc0,0x74,0x29,0x48,0x8d};
static const byte widgetSig[]={
    0x49,0x8b,0x06,0x4c,0x8d,0x44,0x24,0x28,0x4c,0x89,0xf1,0xff,0x50,0x08,0x84,0xc0,
    0x74,0x05,0x48,0x8b,0x7c,0x24,0x40,0x8a,0x4e,0x2f,0x48,0x85,0xff,0x0f,0x94,0xc0};
static BOOL compatible(byte *base){
    const IMAGE_DOS_HEADER *d=(const IMAGE_DOS_HEADER*)base;
    if(d->e_magic!=IMAGE_DOS_SIGNATURE||d->e_lfanew<0||d->e_lfanew>0xe00)return FALSE;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(base+d->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||
       nt->OptionalHeader.SizeOfImage!=0xb06d000||nt->OptionalHeader.AddressOfEntryPoint!=0)return FALSE;

    return !memcmp(base+TEXT_RVA,textSig,sizeof textSig) &&
           !memcmp(base+WIDGET_RVA-8,widgetSig,sizeof widgetSig);
}
/* All modified bytes are in one aligned 16-byte block at each site.
 * Compare the whole block, including neighbouring unchanged instructions. */
typedef unsigned __int128 Block;
static BOOL change(byte *addr,Block before,Block after){
    DWORD old,tmp;
    if(((uintptr_t)addr & 15)||!VirtualProtect(addr,16,PAGE_EXECUTE_READWRITE,&old))return FALSE;
    BOOL ok=__sync_bool_compare_and_swap((Block*)addr,before,after);
    VirtualProtect(addr,16,old,&tmp);
    FlushInstructionCache(GetCurrentProcess(),addr,16);
    return ok;
}
static void relative(byte *p,byte op,const byte *from,const byte *dst){
    int32_t d=(int32_t)((intptr_t)dst-(intptr_t)(from+5));
    *p=op;memcpy(p+1,&d,4);
}
static void far_jump(byte *p,void *fn){
    memcpy(p,"\xff\x25\0\0\0\0",6);
    memcpy(p+6,&fn,sizeof fn);
}
static BOOL install(byte *base){
    if(!compatible(base)||!IsProcessorFeaturePresent(PF_COMPARE_EXCHANGE128))return FALSE;
    byte *bridge=NULL;
    for(uintptr_t off=0xc000000;off<0x70000000&&!bridge;off+=0x100000){
        bridge=VirtualAlloc((void*)((uintptr_t)base+off),4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if(!bridge&&(uintptr_t)base>off)bridge=VirtualAlloc((void*)((uintptr_t)base-off),4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    }
    if(!bridge)return FALSE;
    byte *a=base+TEXT_RVA,*b=base+WIDGET_RVA;
    /* Forward the original prologue (no RIP-relative instructions). */
    memcpy(bridge,textSig,7);
    relative(bridge+7,0xe9,bridge+7,a+7);
    original=(GetText)bridge;
    far_jump(bridge+16,(void*)get_text);
    /* Win64: original entry in R14, variant in DL, result in R8.
     * R9D receives the UI label hash. The existing call frame is reused. */
    memcpy(bridge+32,"\x4c\x89\xf1\x44\x8b\x4e\x28",7);
    far_jump(bridge+39,(void*)widget);
    DWORD old;
    if(!VirtualProtect(bridge,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(bridge,0,MEM_RELEASE);return FALSE;}
    FlushInstructionCache(GetCurrentProcess(),bridge,64);
    Block a0,b0,a1,b1;
    memcpy(&a0,textSig,16);memcpy(&b0,widgetSig+4,16);
    a1=a0;b1=b0;
    relative((byte*)&a1,0xe9,a,bridge+16);
    memset((byte*)&a1+5,0x90,2);
    relative((byte*)&b1+4,0xe8,b,bridge+32);
    ((byte*)&b1)[9]=0x90;
    if(!change(a,a0,a1)){VirtualFree(bridge,0,MEM_RELEASE);return FALSE;}
    if(!change(b-4,b0,b1)){
        change(a,a1,a0);
        /* Keep bridge and dictionary alive for in-flight calls. */
        return FALSE;
    }
    return TRUE;
}
#ifndef CZ_TEST
static DWORD WINAPI start(LPVOID self){
    wchar_t path[2048];
    DWORD n=GetModuleFileNameW(NULL,path,2048);
    if(!n||n>=2048||!wcsrchr(path,L'\\')||_wcsicmp(wcsrchr(path,L'\\')+1,L"vodka.exe"))return 0;
    n=GetModuleFileNameW((HMODULE)self,dir,2048);
    if(!n||n>=2048||!wcsrchr(dir,L'\\'))return 0;
    wcsrchr(dir,L'\\')[1]=0;
    logline("RozhraniCZ / VODKA 0.7.5 / GTA VI 1.0.2.1\r\n",TRUE);
    HANDLE trace=beside(L"TitulkyCZ.trace",GENERIC_READ,OPEN_EXISTING);
    if(trace!=INVALID_HANDLE_VALUE){trace_ids=TRUE;CloseHandle(trace);}
    if(!load_db()){logline("Chybi nebo je poskozen RozhraniCZ.csb.\r\n",FALSE);return 1;}
    char msg[160];
    snprintf(msg,sizeof(msg),"Slovnik %u. Cekam na hru.\r\n",db->n);
    logline(msg,FALSE);
    for(int i=0;i<3000;i++){
        HMODULE mod=GetModuleHandleW(L"larp-image-b99f876b74d4a77f.dll");
        if(mod){
            /* The launcher may load the UI module first. */
            for(unsigned wait=0;wait<25&&!GetModuleHandleW(L"TitulkyCZ.dll");++wait)Sleep(20);
            if(GetModuleHandleW(L"TitulkyCZ.dll")&&load_dialog()){
                snprintf(msg,sizeof(msg),"DialogyCZ: %u replik podle ID.\r\n",dialog->n);
                logline(msg,FALSE);
            }else logline("DialogyCZ nenacteny, pouze rozhrani.\r\n",FALSE);
            if(!install((byte*)mod)){
                logline("Neznama verze, konflikt nebo nedostupne misto pro mod.\r\n",FALSE);return 1;
            }
            logline("Aktivni. Texty a prvky rozhrani. Ponech anglictinu.\r\n",FALSE);return 0;
        }
        Sleep(20);
    }
    logline("Podporovany obraz hry se nenacetl.\r\n",FALSE);return 1;
}
BOOL WINAPI DllMain(HINSTANCE dll,DWORD why,LPVOID unused){
    (void)unused;
    if(why==DLL_PROCESS_ATTACH){
        HANDLE thread=CreateThread(NULL,0,start,dll,0,NULL);
        if(!thread)return FALSE;
        CloseHandle(thread);
    }
    return TRUE;
}
#endif
