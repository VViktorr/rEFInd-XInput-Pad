// SPDX-License-Identifier: GPL-3.0-or-later
// Host simulation of ACPI, EDID, graphics driver binding and GOP.
static void put62(UINT8 *p,UINT64 x,int n){for(int i=0;i<n;i++){p[i]=x&255;x>>=8;}}
static void fix62(UINT8 *p,int n,int off){
 p[off]=0;for(int i=0;i<n;i++)if(i!=off)p[off]-=p[i];
}
static void checkTables62(void){
 UINT8 *x=calloc(1,4096),*t=x+256,*v=t+76,*r=v+28;
 EFI_MEMORY_DESCRIPTOR desc={.Type=EfiACPIReclaimMemory,.PhysicalStart=(UINTN)x,.NumberOfPages=1};
 Map62 m={(UINT8*)&desc,sizeof desc,sizeof desc};
 memcpy(x,"XSDT",4);x[4]=44;put62(x+36,(UINTN)t,8);fix62(x,44,9);
 memcpy(t,"VFCT",4);put62(t+4,616,4);t[52]=76;v[0]=9;put62(v+12,0x75501002,4);put62(v+24,512,4);
 put62(r,0xaa55,2);r[0x48]=0x50;r[0x50]=36;memcpy(r+0x54,"ATOM",4);r[0x70]=0x80;
 r[0x80]=50;r[0x82]=2;r[0x83]=1;r[0xb0]=0xc0;
 UINT8 *a=r+0xc0;a[0]=72;a[2]=1;a[3]=5;a[6]=4;
 for(int i=0;i<4;i++){a[8+i*16]=i<2?0x13:12;a[9+i*16]=0x31+i;a[10+i*16]=72+4*i;a[72+i*4]=2;a[73+i*4]=4;}
 fix62(t,616,9);
 assert(xsdt62(&m,(UINTN)x,9,0,0)==4);
 assert(!xsdt62(&m,(UINTN)x,8,0,0));
 desc.Type=EfiMemoryMappedIO;assert(!xsdt62(&m,(UINTN)x,9,0,0));desc.Type=EfiACPIMemoryNVS;
 assert(!ram62(&m,~(UINT64)0-1,4));assert(!ram62(&m,(UINTN)x+4064,48));
 assert(!ram62(&m,(UINTN)x-1,1));
 t[9]++;assert(!xsdt62(&m,(UINTN)x,9,0,0));t[9]--;
 x[9]++;assert(!xsdt62(&m,(UINTN)x,9,0,0));x[9]--;
 a[3]=4;assert(atom62(r,512)==4);a[6]=5;assert(!atom62(r,512));a[6]=4;
 for(int n=0;n<264;n++)assert(!atom62(r,n));
 for(int i=0;i<512;i++){UINT8 prev=r[i];r[i]=255;atom62(r,512);r[i]=prev;}
 put62(v+24,513,4);fix62(t,616,9);assert(!xsdt62(&m,(UINTN)x,9,0,0));
 free(x);
 used57=sizeof(report57)-4;for(int i=0;i<50;i++)append57(L"");
 assert(used57<sizeof report57&&partial57);used57=0;partial57=FALSE;
 puts("PASS XSDT, VFCT and ATOM 1.4/1.5, wrong BDF, bad checksums, IO memory excluded, bounds");
}
static EFI_PCI_IO_PROTOCOL pci62;
static EFI_DRIVER_BINDING_PROTOCOL db62;
static UINT32 paths62[4][4]={{0x80302,0x80010301,0x4ff7f,0},{0x80302,0x80010302,0x4ff7f,0},
                            {0xc0302,0x80010302,0x80010301,0x4ff7f},
                            {0xc0302,0x80010301,0x80010302,0x4ff7f}};
static UINT8 ed62[2][128]={{0,255,255,255,255,255,255,0,0x1e,0x6d,0x15,0x77},{0,255,255,255,255,255,255,0,0x1e,0x6d,0xa0,0xc0}};
static EFI_EDID_DISCOVERED_PROTOCOL displays62[2]={{128,ed62[0]},{128,ed62[1]}};
static int pair62,active62,starts62,deny62,ticks62,fills62,other62,shadow62;
static int supportedCalls62,supportedOrder62[16],startOrder62[12];
static GOP55 dummy62[2];
static EFI_GRAPHICS_OUTPUT_MODE_INFORMATION info62[2];
static EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE mode62[2];
static EFI_STATUS EFIAPI locate62(EFI_LOCATE_SEARCH_TYPE t,EFI_GUID *g,VOID *x,UINTN *n,EFI_HANDLE **l){
 EFI_GUID dp=EFI_DEVICE_PATH_PROTOCOL_GUID,gg=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
 *l=calloc(4,sizeof(EFI_HANDLE));
 if(!memcmp(g,&gg,sizeof gg)&&!other62){*n=1;**l=paths62[active62-1];}
 else {*n=!memcmp(g,&dp,sizeof dp)?2+pair62:2;for(UINTN j=0;j<*n;j++)(*l)[j]=paths62[j>2?2:j];}
 return EFI_SUCCESS;
}
static EFI_STATUS EFIAPI readPci62(EFI_PCI_IO_PROTOCOL *p,EFI_PCI_IO_PROTOCOL_WIDTH w,UINT32 off,UINTN n,VOID *data){
 assert(p==&pci62&&w==EfiPciIoWidthUint32&&!off&&(n==1||n==3));UINT32 *b=data;
 b[0]=0x75501002;if(n==3)b[2]=0x030000c0;return EFI_SUCCESS;
}
static EFI_STATUS EFIAPI open62(EFI_HANDLE h,EFI_GUID *g,EFI_OPEN_PROTOCOL_INFORMATION_ENTRY **out,UINTN *n){
 *n=1;*out=calloc(1,sizeof **out);(*out)->AgentHandle=&db62;(*out)->Attributes=EFI_OPEN_PROTOCOL_BY_DRIVER;return EFI_SUCCESS;
}
static EFI_STATUS EFIAPI handle62(EFI_HANDLE h,EFI_GUID *g,VOID **out){
 EFI_GUID dp=EFI_DEVICE_PATH_PROTOCOL_GUID,gg=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID,pci=EFI_PCI_IO_PROTOCOL_GUID,bind=EFI_DRIVER_BINDING_PROTOCOL_GUID;
 EFI_GUID ed=EFI_EDID_DISCOVERED_PROTOCOL_GUID,ea=EFI_EDID_ACTIVE_PROTOCOL_GUID;
 int i=h==paths62[0]?0:h==paths62[1]?1:2;
 if(h==&mode60&&!memcmp(g,&pci,sizeof pci))*out=&pci62;
 else if(h==&db62&&!memcmp(g,&bind,sizeof bind))*out=&db62;
 else if(!memcmp(g,&dp,sizeof dp))*out=h;
 else if(i!=2&&(!memcmp(g,&ed,sizeof ed)||!memcmp(g,&ea,sizeof ea)))*out=&displays62[i];
 else if(!memcmp(g,&gg,sizeof gg)&&(other62||active62==i+1))*out=dummy62+(other62&&i==1);
 else return EFI_NOT_FOUND;
 return 0;
}
static EFI_STATUS EFIAPI support62(EFI_DRIVER_BINDING_PROTOCOL *d,EFI_HANDLE h,EFI_DEVICE_PATH *p){
 assert(d==&db62&&h==&mode60);
 UINTN mask=adr59((UINT8*)p);
 if(mask==3){
  assert(supportedCalls62<16);
  supportedOrder62[supportedCalls62++]=((UINT32*)p)[1]==DP58?1:2;
  if(deny62==1)return EFI_UNSUPPORTED;
  if(deny62==3&&((UINT32*)p)[1]==DP58)return EFI_INVALID_PARAMETER;
  if(deny62==4&&((UINT32*)p)[1]==DP58)return EFI_DEVICE_ERROR;
 }
 return EFI_SUCCESS;
}
static int routes63[12],num63,overlays63,badblt63;
static EFI_STATUS EFIAPI start62(EFI_DRIVER_BINDING_PROTOCOL *d,EFI_HANDLE h,EFI_DEVICE_PATH *p){
 assert(p);UINTN k=adr59((UINT8*)p);assert(k>=1&&k<=3&&starts62<12);
 if(k==3){
  assert(!memcmp(p,paths62[2],16)||!memcmp(p,paths62[3],16));
  startOrder62[starts62]=((UINT32*)p)[1]==DP58?1:2;
 }else assert(!memcmp(p,paths62[k-1],12));
 routes63[starts62++]=k;
 if(deny62==2&&starts62==1)return EFI_UNSUPPORTED;
 active62=k;return 0;
}
static EFI_STATUS EFIAPI query63(GOP55 *g,UINT32 i,UINTN *n,EFI_GRAPHICS_OUTPUT_MODE_INFORMATION **m){
 if(i!=1)return query59(g,i,n,m);
 *n=sizeof **m;*m=calloc(1,*n);
 (*m)->HorizontalResolution=2560;(*m)->VerticalResolution=1080;return EFI_SUCCESS;
}
static EFI_STATUS EFIAPI set62(GOP55 *g,UINT32 i){
 assert(i<=2);g->Mode->Info->HorizontalResolution=i==0?1920:i==1?2560:3840;
 g->Mode->Info->VerticalResolution=i==2?2160:1080;return 0;
}
static EFI_STATUS EFIAPI stall62(UINTN us){if(us==150000)return 0;assert(us==100000);ticks62++;return 0;}
static EFI_STATUS EFIAPI blit62(GOP55 *g,EFI_GRAPHICS_OUTPUT_BLT_PIXEL *buf,EFI_GRAPHICS_OUTPUT_BLT_OPERATION op,UINTN sx,UINTN sy,UINTN x,UINTN y,UINTN w,UINTN h,UINTN delta){
 UINTN W=g->Mode->Info->HorizontalResolution,H=g->Mode->Info->VerticalResolution;
 assert(x+w<=W&&y+h<=H&&w&&h);
 if(op==EfiBltVideoFill){
    if(w!=W){assert(x==W*(fills62%6)/6&&y==0&&h==H);fills62++;}
 }else if(h<H){
    assert(op==EfiBltBufferToVideo&&delta==W*4&&w==W);
    assert(buf[0].Blue==39&&buf[w*h-1].Reserved==0);
    overlays63++;if(badblt63)return EFI_DEVICE_ERROR;
 }else {assert(other62&&g==&dummy62[1]&&w==1920&&h==1080);
   if(op==EfiBltVideoToBltBuffer){shadow62=1;buf->Red=10;}
   else {assert(shadow62&&op==EfiBltBufferToVideo&&buf->Red==10);shadow62=2;}
 }
 return 0;
}
static EFI_STATUS EFIAPI esc63(SIMPLE_INPUT_INTERFACE *i,EFI_INPUT_KEY *k){
 if(ticks62<4)return EFI_NOT_READY;k->ScanCode=SCAN_ESC;return 0;
}
static EFI_STATUS EFIAPI listing63(EFI_HANDLE h,EFI_GUID ***a,UINTN *count){
    static EFI_GUID g=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    *a=calloc(1,sizeof(EFI_GUID*));**a=&g;*count=1;num63++;return 0;
}
static EFI_STATUS EFIAPI newTimer63(UINT32 type,EFI_TPL tpl,EFI_EVENT_NOTIFY notify,VOID *ct,EFI_EVENT *out){
 assert(type==EVT_TIMER&&!notify);*out=&db62;return 0;
}
static int close63,clock63;
static EFI_STATUS EFIAPI setTimer63(EFI_EVENT event,EFI_TIMER_DELAY how,UINT64 interval){
 assert(event==&db62&&how==TimerPeriodic&&interval==10000000);clock63=ticks62;return 0;
}
static EFI_STATUS EFIAPI timer63(EFI_EVENT event){
 assert(event==&db62);if(ticks62-clock63<10)return EFI_NOT_READY;clock63=ticks62;return EFI_SUCCESS;
}
static EFI_STATUS EFIAPI closeTimer63(EFI_EVENT event){assert(event==&db62);close63++;return 0;}
static void checkClone62(void){
 EFI_BOOT_SERVICES backup=bs;
 bs.LocateHandleBuffer=locate62;bs.HandleProtocol=handle62;bs.Stall=stall62;bs.LocateDevicePath=simDevice;
 bs.OpenProtocolInformation=open62;pci62.Pci.Read=readPci62;
 db62=(EFI_DRIVER_BINDING_PROTOCOL){.Version=0x3090b,.Supported=support62,.Start=start62};
 for(int i=0;i<2;i++){
  fix62(ed62[i],128,127);
  for(unsigned j=0;j<4;j++){UINT32 a[3]={0x80302,0x80010300+j,0x4ff7f};assert(identify58((UINT8*)a,ed62[i],128)==i+1);}
  info62[i]=(EFI_GRAPHICS_OUTPUT_MODE_INFORMATION){.HorizontalResolution=1920,.VerticalResolution=1080};
  mode62[i]=(EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE){.MaxMode=3,.Info=&info62[i],.FrameBufferBase=0x1000000U*(i+1),.FrameBufferSize=8294400};
  dummy62[i]=(GOP55){.Mode=&mode62[i],.Blt=blit62,.SetMode=set62,.QueryMode=query63};
 }
 primary=dummy62;count55=1;active62=1;BOOLEAN touched=0;
 bs.ProtocolsPerHandle=listing63;
 db62.DriverBindingHandle=&db62;db62.ImageHandle=&db62;
 EFI_HANDLE ctrl=NULL;UINTN active=0,mask=0;assert(binding58(&ctrl,&active,&mask)==&db62&&active==1&&mask==3);
 inspect63(&mode60,&db62);assert(num63==4);
 puts("PASS passive protocol inventory on PCI, driver, DP and HDMI");
 for(int i=0;i<=6;i++){
   pair62=(i>=1&&i<=3)?1:i==4?2:0;
   deny62=(i==0||i==2)?1:i==3?2:0;
   starts62=ticks62=fills62=overlays63=supportedCalls62=0;
   memset(supportedOrder62,0,sizeof supportedOrder62);
   if(i==5)ed62[1][127]++;
   if(i==6){ed62[1][127]--;other62=1;count55=2;}
   job63=5;
   GOP55 *g=runTests63(&touched);
   if(i==1||i==3){
     assert(g==primary&&touched&&starts62==2&&active62==1&&now60==1);
     assert(DP58==0x80010301&&TV58==0x80010302);
     assert(ticks62==(i==1?150:0)&&fills62==(i==1?6:0));
   }else if(i==6){
     assert(!touched&&!g&&ticks62==150&&fills62==12&&shadow62==2&&overlays63==30);
   }else assert(!touched&&!g&&!starts62&&!ticks62&&!fills62);
   if(i==0)assert(supportedCalls62==2&&supportedOrder62[0]==1&&supportedOrder62[1]==2);
   if(i==2)assert(supportedCalls62==1&&supportedOrder62[0]==2);
   if(i==4||i==5||i==6)assert(!supportedCalls62);
 }
 puts("PASS advertised GOP, synthetic order rejection, ambiguous paths, EDID failure and independent GOPs");
 other62=pair62=deny62=0;count55=1;

 // No advertised pair: first synthetic ordering accepted and restored.
 starts62=ticks62=fills62=overlays63=supportedCalls62=0;deny62=0;job63=5;
 memset(supportedOrder62,0,sizeof supportedOrder62);memset(startOrder62,0,sizeof startOrder62);
 assert(runTests63(&touched)==primary&&touched&&starts62==2&&active62==1);
 assert(supportedCalls62==1&&supportedOrder62[0]==1&&routes63[0]==3&&startOrder62[0]==1&&routes63[1]==1);

 // AMD rejects DP-first ordering as invalid, then accepts TV-first ordering.
 starts62=ticks62=fills62=overlays63=supportedCalls62=0;deny62=3;job63=5;
 memset(supportedOrder62,0,sizeof supportedOrder62);memset(startOrder62,0,sizeof startOrder62);
 assert(runTests63(&touched)==primary&&touched&&starts62==2&&active62==1);
 assert(supportedCalls62==2&&supportedOrder62[0]==1&&supportedOrder62[1]==2);
 assert(routes63[0]==3&&startOrder62[0]==2&&routes63[1]==1);

 // If Supported() accepts a synthetic path but Start() fails, recovery must still restore DP.
 starts62=ticks62=fills62=overlays63=supportedCalls62=0;deny62=2;job63=5;
 memset(startOrder62,0,sizeof startOrder62);
 assert(runTests63(&touched)==primary&&touched&&starts62==2&&active62==1);
 assert(supportedCalls62==1&&routes63[0]==3&&startOrder62[0]==1&&routes63[1]==1);

 // Unexpected Supported() errors must stop probing and must never call Start().
 starts62=ticks62=fills62=overlays63=supportedCalls62=0;deny62=4;job63=5;
 assert(!runTests63(&touched)&&!touched&&!starts62&&supportedCalls62==1);
 puts("PASS synthetic joint GOP probe, reversed ADR order, failed Start recovery and fail-closed errors");
 for(int start=1;start<=2;start++)for(int job=1;job<=4;job++){
    if(start==2){bs.CreateEvent=newTimer63;bs.CheckEvent=timer63;bs.SetTimer=setTimer63;bs.CloseEvent=closeTimer63;}
    set62(primary,start);active62=start;starts62=ticks62=fills62=overlays63=0;job63=job;
    assert(runTests63(&touched)==primary&&touched);
    assert(active62==start&&now60==(start==1?1:3)&&!failed63);
    assert(starts62==(job==4?3:2)&&routes63[starts62-1]==start);
    assert(routes63[0]==(job==1||job==4?1:2));
    if(job==4)assert(routes63[1]==2);
    assert(complete63==(job==1?2:job==2?8:job==3?4:10));
    assert(nextQuestion63()==(job==2?3:job==3?2:1));answer63(1);
    if(job==4){assert(nextQuestion63()==3);answer63(0);}
    assert(!ask63);
    assert(ticks62==(job==4?300:150)&&overlays63==(job==4?30:15)&&fills62==(job==4?12:6));
 }
 puts("PASS 15 seconds per display from DP and from HDMI, 4K, FHD, sequence, exact restore and overlays");
 assert(close63==5);puts("PASS UEFI periodic timer, cleanup, per-screen observations");
 job63=4;starts62=ticks62=0;st.ConIn=&cin54;cin54.ReadKeyStroke=esc63;
 assert(runTests63(&touched)==primary&&touched&&aborted63&&ticks62==4&&active62==2&&starts62==2);
 st.ConIn=NULL;starts62=0;job63=2;badblt63=1;
 assert(runTests63(&touched)==primary&&touched&&failed63==8&&active62==2);badblt63=0;
 starts62=0;job63=2;primary->Mode->MaxMode=2;set62(primary,1);active62=1;
 assert(runTests63(&touched)==primary&&touched&&failed63==8&&active62==1);
 primary->Mode->MaxMode=3;
 puts("PASS Esc interrupts both stages, failed BLT, unsupported 4K, return to original path");
 bs=backup;primary=NULL;result62=NULL;survey62=FALSE;
}
