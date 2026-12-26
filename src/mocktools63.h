// SPDX-License-Identifier: GPL-3.0-or-later
enum {TAG_LOADER=5,TAG_TOOL=4,TAG_REBOOT=2,TAG_SHUTDOWN=3,TAG_ABOUT=1,TAG_FIRMWARE=15,TAG_HIDDEN=21};
typedef struct {CHAR16 *Title;UINTN Row,Tag;} REFIT_MENU_ENTRY;
typedef struct {REFIT_MENU_ENTRY **Entries;UINTN EntryCount;} REFIT_MENU_SCREEN;
typedef struct {EFI_HANDLE DeviceHandle;} REFIT_VOLUME;
static REFIT_VOLUME *SelfVolume;
typedef struct {REFIT_MENU_ENTRY me;REFIT_VOLUME *Volume;} LOADER_ENTRY;
static BOOLEAN StriSubCmp(CHAR16 *s,CHAR16 *text){
 for(;*text;text++){UINTN i=0;while(s[i]&&text[i]==s[i])i++;if(!s[i])return TRUE;}
 return FALSE;
}
#include "refind-0.14.2/refind/tools63.h"
