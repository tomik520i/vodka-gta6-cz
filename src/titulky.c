/* Czech subtitles, Xbox Series 1.0.2.1 / VODKA 0.7.5, Win64.
 * Only the two paths that enqueue a subtitle are translated. Original
 * formatting, timing, filtering and speaker name lookup stay in the game.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

typedef unsigned char byte;
#include "fingerprint.h"
typedef struct { uint32_t hash, variant; } Speaker;
typedef struct { uint32_t en, cs[3]; } Line;
typedef struct { char magic[4]; uint32_t n, speakers, bytes, crc; } Header;
static Header *db;
static Speaker *names;
static Line *lines;
static char *pool;
static wchar_t dir[2048];
static volatile LONG hits, misses, genders;
static BOOL trace;
static SRWLOCK fileLock=SRWLOCK_INIT;

static HANDLE beside(const wchar_t *file, DWORD access, DWORD create) {
    wchar_t path[2200];
    wcscpy(path,dir);
    wcscat(path,file);
    return CreateFileW(path,access,FILE_SHARE_READ,NULL,create,FILE_ATTRIBUTE_NORMAL,NULL);
}
static void logline(const char *s,BOOL reset) {
    AcquireSRWLockExclusive(&fileLock);
    HANDLE f=beside(L"TitulkyCZ.log",FILE_APPEND_DATA,reset?CREATE_ALWAYS:OPEN_ALWAYS);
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
static BOOL parse(Header *h,DWORD size) {
    if(size<sizeof(Header)||memcmp(h->magic,"CZH1",4)||h->n==0||h->n>2000000||
       h->speakers>65536||!h->bytes)return FALSE;
    size_t expected=sizeof(Header)+sizeof(Speaker)*h->speakers+sizeof(Line)*h->n+h->bytes;
    if(expected!=size || crc32_bytes((byte*)(h+1),size-sizeof(Header))!=h->crc)return FALSE;
    Speaker *s=(Speaker*)(h+1);
    Line *a=(Line*)(s+h->speakers);
    char *p=(char*)(a+h->n);
    if(p[h->bytes-1])return FALSE;
    for(uint32_t i=0;i<h->speakers;++i) {
        if(s[i].variant<1||s[i].variant>2||(i&&s[i-1].hash>=s[i].hash))return FALSE;
    }
    for(uint32_t i=0;i<h->n;++i){
        if(h->bytes<32||a[i].en>h->bytes-32|| (i&&memcmp(p+a[i-1].en,p+a[i].en,32)>=0))return FALSE;
        for(int j=0;j<3;++j)if(a[i].cs[j]>=h->bytes||!p[a[i].cs[j]]||strnlen(p+a[i].cs[j],5001)>5000)return FALSE;
    }
    db=h; names=s; lines=a; pool=p;
    return TRUE;
}
static BOOL load_db(void) {
    if(!open_hash())return FALSE;
    HANDLE f=beside(L"TitulkyCZ.csb",GENERIC_READ,OPEN_EXISTING);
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
static unsigned gender(uint32_t id){
    uint32_t l=0,r=db->speakers;
    while(l<r){
        uint32_t m=(l+r)/2;
        if(names[m].hash==id)return names[m].variant;
        if(names[m].hash<id)l=m+1; else r=m;
    }
    return 0;
}
static const Line *find_line(const char *en){
    byte key[32];if(!fingerprint(en,key))return NULL;
    uint32_t l=0,r=db->n;
    while(l<r){
        uint32_t m=(l+r)/2;
        int c=memcmp(key,pool+lines[m].en,32);
        if(!c)return lines+m;
        if(c>0)l=m+1; else r=m;
    }
    return NULL;
}
/* Try canonical punctuation only after the verbatim lookup. The offline
 * builder rejects ambiguous aliases. Never remove formatting / timing. */
static BOOL normalize_line(const char *s,char *out,size_t cap){
    const byte *p=(const byte *)s;
    size_t n=0;
    BOOL space=FALSE;
    while(*p){
        if(n+5>=cap)return FALSE;
        if(*p==' '||*p=='\t'||*p=='\r'||*p=='\n'||(*p==0xc2&&p[1]==0xa0)){
            space=n!=0;p+=(*p==0xc2?2:1);continue;
        }
        if(space){out[n++]=' ';space=FALSE;}
        if(*p==0xe2&&p[1]==0x80){
            if(p[2]==0x98||p[2]==0x99){out[n++]='\'';p+=3;continue;}
            if(p[2]==0x9c||p[2]==0x9d){out[n++]='"';p+=3;continue;}
            if(p[2]==0xa6){memcpy(out+n,"...",3);n+=3;p+=3;continue;}
        }
        out[n++]=(char)*p++;
    }
    out[n]=0;
    return n&&strcmp(s,out)!=0;
}
static volatile LONG normalized,known_cz;
/* This is for counters only. A matching checksum cannot change a translation. */
static uint64_t *observed;
static size_t observed_mask;
static size_t slot_for(const char *s,BOOL add){
    if(!observed)return 0;
    uint64_t v=14695981039346656037ull;
    for(;*s;++s)v=(v^(unsigned char)*s)*1099511628211ull;
    if(!v)v=1;
    size_t i=(size_t)v&observed_mask;
    for(size_t tries=0;tries<64;++tries){
        if(observed[i]==v)return 1;
        if(!observed[i]){if(add)observed[i]=v;break;}
        i=(i+1)&observed_mask;
    }
    return 0;
}
static void index_translations(void){
    size_t n=1;
    while(n<2ull*db->n)n<<=1;
    observed_mask=n-1;
    observed=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,n*sizeof(*observed));
    if(!observed)return;
    for(uint32_t i=0;i<db->n;++i){
        slot_for(pool+lines[i].cs[0],TRUE);
        for(unsigned j=1;j<3;++j)if(lines[i].cs[j]!=lines[i].cs[0])
            slot_for(pool+lines[i].cs[j],TRUE);
    }
}
static const char *translate(const char *en,uint32_t speaker){
    if(!en||!*en||!db)return en;
    const Line *row=find_line(en);
    char trim[6144];
    if(!row){
        if(normalize_line(en,trim,sizeof(trim)))row=find_line(trim);
        if(row)InterlockedIncrement(&normalized);
    }
    unsigned variant=speaker?gender(speaker):0;
    const char *cs=row?pool+row->cs[variant]:en;
    if(row&&variant&&row->cs[1]!=row->cs[2])InterlockedIncrement(&genders);
    BOOL early=!row&&slot_for(en,FALSE);
    LONG count=InterlockedIncrement(row?&hits:(early?&known_cz:&misses));
    if(count==1||((hits+misses+known_cz)%25)==0||(!row&&!early&&count<=100)){
        char msg[256];
        snprintf(msg,sizeof(msg),"CZ %ld, jiz cesky %ld, bez shody %ld, podle rodu %ld, normalizace %ld, ID %08X (%u)\r\n",hits,known_cz,misses,genders,normalized,speaker,variant);
        logline(msg,FALSE);
    }
    if(!row&&!early&&count<=250){
        byte hash[32];
        if(fingerprint(en,hash)){
            char msg[128];
            int n=snprintf(msg,sizeof(msg),"MISS %08X ",speaker);
            for(int i=0;i<32;++i)n+=snprintf(msg+n,sizeof(msg)-n,"%02x",hash[i]);
            strcat(msg,"\r\n");logline(msg,FALSE);
        }
    }
    if(trace&&count<=5000){
        char msg[2048];
        snprintf(msg,sizeof(msg),"%08X\t%u\t%.950s\t%.950s\r\n",speaker,variant,en,cs);
        logline(msg,FALSE);
    }
    return cs;
}
typedef uint32_t (*Named)(void*,uint32_t,const char*,uint32_t,uint32_t);
typedef uint32_t (*Plain)(void*,uint32_t,const char*);
static Named originalNamed;
static Plain originalPlain;
static uint32_t named(void *q,uint32_t duration,const char *s,uint32_t who,uint32_t color) {
    return originalNamed(q,duration,translate(s,who),who,color);
}
static uint32_t plain(void *q,uint32_t duration,const char *s) {
    return originalPlain(q,duration,translate(s,0));
}

/* Four CALLs in the two subtitle producers. An aligned compare/exchange
 * changes only a displacement. If a call is already changed, leave it alone. */
typedef struct { uint32_t rva; byte bytes[16]; } Site;
static const Site sites[]={
    {0x2aac707,{0x89,0xe9,0x89,0x74,0x24,0x20,0xe8,0xd4,0xb1,0xd4,0xff,0x48,0x89,0xd9,0xe9,0x9c}},
    {0x5212442,{0x45,0xe8,0x44,0x8b,0x4d,0xf4,0xe8,0x99,0x54,0x5e,0xfd,0x48,0x83,0xc4,0x30,0xeb}},
    {0x2aac7a8,{0xe9,0x89,0xc2,0x4d,0x89,0xe8,0xe8,0x43,0xaf,0xd4,0xff,0x48,0x89,0xf1,0x89,0xc2}},
    {0x521247a,{0x4c,0x8b,0x45,0x00,0x89,0xc2,0xe8,0x71,0x52,0x5e,0xfd,0x48,0x83,0xc4,0x20,0x89}}
};
#define NAMED_RVA 0x27f78e0
#define PLAIN_RVA 0x27f76f0
static BOOL compatible(byte *base){
    const IMAGE_DOS_HEADER *d=(const IMAGE_DOS_HEADER*)base;
    if(d->e_magic!=IMAGE_DOS_SIGNATURE||d->e_lfanew<0||d->e_lfanew>0xe00)return FALSE;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(base+d->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||
       nt->OptionalHeader.SizeOfImage!=0xb06d000||nt->OptionalHeader.AddressOfEntryPoint!=0)return FALSE;
    if(memcmp(base+NAMED_RVA,"\x41\x57\x41\x56\x41\x54\x56\x57\x55\x53\xb8\x30\x18\x00\x00\xe8",16)||
       memcmp(base+PLAIN_RVA,"\x41\x56\x56\x57\x55\x53\x48\x83\xec\x20\x4d\x89\xc6\x89\xd5\x48",16))return FALSE;
    for(int i=0;i<4;i++)if(memcmp(base+sites[i].rva-6,sites[i].bytes,16))return FALSE;
    return TRUE;
}
static BOOL change(byte *p,int32_t expected,int32_t next){
    uintptr_t offset=(uintptr_t)p&7;
    if(offset>4)return FALSE;
    volatile LONG64 *word=(volatile LONG64*)(p-offset);
    LONG64 before=*word,after=before;
    if(memcmp((byte*)&before+offset,&expected,4))return FALSE;
    memcpy((byte*)&after+offset,&next,4);
    DWORD old,tmp;
    if(!VirtualProtect((void*)word,8,PAGE_EXECUTE_READWRITE,&old))return FALSE;
    BOOL ok=InterlockedCompareExchange64(word,after,before)==before;
    VirtualProtect((void*)word,8,old,&tmp);
    FlushInstructionCache(GetCurrentProcess(),(void*)word,8);
    return ok;
}
static BOOL install(byte *base){
    if(!compatible(base))return FALSE;
    byte *bridge=NULL;
    for(uintptr_t off=0xc000000;off<0x70000000&&!bridge;off+=0x100000){
        bridge=VirtualAlloc((void*)((uintptr_t)base+off),4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if(!bridge&&(uintptr_t)base>off)bridge=VirtualAlloc((void*)((uintptr_t)base-off),4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    }
    if(!bridge)return FALSE;
    originalNamed=(Named)(base+NAMED_RVA);
    originalPlain=(Plain)(base+PLAIN_RVA);
    for(int i=0;i<2;++i){
        void *fn=i?(void*)plain:(void*)named;
        memcpy(bridge+16*i,"\xff\x25\x00\x00\x00\x00",6);
        memcpy(bridge+16*i+6,&fn,8);
    }
    DWORD old;
    if(!VirtualProtect(bridge,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(bridge,0,MEM_RELEASE);return FALSE;}
    FlushInstructionCache(GetCurrentProcess(),bridge,32);
    int32_t from[4],to[4];
    for(int i=0;i<4;i++){
        byte *call=base+sites[i].rva;
        memcpy(from+i,sites[i].bytes+7,4);
        to[i]=(int32_t)((intptr_t)(bridge+(i/2)*16)-(intptr_t)(call+5));
        if(!change(call+1,from[i],to[i])){
            while(i>0){--i;change(base+sites[i].rva+1,to[i],from[i]);}
            return FALSE;
        }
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
    logline("TitulkyCZ / VODKA 0.7.5 / GTA VI 1.0.2.1\r\n",TRUE);
    HANDLE f=beside(L"TitulkyCZ.trace",GENERIC_READ,OPEN_EXISTING);
    if(f!=INVALID_HANDLE_VALUE){trace=TRUE;CloseHandle(f);}
    if(!load_db()){logline("Chybi nebo je poskozen TitulkyCZ.csb.\r\n",FALSE);return 1;}
    index_translations();
    char msg[160];
    snprintf(msg,sizeof(msg),"Slovnik %u, mluvci %u. Cekam na hru.\r\n",db->n,db->speakers);
    logline(msg,FALSE);
    for(int i=0;i<3000;i++){
        HMODULE mod=GetModuleHandleW(L"larp-image-b99f876b74d4a77f.dll");
        if(mod){
            if(!install((byte*)mod)){
                logline("Neznama verze, konflikt nebo nedostupne misto pro mod.\r\n",FALSE);return 1;
            }
            logline("Aktivni. Zapni anglictinu a titulky.\r\n",FALSE);return 0;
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
