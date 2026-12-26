// SPDX-License-Identifier: GPL-3.0-or-later
// Render changed lines only. The pad is polled exclusively at application level.
enum {HOME63,TEST63,PAD63,TOOLS63};
enum {PLAIN63=7,HEAD63=11,SEL63=31,OK63=10,WARN63=14,ERR63=12};
static CHAR16 cache63[22][65];
static UINTN paint63[22];
static VOID line63(UINTN row,UINTN color,CHAR16 *s){
    if(row>=22||!s)return;
    CHAR16 text[65];UINTN n=0;BOOLEAN same=paint63[row]==color;
    while(n<64&&s[n]){text[n]=s[n];n++;}
    while(n<64)text[n++]=' ';
    text[n]=0;
    for(UINTN i=0;i<64;i++){
        if(cache63[row][i]!=text[i])same=FALSE;
        cache63[row][i]=text[i];
    }
    if(same)return;
    paint63[row]=color;
    if(AllowGraphicsMode){
        UINTN fh=egGetFontHeight(),cw=egGetFontCellWidth(),lh=UGAHeight/25;
        if(!fh||!cw||!lh)return;
        UINTN sw=68*cw,sh=fh+6,dw=sw*lh/sh;
        if(dw>UGAWidth*94/100)dw=UGAWidth*94/100;
        EG_PIXEL bg={42,26,15,0};
        if(color==HEAD63){bg.b=87;bg.g=53;bg.r=26;}
        if(color==SEL63){bg.b=172;bg.g=96;bg.r=19;}
        if(color==OK63){bg.b=77;bg.g=88;bg.r=10;}
        if(color==WARN63){bg.b=23;bg.g=58;bg.r=97;}
        if(color==ERR63){bg.b=35;bg.g=28;bg.r=119;}
        EG_IMAGE *img=egCreateFilledImage(sw,sh,FALSE,&bg);
        if(!img)return;
        egRenderText(text,img,2*cw,3,20);
        EG_IMAGE *out=egScaleImage(img,dw,lh);
        if(out){egDrawImage(out,(UGAWidth-dw)/2,(UGAHeight-22*lh)/2+row*lh);if(out!=img)egFreeImage(out);}
        egFreeImage(img);
    }else if(ConHeight>row+1&&ConWidth>4){
        if(ConWidth<67)text[ConWidth-3]=0;
        refit_call2_wrapper(ST->ConOut->SetAttribute,ST->ConOut,color);
        refit_call3_wrapper(ST->ConOut->SetCursorPosition,ST->ConOut,1,row);
        refit_call2_wrapper(ST->ConOut->OutputString,ST->ConOut,text);
    }
}
static CHAR16 *tests63[]={
    L"1    Monitor DP                  2560 x 1080      15 s",
    L"2    Telewizor HDMI              3840 x 2160      15 s",
    L"3    Telewizor HDMI              1920 x 1080      15 s",
    L"4    Monitor, potem TV 4K                       2 x 15 s",
    L"F12  Klon (tylko gdy udostepnia go UEFI)         15 s",
    L"F10  Raport AMD, GOP i EDID                   gop63.log",
    L"     Test pada i lewego analogu                       >"};
static CHAR16 *state63(UINTN id){
    return (complete63&(1U<<id))?L"wyslano":(failed63&(1U<<id))?L"blad":L"-";
}
static VOID draw63(UINTN page,UINTN sel,BOOLEAN confirm,CHAR16 *msg){
    CHAR16 b[160]={0};
    BOOLEAN used[22]={0};
#define LINE(r,c,s) do{used[r]=TRUE;line63(r,c,s);}while(0)
#define SHOW(r,c,...) do{SPrint(b,sizeof b,__VA_ARGS__);LINE(r,c,b);}while(0)
#define ITEM(r,i,...) do{SPrint(b,sizeof b,__VA_ARGS__);CHAR16 line[68]={0};SPrint(line,sizeof line,L"%s %s",sel==(i)?L">":L" ",b);LINE(r,sel==(i)?SEL63:PLAIN63,line);}while(0)
    LINE(0,HEAD63,page==HOME63?L"PATRIOT 6.3     /     Ustawienia":
      page==TEST63?L"PATRIOT 6.3     /     Ustawienia     /     Testy":
      page==PAD63?L"PATRIOT 6.3     /     Testy     /     Pad 8BitDo":
      L"PATRIOT 6.3     /     Ustawienia     /     Narzedzia");
    if(page==HOME63){
        SHOW(2,PLAIN63,L"Aktywny ekran   %s   %d x %d",names60[now60],UGAWidth,UGAHeight);
        ITEM(4,0,L"Testy i diagnostyka                                    >");
        ITEM(5,1,L"Narzedzia     MOK, restart, wylaczenie                 >");
        ITEM(7,2,L"V     Ekran startowy                %s",names60[boot60]);
        ITEM(8,3,L"P     Automatyka pada               %s",lift60?L"Wlaczona":L"Wylaczona");
        ITEM(9,4,L"Q     Tryb telewizora               %s",uhd60?L"4K":L"Full HD");
        ITEM(10,5,L"T     Czas startu                   %d s %s",optTime?times54[optTime]:GlobalConfig.Timeout,optTime?L"":L"(config)");
        ITEM(11,6,L"L     Log pada                      %s",logging54?L"Wlaczony":L"Wylaczony");
        ITEM(12,7,L"F1-6  Tryb pada                     %s",auto54?L"AUTO":names54[mode]);
        ITEM(14,8,L"S     Zapisz ustawienia na pendrivie");
        LINE(16,PLAIN63,L"F8  Monitor     F11  TV     M  Menu Patriot     F9  Testy");
        LINE(17,PLAIN63,L"F6  Async + LED      A  Szukaj trybu      0  Wylacz pad");
    }else if(page==TEST63){
        SHOW(2,PLAIN63,L"Teraz   %s   %d x %d    GOP %d    EDID %d/%d",names60[now60],UGAWidth,UGAHeight,count55,edids55,discovered57);
        for(UINTN i=0;i<7;i++)ITEM(4+i+(i>=4),i,L"%s",tests63[i]);
        SHOW(14,PLAIN63,L"Pasy    DP %s    TV 4K %s    TV FHD %s",state63(1),state63(3),state63(2));
        if(ask63)SHOW(15,WARN63,L"Czy pasy byly widoczne na ekranie %s?",names60[nextQuestion63()]);
        else if(survey62)LINE(15,WARN63,L"Czy pasy byly widoczne na obu ekranach jednoczesnie?");
        else LINE(15,PLAIN63,L"Wyslano = zakonczono rysowanie. Sprawdz obraz na ekranie.");
        LINE(17,PLAIN63,confirm?L"Po tescie powrot. W trakcie tylko Esc na klawiaturze.":L"Podczas pasow obsluga pada jest wstrzymana.");
    }else if(page==PAD63){
        SHOW(2,PLAIN63,L"Tryb   %s      PID %04x     USB %s",names54[mode],seen54,async54?L"async":pad54?L"sync":L"-");
        SHOW(4,OK63,L"Teraz   %04x  %s      Ostatni   %04x  %s",last54,key54(last54),button54,key54(button54));
        SHOW(6,HEAD63,L"Lewy analog     X %d     Y %d      %s",axisX62,axisY62,key54(stick62));
        SHOW(8,PLAIN63,L"Odczyty %d    XInput %d     Zmiany %d",reads54,valid54,changes54);
        SHOW(9,PLAIN63,L"Bledy %d      Utracone %d    Timeout %d",bad54,lost54,timeouts54);
        SHOW(10,PLAIN63,L"Pakiety %d    Inne %d     Bez danych %d",packets54,unknown54,idle54);
        SHOW(12,PLAIN63,L"xpad    EFI %016lx     USB %08x",initRc,initUsb);
        SHOW(13,PLAIN63,L"LED     EFI %016lx     USB %08x",ledRc,ledUsb);
        SHOW(14,PLAIN63,L"USB     EFI %016lx     USB %08x    %d B",readRc,readUsb,len54);
        SHOW(16,PLAIN63,L"Log %s     F1 - F6  zmiana trybu     S  zapisz",
         !logging54?L"OFF":logError54?L"BLAD":seq54>=256?L"LIMIT":L"ON");
        LINE(17,PLAIN63,L"F1/2  3 ms    F3  25 ms    F4  100 ms    F5/6  async");
    }else{
        LINE(2,PLAIN63,L"Wybierz narzedzie. Drugie potwierdzenie je uruchomi.");
        UINTN top=sel>=11?sel-10:0;
        for(UINTN i=top;i<=toolCount63&&i<top+11;i++)ITEM(4+i-top,i,L"%s",toolName63(i));
        SHOW(16,PLAIN63,L"Pozycja %d z %d    Do zatwierdzania uzyj MOK z Patriota.",sel+1,toolCount63+1);
    }
    LINE(19,blocked54?ERR63:confirm?WARN63:msg[0]?OK63:PLAIN63,blocked54?L"Blad USB. Odlacz odbiornik i nacisnij 0.":msg);
    LINE(21,HEAD63,(page==TEST63&&(ask63||survey62))?L"D / pad A   Tak     N / pad X   Nie     Esc / Y   Pomin":
         confirm?L"Enter / A  potwierdz      Esc / Y  anuluj":
         page==PAD63?L"Porusz analogiem i sprawdz przyciski.     Esc / Y  wstecz":
         L"Strzalki / analog    Enter / A  wybierz    Esc / Y  wstecz");
    for(UINTN i=0;i<22;i++)if(!used[i])line63(i,PLAIN63,L"");
#undef ITEM
#undef SHOW
#undef LINE
}
static BOOLEAN dashboard54(UINTN hot){
    UINTN prior60=boot60;BOOLEAN priorLift=lift60,priorUHD=uhd60;
    BOOLEAN tools=FALSE,confirm=FALSE,dirty=TRUE;
    UINTN page=result62?TEST63:hot==7?PAD63:HOME63,sel=result62&&job63?job63-1:0,redraw=0;
    CHAR16 *msg=result62?result62:L"";
    picked63=NULL;result62=NULL;
    if(page!=TEST63){ask63=0;survey62=FALSE;}
    for(UINTN j=0;j<22;j++)paint63[j]=0;
    if(AllowGraphicsMode){
        EG_PIXEL bg={26,13,6,0};egClearScreen(&bg);
        trace54(L"GOP panel width/height",UGAWidth,UGAHeight,0);
    }else{
        SwitchToText(FALSE);
        refit_call2_wrapper(ST->ConOut->SetAttribute,ST->ConOut,7);
        refit_call1_wrapper(ST->ConOut->ClearScreen,ST->ConOut);
    }
    if(hot>=1&&hot<=6)select54(hot,FALSE);
    if(hot==7){autoCount=0;select54(1,TRUE);}
    while(TRUE){
        if(dirty||(page==PAD63&&!(redraw%4))){draw63(page,sel,confirm,msg);dirty=FALSE;}
        EFI_INPUT_KEY k={0},pk={0};
        BOOLEAN keyboard=refit_call2_wrapper(ST->ConIn->ReadKeyStroke,ST->ConIn,&k)==EFI_SUCCESS;
        BOOLEAN wasAuto=auto54,game=poll54(&pk);
        if(wasAuto&&!auto54){msg=mode?L"Wykryto przycisk. S zapisuje tryb.":L"Brak przycisku w 6 trybach.";dirty=TRUE;game=FALSE;}
        if(game&&!keyboard)k=pk;
        redraw++;
        if(!keyboard&&!game){WaitForInput(40);continue;}
        dirty=TRUE;
        CHAR16 c=k.UnicodeChar;UINTN scan=k.ScanCode;
        if(c>='a'&&c<='z')c-=32;
        BOOLEAN enter=c==CHAR_CARRIAGE_RETURN;
        BOOLEAN back=scan==SCAN_ESC||c==27;
        if(page==PAD63&&!keyboard&&!(back&&(button54&0x8000)))continue;
        if(blocked54){if(c=='0')select54(0,FALSE);else WaitForInput(40);continue;}
        if(page==TEST63&&(ask63||survey62)){
            if(back){ask63=0;survey62=FALSE;msg=L"Pominieto odpowiedz.";continue;}
            if(c=='D'||c=='N'||(!keyboard&&(enter||scan==0x7efe))){
                BOOLEAN visible=c=='D'||enter;
                if(ask63)answer63(visible);else record62(visible);
                msg=saved57?L"Zapisano obserwacje w gop63.log.":L"Brak zapisu. Sprawdz log i miejsce na USB.";
            }
            continue;
        }
        if(confirm){
            confirm=FALSE;
            if(!enter&&c!='K'){msg=L"Anulowano.";continue;}
            if(page==TEST63){
                if(!AllowGraphicsMode){msg=L"Test wymaga trybu graficznego.";continue;}
                suppress54=last54!=0;
                if(!end54())continue;
                auto54=FALSE;job63=sel+1;pending60=4;break;
            }
            if(page==TOOLS63){
                suppress54=last54!=0;
                if(!end54())continue;
                if(sel)picked63=rack63[sel-1];
                auto54=FALSE;tools=TRUE;break;
            }
            continue;
        }
        if(back){
            if(page!=HOME63){
                sel=page==PAD63?6:page==TOOLS63?1:0;
                page=page==PAD63?TEST63:HOME63;msg=L"";continue;
            }
            suppress54=last54!=0;
            if(!end54())continue;
            auto54=FALSE;break;
        }
        UINTN count=page==HOME63?9:page==TEST63?7:toolCount63+1;
        BOOLEAN up=scan==SCAN_UP||scan==SCAN_LEFT,down=scan==SCAN_DOWN||scan==SCAN_RIGHT;
        if(page!=PAD63&&(up||down)){sel=(sel+(up?count-1:1))%count;msg=L"";continue;}
        if(page==TOOLS63){
            if(enter){confirm=TRUE;msg=L"Uruchomic wybrane narzedzie?";}
            continue;
        }
        if(page==HOME63&&scan==SCAN_F9){page=TEST63;sel=0;msg=L"";continue;}
        if(page==HOME63&&scan==SCAN_F10){page=TEST63;sel=5;msg=report60();continue;}
        if(page==TEST63){
            if(c>='1'&&c<='4'){sel=c-'1';enter=TRUE;}
            if(scan==SCAN_F10){sel=5;enter=TRUE;}
            if(scan==SCAN_F12){sel=4;enter=TRUE;}
            if(enter){
                if(sel==6){page=PAD63;sel=0;msg=L"";}
                else if(sel==5)msg=report60();
                else if(!AllowGraphicsMode)msg=L"Test wymaga trybu graficznego.";
                else {confirm=TRUE;msg=sel==3?L"Uruchomic DP i TV po kolei? 2 x 15 s.":L"Rozpoczac test na 15 s? K lub Enter potwierdza.";}
            }
            continue;
        }
        if(page==HOME63&&enter){
            if(sel<=1){page=sel?TOOLS63:TEST63;sel=0;msg=L"";continue;}
            if(sel==7){page=PAD63;sel=0;msg=L"F1 - F6 na klawiaturze wybiera tryb.";continue;}
            c=L"  VPQTL S"[sel];
        }
        if(page==HOME63&&(scan==SCAN_F8||scan==SCAN_F11||c=='M')){
            suppress54=last54!=0;
            if(!end54())continue;
            auto54=FALSE;
            if(c=='M')tools=TRUE;else pending60=scan==SCAN_F8?1:tv60();
            break;
        }
        if(c=='S'){
            if(auto54)msg=L"Najpierw wybierz tryb pada.";
            else if(prefs54(TRUE)){prior60=boot60;priorLift=lift60;priorUHD=uhd60;msg=L"Ustawienia zapisane na pendrivie.";}
            else msg=L"Blad zapisu ustawien.";
            continue;
        }
        if((scan>=SCAN_F1&&scan<=SCAN_F6)||c=='0')select54(c=='0'?0:scan-SCAN_F1+1,FALSE);
        else if(c=='A'){autoCount=0;select54(1,TRUE);msg=L"AUTO   Nacisnij i zwolnij kierunek.";continue;}
        else if(c=='Q')uhd60=!uhd60;
        else if(c=='P')lift60=!lift60;
        else if(c=='V')boot60=(boot60+1)%4;
        else if(c=='T')optTime=(optTime+1)%6;
        else if(c=='L')logging54=!logging54;
        else continue;
        msg=L"Zmiana tymczasowa. S zapisuje na kolejne uruchomienia.";
    }
    if(AllowGraphicsMode)BltClearScreen(TRUE);
    else{
        refit_call2_wrapper(ST->ConOut->SetAttribute,ST->ConOut,7);
        refit_call1_wrapper(ST->ConOut->ClearScreen,ST->ConOut);
    }
    boot60=prior60;lift60=priorLift;uhd60=priorUHD;return tools;
}
