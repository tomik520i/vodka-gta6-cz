/* Native offline tests. Only synthetic callbacks and our own code execute.
 * The VODKA cache is opened as data and checked against both signatures. */
#define CZ_TEST
#include "rozhrani.c"
#include <assert.h>

typedef struct { uintptr_t a,b,c; const char *text; } Result;
typedef uint8_t (*FakeCall)(void*,uintptr_t,void*,const void*);
static uint8_t success;
static unsigned called;
static const char *mockGet(void *ctx,uint32_t h,uintptr_t opt){
    assert(ctx==(void*)17&&opt==0x7f);
    ++called;
    return h==0x5f075730?"Stranger":"Other English";
}
static uint8_t mockResolve(void *entry,uintptr_t opt,void *out){
    assert(entry&&opt==0x71);
    Result *r=out;
    r->text="Messages";
    ++called;
    return success;
}
static void *target(byte *p){
    int32_t d;memcpy(&d,p+1,4);return p+5+d;
}
static void check_all(const char *file){
    FILE *f=fopen(file,"rb");assert(f&&dialog);
    uint32_t size,id,n=0,found=0;
    char en[32770];
    byte expected[32],actual[32];
    while(fread(&size,1,4,f)==4){
        assert(size<sizeof en&&fread(en,1,size,f)==size);
        en[size]=0;
        assert(fread(&id,1,4,f)==4);
        assert(fread(expected,1,32,f)==32);
        const char *cs=search_labels(db,labels,pool,id,en);
        if(cs==en)cs=search_labels(dialog,dialog_labels,dialog_pool,id,en);
        if(cs!=en)found++;
        assert(fingerprint(cs,actual)&&!memcmp(expected,actual,32));
        ++n;
    }
    assert(feof(f)&&!ferror(f));fclose(f);
    printf("Native labels: %u records, %u replacements verified.\n",n,found);
    assert(n>570000);
}
int main(int argc,char **argv){
    assert(argc==2||argc==3);
    wcscpy(dir,L"dist\\");
    assert(load_db()&&db->n>22000);
    if(GetFileAttributesW(L"dist\\DialogyCZ.csb")!=INVALID_FILE_ATTRIBUTES){
        const Header *old=db;
        assert(load_dialog()&&dialog->n>450000&&db==old);
        const char *en="You forget about me?~n~~m~Course not.";
        const char *cs=lookup(0x5FC406E8,en,0);
        assert(cs!=en&&strstr(cs,"~n~~m~")&&!strstr(cs,"Course not"));
        assert(lookup(0x5FC406E9,en,0)==en);
        assert(lookup(0x5FC406E8,"Wrong",1)[0]=='W');
        assert(!strcmp(lookup(0x5FC406E8,en,1),cs));
        assert(!strcmp(lookup(0x5A81D9C2,"You've been inside five years,",0),"Seděla jsi pět let v base,"));
        assert(!strcmp(lookup(0xAAF4AC02,"And now with you getting out",1),"A teď, když tě pustili z vězení,"));
        assert(!strcmp(lookup(0xDE829F8D,"Well, you got out early, you know?~n~~m~Uh-huh.",0),
                       "No jo, vždyť tě pustili dřív, víš?~n~~m~Mhm."));
        printf("OK: %u dialogue labels, two paths, ID and wording.\n",dialog->n);
    }
    wcscpy(dir,L"build\\");
    if(argc==3)check_all(argv[2]);
    printf("Dictionary OK, %u labels.\n",db->n);
    assert(!strcmp(lookup(0xb849cc12,"Stranger",0),"Neznámá"));
    assert(!strcmp(lookup(0x0dbac8d0," Clone Key",1)," Zkopírovat klíč"));
    assert(!strcmp(lookup(0xf32d9425,"Messages",1),"Zprávy"));
    assert(!strcmp(lookup(0x5f075730,"Stranger",0),"Neznámý"));
    assert(!strcmp(lookup(0x3ad1f26c,"Camera",0),"Kamera"));
    assert(!strcmp(lookup(0x4dba207f,"Camera",1),"Fotoaparát"));
    assert(!strcmp(lookup(0xeab95b68,"Settings",1),"Nastavení"));
    const char *absent="Absent key {17} ~not_a_label~";
    assert(lookup(0xf32d9425,absent,0)==absent&&!lookup(0,NULL,1));
    assert(!strcmp(lookup(0x5f075730,"Messages",1),"Messages"));
    uint32_t size=sizeof(Header)+sizeof(Label)*db->n+db->bytes;
    Header *tmp=malloc(size);assert(tmp);memcpy(tmp,db,size);
    tmp->crc^=1;assert(!parse(tmp,size));tmp->crc^=1;
    assert(!parse(tmp,size-1));
    Label *a=(Label*)(tmp+1);
    a[0].en=tmp->bytes;
    tmp->crc=crc32_bytes((byte*)a,size-sizeof(Header));
    assert(!parse(tmp,size));free(tmp);
    FILE *f=fopen(argv[1],"rb"); assert(f);
    byte *base=VirtualAlloc(NULL,0xb06d000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE); assert(base);
    assert(fread(base,1,1024,f)==1024);
    IMAGE_NT_HEADERS64 *nt=(void*)(base+((IMAGE_DOS_HEADER*)base)->e_lfanew);
    IMAGE_SECTION_HEADER *first=IMAGE_FIRST_SECTION(nt);
    assert(first->VirtualAddress==0x1000 && first->SizeOfRawData<0xa000000);
    fseek(f,first->PointerToRawData,SEEK_SET);
    assert(fread(base+first->VirtualAddress,1,first->SizeOfRawData,f)==first->SizeOfRawData);
    fclose(f);
    assert(compatible(base));
    byte *s=base+TEXT_RVA,*b=base+WIDGET_RVA;
    b[5]^=1;assert(!install(base));b[5]^=1;
    s[4]^=1;assert(!install(base));s[4]^=1;
    nt->OptionalHeader.SizeOfImage++;assert(!install(base));nt->OptionalHeader.SizeOfImage--;
    assert(install(base)&&!install(base));
    assert(*s==0xe9 && s[5]==0x90 && s[6]==0x90 && !memcmp(s+7,textSig+7,sizeof(textSig)-7));
    assert(*b==0xe8 && b[5]==0x90 && !memcmp(b+6,widgetSig+14,sizeof(widgetSig)-14));
    assert(!memcmp((byte*)original,textSig,7)&&target((byte*)original+7)==s+7);
    original=mockGet;
    GetText get=(GetText)target(s);
    assert(!strcmp(get((void*)17,0x5f075730,0x7f),"Neznámý"));
    assert(!strcmp(get((void*)17,0xabcdef,0x7f),"Other English"));
    /* Win64 adapter for the widget bridge. Supply a fake entry in R14
       and a fake widget containing the test label ID in RSI. */
    byte mock[]={0x41,0x56,0x56,0x48,0x83,0xec,0x28,0x49,0x89,0xce,0x4c,0x89,0xce,
        0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xd0,0x48,0x83,0xc4,0x28,0x5e,0x41,0x5e,0xc3};
    void *bridge=target(b); memcpy(mock+15,&bridge,8);
    byte *code=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    assert(code);memcpy(code,mock,sizeof mock);
    DWORD old;assert(VirtualProtect(code,4096,PAGE_EXECUTE_READ,&old));
    FlushInstructionCache(GetCurrentProcess(),code,sizeof mock);
    FakeCall invoke=(FakeCall)code;
    Resolve table[]={NULL,mockResolve};
    Resolve *v=table;
    uint32_t w[12]={0}; w[10]=0xf32d9425;
    Result out={1,2,3,NULL};
    success=0;assert(invoke(&v,0x71,&out,w)==0&&!strcmp(out.text,"Messages"));
    success=7;assert(invoke(&v,0x71,&out,w)==7&&!strcmp(out.text,"Zprávy"));
    w[10]=0x1234;assert(invoke(&v,0x71,&out,w)==7&&!strcmp(out.text,"Messages"));
    assert(out.a==1&&out.b==2&&out.c==3&&called==5);
    puts("OK: GetText + widget ABI, original fallback, statuses, CRC, offsets, version and conflict refusal.");
    return 0;
}
