static unsigned sets59,queries59;
static EFI_STATUS EFIAPI query59(GOP55 *g,UINT32 i,UINTN *n,EFI_GRAPHICS_OUTPUT_MODE_INFORMATION **m){
    queries59++;
    if(i==1)return EFI_DEVICE_ERROR;
    *n=sizeof(**m);*m=calloc(1,*n);
    (*m)->HorizontalResolution=i==0?1920:3840;
    (*m)->VerticalResolution=i==0?1080:2160;
    return 0;
}
static EFI_STATUS EFIAPI set59(GOP55 *g,UINT32 i){
    assert(i==0||i==2);sets59++;g->Mode->Mode=i;return 0;
}
static void check59(void){
    UINT32 path[4];
    assert(adr59((UINT8*)request59(path,8))==1);
    assert(adr59((UINT8*)request59(path,11))==2);
    assert(adr59((UINT8*)request59(path,12))==3);
    assert(path[1]==TV58&&path[2]==DP58);
    assert(adr59((UINT8*)request59(path,10))==3);
    assert(path[1]==DP58&&path[2]==TV58);
    path[2]=DP58;assert(!adr59((UINT8*)path));
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE m={.MaxMode=3,.Mode=0};
    GOP55 g={.Mode=&m,.QueryMode=query59,.SetMode=set59};
    assert(!modes59(&g,1920,1080,FALSE)&&!sets59);
    assert(!modes59(&g,1920,1080,TRUE)&&sets59==1&&m.Mode==0);
    assert(!modes59(&g,3840,2160,TRUE)&&sets59==2&&m.Mode==2);
    assert(modes59(&g,2560,1080,TRUE)==EFI_UNSUPPORTED&&sets59==2&&queries59==12);
    assert(modes59(NULL,1920,1080,TRUE)==EFI_NOT_FOUND);
    puts("PASS DP/TV/reverse clone, dry run, same-mode forced, UHD, absent mode, missing GOP");
}
static void check60(void){
    EFI_INPUT_KEY k={0};
    assert(map54(0x4000,&k)&&k.ScanCode==0x7efe);assert(!map54(0x4000,&k));last54=0;
    now60=1;assert(action60(FALSE,k.ScanCode,1,0)==2);
    assert(!action60(FALSE,0,1,0));
    lift60=TRUE;boot60=3;uhd60=TRUE;
    assert(!action60(FALSE,0,0,1));
    assert(action60(FALSE,0,1,0)==3);
    assert(!action60(FALSE,0,1,0));
    now60=3;assert(action60(TRUE,0,1,0)==1);
    now60=1;assert(!action60(FALSE,0,1,0));
    assert(action60(TRUE,SCAN_F11,1,0)==3);
    now60=3;assert(action60(FALSE,0x7efe,1,0)==1);
    assert(action60(TRUE,SCAN_F8,1,0)==1);
    assert(!action60(FALSE,0,0,0));
    assert(!action60(FALSE,0,1,0));
    for(int i=0;i<100;i++){
        now60=3;
        assert(action60(FALSE,0,0,1)==1);
        assert(!action60(FALSE,0,0,1));
        now60=1;
        assert(!action60(FALSE,0,0,0));
        assert(action60(FALSE,0,1,0)==3);
    }
    puts("PASS 100 dock/wake cycles and transient disconnect");
    now60=boot60=uhd60=lift60=latched60=0;
    puts("PASS X edge, F8/F11, dock wake once, keyboard priority, no rebound");
}
static UINT32 livePath[4];static UINTN stage60;static int fail60;
static EFI_GRAPHICS_OUTPUT_MODE_INFORMATION info60;
static EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE mode60={.MaxMode=3,.Info=&info60};
static GOP55 before60,after60;
static EFI_STATUS EFIAPI simLocate(EFI_LOCATE_SEARCH_TYPE t,EFI_GUID *g,VOID *x,UINTN *n,EFI_HANDLE **l){
 *n=1;*l=malloc(sizeof(EFI_HANDLE));**l=livePath;return 0;
}
static EFI_STATUS EFIAPI simDevice(EFI_GUID *g,EFI_DEVICE_PATH **p,EFI_HANDLE *h){*h=&mode60;return 0;}
static EFI_STATUS EFIAPI simHandle(EFI_HANDLE h,EFI_GUID *g,VOID **out){
 EFI_GUID dp=EFI_DEVICE_PATH_PROTOCOL_GUID,gg=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
 if(!memcmp(g,&dp,sizeof dp))*out=livePath;
 else if(!memcmp(g,&gg,sizeof gg))*out=stage60==1?&before60:&after60;
 else return EFI_NOT_FOUND;
 return 0;
}
static EFI_STATUS EFIAPI simSet(GOP55 *g,UINT32 i){
 assert(g==&before60&&stage60==1);stage60=2;
 info60.HorizontalResolution=i==0?1920:3840;info60.VerticalResolution=i==0?1080:2160;
 return 0;
}
static EFI_STATUS EFIAPI simStall(UINTN us){return 0;}
static EFI_STATUS EFIAPI simSupport(EFI_DRIVER_BINDING_PROTOCOL *d,EFI_HANDLE h,EFI_DEVICE_PATH *p){return 0;}
static EFI_STATUS EFIAPI simStart(EFI_DRIVER_BINDING_PROTOCOL *d,EFI_HANDLE h,EFI_DEVICE_PATH *p){
 stage60=1;memcpy(livePath,p,16);if(fail60)livePath[1]=DP58;return 0;
}
static void liveTest(void){
 EFI_BOOT_SERVICES backup=bs;
 bs.LocateHandleBuffer=simLocate;bs.HandleProtocol=simHandle;bs.Stall=simStall;bs.LocateDevicePath=simDevice;
 before60=(GOP55){.Mode=&mode60,.QueryMode=query59,.SetMode=simSet};
 after60=(GOP55){.Mode=&mode60,.Blt=blit};
 EFI_DRIVER_BINDING_PROTOCOL db={.Supported=simSupport,.Start=simStart};
 BOOLEAN touched=FALSE;
 assert(activate60(&mode60,&db,2,&touched)==&after60&&stage60==2&&touched);
 assert(activate60(&mode60,&db,3,&touched)==&after60&&stage60==2);
 mode60.MaxMode=1;assert(!activate60(&mode60,&db,3,&touched)&&stage60==1);
 assert(activate60(&mode60,&db,2,&touched)==&after60);
 fail60=1;assert(!activate60(&mode60,&db,2,&touched)&&stage60==1);
 bs=backup;x0=x1=y0=y1=0;
 puts("PASS GOP replaced after SetMode, 1080p/4K, UHD unavailable then FHD, wrong ADR rejected");
}
