// SPDX-License-Identifier: GPL-3.0-or-later
// Borrow actual rEFInd entries. Original storage remains owned by MainMenu.
static UINTN toolCount63;
static REFIT_MENU_ENTRY *picked63;
static REFIT_MENU_ENTRY **rack63;
static CHAR16 *toolName63(UINTN i){
    if(!i)return L"Menu Patriot (MOK, restart, wylaczenie)";
    REFIT_MENU_ENTRY *e=rack63[i-1];
    switch(e->Tag){
    case TAG_REBOOT:return L"Uruchom ponownie";
    case TAG_SHUTDOWN:return L"Wylacz komputer";
    case TAG_ABOUT:return L"Informacje o rEFInd";
    case TAG_FIRMWARE:return L"Ustawienia UEFI";
    case TAG_HIDDEN:return L"Ukryte pozycje";
    case TAG_TOOL:
        if(e->Title&&StriSubCmp(L"MOK",e->Title)){
            REFIT_VOLUME *v=((LOADER_ENTRY*)e)->Volume;
            if(v&&SelfVolume&&v->DeviceHandle==SelfVolume->DeviceHandle)return L"MOK - pendrive Patriot";
        }
        break;
    }
    return e->Title?e->Title:L"Narzedzie EFI";
}
// Present the first row as the whole screen. Keep the second row in the
// same allocation, outside EntryCount, for Settings > Tools.
static REFIT_MENU_ENTRY **split63(REFIT_MENU_SCREEN *s){
    UINTN n=s->EntryCount,j=0;BOOLEAN found=FALSE;
    rack63=NULL;toolCount63=0;picked63=NULL;
    if(!n||n>65535)return NULL;
    for(UINTN i=0;i<n;i++){
        REFIT_MENU_ENTRY *e=s->Entries[i];
        if(!e->Row&&e->Tag==TAG_LOADER&&e->Title&&StriSubCmp(L"Ustawienia",e->Title))found=TRUE;
    }
    if(!found)return NULL;
    REFIT_MENU_ENTRY **p=AllocatePool(n*sizeof(*p));
    if(!p)return NULL;
    for(UINTN i=0;i<n;i++)if(!s->Entries[i]->Row)p[j++]=s->Entries[i];
    rack63=p+j;
    for(UINTN i=0;i<n;i++)if(s->Entries[i]->Row)rack63[toolCount63++]=s->Entries[i];
    s->Entries=p;s->EntryCount=j;
    return p;
}
