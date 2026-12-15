/* Check matching and ABI on our own mock functions. Reads the Vodka image
 * as a data file, never loads it or invokes any game code. */
#define CZ_TEST
#include "titulky.c"
#include <assert.h>

static int seenNamed,seenPlain;
static uint32_t mockNamed(void *q,uint32_t duration,const char *s,uint32_t who,uint32_t color){
    assert(q==(void*)17&&duration==1500&&color==0x12345678);
    assert(who==0x18cb2583 || who==0x1ffa3b5b);
    assert(!strcmp(s,who==0x18cb2583?"Říkala jsem ti to!":"Říkal jsem ti to!"));
    seenNamed++;
    return 32;
}
static uint32_t mockPlain(void *q,uint32_t duration,const char *s){
    assert(q==(void*)18&&duration==2300);
    assert(!strcmp(s,"Co?")); seenPlain++;
    return 42;
}
static void *target(byte *base,int idx){
    byte *c=base+sites[idx].rva;
    int32_t d;
    memcpy(&d,c+1,4);
    return c+5+d;
}
static void check_all(const char *file){
    FILE *f=fopen(file,"rb");assert(f);
    uint32_t size,n=0,found=0;
    char en[32770];
    byte hashes[3][32],actual[32];
    while(fread(&size,1,4,f)==4){
        assert(size<sizeof en&&fread(en,1,size,f)==size);
        en[size]=0;
        const Line *row=find_line(en);
        int expected=fgetc(f);assert(expected==0||expected==1);
        assert((row!=NULL)==expected);
        if(row){
            assert(fread(hashes,1,sizeof hashes,f)==sizeof hashes);
            for(unsigned j=0;j<3;j++){
                assert(fingerprint(pool+row->cs[j],actual));
                assert(!memcmp(actual,hashes[j],32));
            }
            found++;
        }
        ++n;
    }
    assert(feof(f)&&!ferror(f));fclose(f);
    printf("Native lookup: %u records, %u matches, %u variants verified.\n",n,found,3*found);
    assert(n>480000);
}
int main(int argc,char **argv){
    assert(argc==2||argc==3);
    wcscpy(dir,L"dist\\");
    assert(load_db());
    index_translations();
    assert(slot_for("Co?",FALSE));
    char canon[128];
    assert(normalize_line("  A\t B…\r\n“C”\xC2\xA0 D’s ",canon,sizeof canon));
    assert(!strcmp(canon,"A B... \"C\" D's"));
    assert(!normalize_line("abcdef",canon,6));
    assert(db->n>350000&&db->speakers>300);
    printf("Dictionary OK, %u keys and %u speakers.\n",db->n,db->speakers);
    wcscpy(dir,L"build\\");
    if(argc==3)check_all(argv[2]);
    assert(gender(0x18cb2583)==1&&gender(0x1ffa3b5b)==2&&!gender(0));
    const char *x="Absent key {17} ~not_a_subtitle~";
    assert(translate(x,0)==x&&translate(NULL,0)==NULL);
    assert(!strcmp(translate(" I told you! ",0x18cb2583),"Říkala jsem ti to!"));
    assert(!strcmp(translate("I\ttold  you!  ",0x18cb2583),"Říkala jsem ti to!"));
    if(gender(0x3e223e66)){
        assert(gender(0x3e223e66)==2);
        assert(gender(0x18cb2583)==1&&gender(0x5900F1D4)==1);
        assert(!strcmp(translate("I told you!",0x3e223e66),"Říkal jsem ti to!"));
        assert(!strcmp(translate("I told you!",0x5900F1D4),"Říkala jsem ti to!"));
        assert(!strcmp(translate("You've been inside five years,",0x3e223e66),"Seděla jsi pět let v base,"));
        assert(!strcmp(translate("I missed you.",0),"Stýskalo se mi po tobě."));
        assert(!strcmp(translate("Říkal jsem ti to!",0x5900F1D4),"Říkala jsem ti to!"));
        assert(!strcmp(translate("Říkala jsem ti to!",0x3e223e66),"Říkal jsem ti to!"));
    }
    assert(!strcmp(translate("I'm Stefanie. Do you know why you're here?",0),"Jsem Stefanie. Víte, proč jste tady?"));
    assert(!strcmp(translate("Bad luck, I guess.",0x18cb2583),"Asi jsem měla smůlu."));
    uint32_t size=sizeof(Header)+sizeof(Speaker)*db->speakers+sizeof(Line)*db->n+db->bytes;
    db->crc^=1;
    assert(!parse(db,size));
    db->crc^=1;
    assert(!parse(db,size-1));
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
    for(int i=0;i<4;i++)assert(target(base,i)==base+(i<2?NAMED_RVA:PLAIN_RVA));
    base[sites[1].rva]^=1; assert(!install(base)); base[sites[1].rva]^=1;
    assert(install(base));assert(!install(base));
    originalNamed=mockNamed; originalPlain=mockPlain;
    for(int i=0;i<2;++i){
        Named a=(Named)target(base,i); Plain b=(Plain)target(base,i+2);
        assert(a((void*)17,1500,"I told you!",i?0x1ffa3b5b:0x18cb2583,0x12345678)==32);
        assert(b((void*)18,2300,"What?")==42);
    }
    assert(seenNamed==2&&seenPlain==2);
    puts("OK: 4 subtitle paths, both genders, fallback, input integrity, conflict refusal.");
    return 0;
}
