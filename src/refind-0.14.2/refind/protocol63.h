// SPDX-License-Identifier: GPL-3.0-or-later
// Inventory only. No private interfaces are invoked or probed for methods.
static VOID list63(EFI_HANDLE h,CHAR16 *role){
    if(!h||!BS->ProtocolsPerHandle)return;
    EFI_GUID **list=NULL;UINTN n=0;
    EFI_STATUS rc=refit_call3_wrapper(BS->ProtocolsPerHandle,h,&list,&n);
    REPORT59(L"Protocols %s count=%d status=%016lx",role,n,rc);
    if(EFI_ERROR(rc)||!list)return;
    if(n>128){n=128;partial57=TRUE;}
    for(UINTN i=0;i<n;i++){
        EFI_GUID *a=list[i];if(!a)continue;
        UINT8 *b=a->Data4;
        REPORT59(L"  %08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
            a->Data1,a->Data2,a->Data3,b[0],b[1],b[2],b[3],b[4],b[5],b[6],b[7]);
    }
    FreePool(list);
}
static VOID inspect63(EFI_HANDLE ctrl,EFI_DRIVER_BINDING_PROTOCOL *db){
    EFI_GUID dp=EFI_DEVICE_PATH_PROTOCOL_GUID,pci=EFI_PCI_IO_PROTOCOL_GUID;
    EFI_HANDLE *hs=NULL;UINTN n=0;
    append57(L"AMD handles. GUID inventory only. Unknown GUIDs do not imply clone support.");
    list63(ctrl,L"PCI");list63(db->DriverBindingHandle,L"DriverBinding");
    if(db->ImageHandle!=db->DriverBindingHandle)list63(db->ImageHandle,L"Driver image");
    if(EFI_ERROR(refit_call5_wrapper(BS->LocateHandleBuffer,ByProtocol,&dp,NULL,&n,&hs)))return;
    for(UINTN i=0;i<n;i++){
        EFI_DEVICE_PATH *p=NULL;EFI_HANDLE h=NULL;
        if(EFI_ERROR(refit_call3_wrapper(BS->HandleProtocol,hs[i],&dp,(VOID**)&p))||!p||
           EFI_ERROR(refit_call3_wrapper(BS->LocateDevicePath,&pci,&p,&h))||h!=ctrl)continue;
        UINTN which=adr59((UINT8*)p);
        if(which)list63(hs[i],which==1?L"DP":which==2?L"HDMI":L"DP+HDMI");
    }
    if(hs)FreePool(hs);
}
