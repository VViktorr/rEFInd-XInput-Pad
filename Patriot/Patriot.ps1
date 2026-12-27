#requires -Version 5.1
#requires -RunAsAdministrator
param([ValidateSet('Menu','Check')][string]$Mode="Menu",[ValidateSet("0","1","2","3","4","5","6","7","8","9","11","12","13","14","15","16","17","18")][string]$Action="0")
$ErrorActionPreference='Stop'
$sha='49aa409d42d43ac303c34c4f12a310509a7537a0e9bfb0f4bdad7e200ce9e4be'
$profiles=@{
    OLD=$sha
    DIRECT='8ecb86dae6e3b9fc50cd191f4c3835db204bea664999dc03a681645a3ee5a836'
    DETECT='7a981f22566890d48849f40b7e7a2fa88e84dcbee42a97981569d031be7a0219'
    MINIMAL='9d2383de56a40016a6f2d517d0c09a8536380403f4e534c097e5ee0371d59bba'
    V49PROBE='bd629f0d8ebb4f4c20b4076b87d03faff4456d8acb9428b29bc562dcb8277f2c'
    V49DEBUG='f39fc3d175603703afdfc3fa3165085d13d00d1682d0e3c97660942bb3aef474'
    V49SAFE='9828ed6aa89b06424e2af3e67503b5c0b6ce153ca2133a909aedc165f559c555'
    V48DEBUG='a1a86b13c0d557ee16f3490179bf7ee6eb751473566127c30a07a3fa2cd07345'
    V48SAFE='35d02b04fe79f78853583ae8a2e5c16c0f4ddad391baad18f75dce3ce8bf8a05'
    V47DEBUG='08e70548e05c0d303cd172ec50a6c23717d1a6821f57da17b20c193f1f3ea841'
    V47SAFE='8be5b2f58da8027ee5fc82c0bbe9a64e73d72915b02d37779df8a7f16b7ac7da'
    V45RELEASE='14ada8e59af99479cf8e8546668eba3407ae1b298c3a6dc97a3b551e5204aab4'
    V44RELEASE='a5e3765f40517353146e461859a16e0337860dd3f2bd6d34060727f782dce8a2'
    V45DEBUG='4ddcc000532c36dd0c23a61b2614a32227745e6d2ecd0ec194c109ba2285b203'
    V44DEBUG='33d703820e8f52675934267201df4bd133627867336356d19792bca7f7815551'
}
function Get-PatriotProfile($file){
    if (!(Test-Path -LiteralPath $file -PathType Leaf)){return 'NONE'}
    $h=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
    foreach($key in $profiles.Keys){if($h -eq $profiles[$key]){return $key}}
    return 'UNKNOWN'
}
function DisablePatriotPad {
    if (!(Test-Path -LiteralPath $driver)){return}
    $label=Get-PatriotProfile $driver
    if ($label -notin 'OLD','DIRECT','DETECT','MINIMAL','V44RELEASE','V44DEBUG','V45RELEASE','V45DEBUG','V47SAFE','V47DEBUG','V48SAFE','V48DEBUG','V49SAFE','V49DEBUG','V49PROBE'){throw 'Nieznany sterownik. Przerwano.'}
    New-Item -ItemType Directory -Force -Path $backup | Out-Null
    $out=Join-Path $backup "$label-$([guid]::NewGuid()).bak"
    Move-Item -LiteralPath $driver -Destination $out
    Write-Host "Kopia: $out"
}
if ($Action -eq "0" -or $Action -in "2","3","6","8","11","12","14","15","16","17","18") { try {
$ids=@(Get-PnpDevice -PresentOnly | ForEach-Object {
    if ($_.InstanceId -match '^USB\\(VID_2DC8&PID_[0-9A-F]{4})') {$Matches[1]}
} | Sort-Object -Unique)
Write-Host "8BitDo USB: $ids"
if ($ids -contains 'VID_2DC8&PID_6013'){Write-Host '6013 HID - menu 6.4 czeka na 310B'}
if ($ids -contains 'VID_2DC8&PID_310B'){Write-Host '310B - sprawdz w logu interfejs FF/5D/01'}
} catch { $ids=@(); Write-Warning $_.Exception.Message } } else {$ids=@()}
Write-Host "Sprawdzam pendrive Patriot..."
$roots=@(foreach($d in Get-Disk){
    if ($d.BusType -ne 'USB' -or $d.Size -ne 8011120640 -or $d.FriendlyName.Trim() -ne 'Patriot Memory' -or $d.PartitionStyle -ne 'MBR' -or $d.IsBoot -or $d.IsSystem) {continue}
    foreach($p in Get-Partition -DiskNumber $d.Number){
        if (!$p.DriveLetter) {continue}
        $v=Get-Volume -DriveLetter $p.DriveLetter
        $r="$($p.DriveLetter):"
        $m="$r\Patriot-Hades-test-v1.txt"
        if ($v.FileSystem -eq 'FAT32' -and (Test-Path $m) -and (Get-Content $m -Raw).Trim() -eq 'Hades-Patriot-v1') {$r}
    }
})
if ($roots.Count -ne 1) {throw 'Brak jednoznacznego Patriota z instalatora Hades-Patriot-v1'}
$root=$roots[0]
$b="$root\EFI\BOOT"
$conf="$b\refind.conf"
$backup="$root\Patriot50-backup"
$pad="$root\Patriot50"
$selection=Join-Path $pad 'profile.txt'
$selected='NONE'
if(Test-Path -LiteralPath $selection){$selected=(Get-Content -LiteralPath $selection -Raw).Trim()}
if ($selected -notin 'DIRECT','DETECT','MINIMAL'){$selected='NONE'}
$stage=Join-Path $pad "$selected.efi"
$driver="$b\drivers_x64\UsbXbox360Dxe.efi"
foreach($file in 'bootx64.efi','grubx64.efi','mmx64.efi','refind.conf'){
    if ($Action -eq '13' -and $file -eq 'grubx64.efi'){continue}
    if (!(Test-Path "$b\$file" -PathType Leaf)) {throw "Brak $file"}
}
$secure=Confirm-SecureBootUEFI
Write-Host "Patriot $root  Secure Boot $secure  Sterownik zewnetrzny $(Test-Path $driver)"
Write-Host "Zewnetrzny: $(Get-PatriotProfile $driver) | Przygotowany profil: $selected | Log rEFInd: $([bool](Select-String -Path $conf -Pattern '^[ ]*log_level +[1-4]'))"
if (Test-Path "$b\grubx64.efi"){
    $loaderHash=(Get-FileHash "$b\grubx64.efi" -Algorithm SHA256).Hash
    switch ($loaderHash) {
        'EAC079520D3D263B652DCC5330182CCAF42A1D47B5540DBFC545F3EB145A7E74' {Write-Host 'Loader: EDK2'}
        '0F7279D775D7F0AB479EE4A1A1F612E3C78CC8DF7936753296347BA3D3477784' {Write-Host 'Loader: GNU-EFI 4.6'}
        '6C689D8FF0F9ED62D52FED20BB4FD4F28558876DC46EF7D39A5B4382990ED93D' {Write-Host 'Loader: GNU-EFI 5.1'}
        '89F3D71EA5F17686FE84F320B0119C6C5B2B09D99693A82FDDFA94006019ADD4' {Write-Host 'Loader: GNU-EFI 5.2 - pad wbudowany'}
        'F03E2E62981A20DD02610462ABDC34DC99751AB3FD84764DAC27DD885435C702' {Write-Host 'Loader: GNU-EFI 5.3 - xpad init'}
        '69ACD4A89FDDD428D82DEDAB666F242278EADFC0500C81D1D263133752DD5A07' {Write-Host 'Loader: GNU-EFI 5.4 - F9 panel / F7 AUTO'}
        'B7BC8C2CE855B3C53B4562887FD1FDE13B32C925DE3F33B4D7245D35A9E3FA93' {Write-Host 'Loader: GNU-EFI 5.5 - GOP / F6 Async + LED'}
        '376B8E89CC96C7F9AB7FE84B9C256AEEC8F88A4A6EBA67312E1CDBBE24265CF0' {Write-Host 'Loader: GNU-EFI 5.6 - 4K / Y Esc'}
        'F428BF0B0F4EBC65C40C88E16217F4EFD4ECDDC11908A83836EDBDCD78E3E85C' {Write-Host 'Loader: GNU-EFI 5.7 - GOP EDID ADR'}
        'E0CBE06C8631A52DFE2A7DD6CC7F04B797FE33CBC794E0A9AF29F74431520604' {Write-Host 'Loader: GNU-EFI 5.8 - F10-F12 GOP'}
        '794119D757142C5D215A0B33A960259F06F1AE171C7CE5117D75ED8CF1A3B6AC' {Write-Host 'Loader: GNU-EFI 5.9 - F8 F10-F12 AMD GOP'}
        'E303AF2AB2A977C3848CA65C399A5818AA5C8F0998F51C25C1083EF835625DD6' {Write-Host 'Loader: GNU-EFI 6.0 - Live DP HDMI 8BitDo'}
        'A4EC2D741639A674497DD638302817572E7ADBE90B3C0CF582F65DA5FE27369C' {Write-Host 'Loader: GNU-EFI 6.1 (Patriot 6.1 / 6.1.1) - Auto Dock DP TV'}
        'D62EF372F13407B05CD085E5C089F107C3C1B5D6F6ABF3FE6BA47EF58883E7D6' {Write-Host 'Loader: GNU-EFI 6.2 - F6, lewy analog, test F12'}
        '4AF35352D239706FD791BD3AE0C6E33773F15CFD4AAED50E8DD38A866EC64AAE' {Write-Host 'Loader: GNU-EFI 6.3 - F6, lewy analog, testy DP i HDMI 15 s'}
        '7E296A3A9246C2F3C07B758E071DC08F6F6A9E125428E695E156C6464BBAB0E4' {Write-Host 'Loader: GNU-EFI 6.4 - eksperymentalny test wspolnego GOP F12'}
        default {Write-Host 'Loader: nierozpoznany'}
    }
}
if ($loaderHash -in '4AF35352D239706FD791BD3AE0C6E33773F15CFD4AAED50E8DD38A866EC64AAE','7E296A3A9246C2F3C07B758E071DC08F6F6A9E125428E695E156C6464BBAB0E4' -and (Test-Path "$b\patriot63.cfg" -PathType Leaf)){
    if ((Get-Item -LiteralPath "$b\patriot63.cfg").Length -eq 8){
        $val=[BitConverter]::ToString([IO.File]::ReadAllBytes("$b\patriot63.cfg"))
        if ($val -match '^50-3C-06-0[0-5]-0[01]-01-01-01$'){Write-Host 'Profil AUTO zachowany: DP 2560x1080 | TV 4K | F6 Async + LED'}
    }
    Write-Host "Zapisane opcje 6.3. Czas zapisany w panelu ma pierwszenstwo przed refind.conf."
}
Write-Host "Obecna konfiguracja:"
Get-Content $conf | Select-String '^(menuentry|resolution|banner |big_icon_size|showtools|default_selection|timeout)'
if ($Mode -eq 'Check' -or $Action -eq "6") {return}
$bak="$root\Patriot-41-backup"
if ($Action -eq "0") {
Write-Host '1 Auto 4K dla 6.4 | 14 Przygotuj 6.4 | 15 Aktywuj 6.4 | 16 Przywroc 6.3 | 17 Przywroc 6.2 | 4 Sterownik | 7 Czas menu | 8 Raport | 9 Log rEFInd'
$a=Read-Host 'Numer lub Enter aby wyjsc'
} else { $a=$Action }
if ($a -notin '1','2','3','4','5','7','8','9','11','12','13','14','15','16','17','18'){return}
if ($a -in '8','9'){
    $old=Get-Content -LiteralPath $conf -Raw
    $mark="# Patriot43 diagnostic log"
    $block=$mark+"$([char]13)$([char]10)log_level 3$([char]13)$([char]10)"
    if ($a -eq '9'){
        if ($old -notmatch '(?m)^# Patriot41\r?$' -or $old -match '[^\x00-\x7f]'){throw 'Inna konfiguracja'}
        if ($old.StartsWith($block)){
            $new=$old.Substring($block.Length)
            $msg='Wylaczono log rEFInd.'
        } else {
            if ($old -match '(?im)^[ \t]*log_level\b' -or $old.Contains($mark)){throw 'Istnieje inne ustawienie log_level'}
            $new=$block+$old
            $msg='Wlaczono log rEFInd. Po tescie wybierz 8, potem 9.'
        }
        New-Item -ItemType Directory -Force -Path $bak | Out-Null
        $safe="$bak\diagnostic-$([guid]::NewGuid()).conf"
        Copy-Item $conf $safe
        if ((Get-FileHash $safe).Hash -ne (Get-FileHash $conf).Hash){throw 'Blad kopii'}
        try {
            [IO.File]::WriteAllText($conf,$new,[Text.Encoding]::ASCII)
            if ([IO.File]::ReadAllText($conf) -cne $new){throw 'Blad zapisu'}
        } catch {Copy-Item $safe $conf -Force; throw}
        Write-Host $msg
        return
    }
    $folder=Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) ("Patriot-log-"+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    New-Item -ItemType Directory -Path $folder | Out-Null
    $report=@("Patriot=6.4","LoaderSHA256=$loaderHash","Windows6013=$($ids -contains 'VID_2DC8&PID_6013')","Windows310B=$($ids -contains 'VID_2DC8&PID_310B')","Time=$(Get-Date -Format o)","SecureBoot=$secure","Receiver=$ids","LogMode=$($old.StartsWith($block))","ActiveDriver=$(Test-Path $driver)","Staged=$(Test-Path $stage)")
    $report+="6.3 uses built-in input. See patriot63.log. Legacy external driver logs may be stale."
    if (Test-Path -LiteralPath "$b\gop63.log" -PathType Leaf){
        $report+=@(Get-Content -LiteralPath "$b\gop63.log" -Tail 350 | Where-Object {$_ -match 'output test|Stage [0-9]|End stage|Restored profile|User observation|Explicit output|advertised clone|No advertised|Test Start|Matching firmware|Pattern=|Recovered graphics|User (saw|did)|Skipped:|Advertised pair|VFCT|ATOM port'} | Select-Object -Last 25)
    }
    if (Test-Path -LiteralPath "$b\gop63.log" -PathType Leaf){
        Write-Host 'Ostatnie testy ekranu w gop63.log'
        Get-Content -LiteralPath "$b\gop63.log" | Where-Object {$_ -match 'output test|End stage|Restored profile|User observation|No advertised|Pattern='} | Select-Object -Last 12 | ForEach-Object {Write-Host $_}
    }
    $report+="DriverProfile=$(Get-PatriotProfile $driver)"; $report+="Selected=$selected"
    foreach($efi in "$b\bootx64.efi","$b\grubx64.efi",$driver,$stage){
        if (Test-Path $efi -PathType Leaf){$report+="$efi SHA256=$((Get-FileHash $efi).Hash)"}
    }
    $logs=@()
    foreach($file in "$b\gop63.log","$b\patriot63.cfg","$b\patriot63.log","$b\refind.log","$b\refind.log-old"){
        if(Test-Path $file -PathType Leaf){$logs+=Get-Item $file -Force}
    }
    if (Test-Path "$root\EFI\Xbox360"){
        $logs+=@(Get-ChildItem "$root\EFI\Xbox360" -File -Force | Where-Object {$_.Name -match '^driver_\d{8}\.log$'} | Sort-Object LastWriteTime -Descending | Select-Object -First 4)
    }
    foreach($item in $logs){
        $report+="$($item.Name) $($item.Length) bytes $($item.LastWriteTime.ToString('o'))"
        if ($item.Length -le 16MB){Copy-Item -LiteralPath $item.FullName -Destination $folder}
        else {$report+='Skipped >16MB'}
    }
    $latest=$logs | Where-Object Name -like 'driver_*.log' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if ($latest -and $latest.Length -le 16MB){
        $lines=@(Get-Content -LiteralPath $latest.FullName -Tail 160)
        $report+="LatestDriverLog=$($latest.Name) (may be from an earlier boot)"
        $report+=@($lines | Select-Object -Last 8)
    }
    if (!$logs.Count){$report+='No UEFI logs found on Patriot'}
    $report | Set-Content "$folder\status.txt" -Encoding UTF8
    Compress-Archive -Path "$folder\*" -DestinationPath "$folder.zip"
    Write-Host "Raport: $folder.zip"
    Write-Host "Znalezione logi: $($logs.Count)"
    return
}
if (!$secure){throw 'Secure Boot nieaktywny'}
function Set-PatriotAutoProfile {
    $cfg=Join-Path $b 'patriot63.cfg'
    $source=Join-Path $PSScriptRoot 'GNU\Auto4K.cfg'
    [byte[]]$data=[IO.File]::ReadAllBytes($source)
    if ([BitConverter]::ToString($data) -ne '50-3C-06-00-01-01-01-01') {throw 'Uszkodzony profil Auto4K'}
    $exists=Test-Path -LiteralPath $cfg
    $base=$cfg
    if (!$exists) {$base=Join-Path $b 'patriot62.cfg'}
    if (Test-Path -LiteralPath $base -PathType Leaf) {
        if ((Get-Item -LiteralPath $base).Length -ne 8) {throw "Nieznany rozmiar $base"}
        [byte[]]$previous=[IO.File]::ReadAllBytes($base)
        if ($previous[0] -ne 80 -or $previous[1] -ne 60 -or $previous[3] -gt 5 -or $previous[4] -gt 1) {throw "Nieznany format $base"}
        $data[3]=$previous[3]
        if ($exists -and ([BitConverter]::ToString($data) -eq [BitConverter]::ToString($previous))) {
            Write-Host 'Profil Auto 4K juz aktywny.'
            return
        }
    }
    $id=[guid]::NewGuid().ToString()
    $tmp=Join-Path $b ("auto-"+$id+".tmp")
    $copy=Join-Path $dir54 ("settings-"+$id+".bak")
    [IO.File]::WriteAllBytes($tmp,$data)
    if ([BitConverter]::ToString([IO.File]::ReadAllBytes($tmp)) -ne [BitConverter]::ToString($data)) {throw 'Blad weryfikacji profilu'}
    if ($exists) {
        New-Item -ItemType Directory -Force -Path $dir54 | Out-Null
        [IO.File]::Move($cfg,$copy)
        Write-Host "Poprzednie ustawienia: $copy"
    }
    try {
        [IO.File]::Move($tmp,$cfg)
        if ([BitConverter]::ToString([IO.File]::ReadAllBytes($cfg)) -ne [BitConverter]::ToString($data)) {throw 'Blad zapisu profilu'}
    } catch {
        if ([IO.File]::Exists($cfg)) {[IO.File]::Move($cfg,($tmp+'.bad'))}
        if ($exists) {[IO.File]::Move($copy,$cfg)}
        throw
    }
    Write-Host 'Zapisano AUTO TAK | Monitor DP 2560x1080 | TV 3840x2160 | F6 Async + LED'
}

if ($a -in '14','15','16','17','18') {
    $dir64=Join-Path $root 'Patriot64'
    $src64=Join-Path $PSScriptRoot 'GNU\GNU64.efi'
    $staged64=Join-Path $dir64 'GNU64.efi'
    $saved63=Join-Path $dir64 'GNU63.bak'
    $target=Join-Path $b 'grubx64.efi'
    $hash62='D62EF372F13407B05CD085E5C089F107C3C1B5D6F6ABF3FE6BA47EF58883E7D6'
    $hash63='4AF35352D239706FD791BD3AE0C6E33773F15CFD4AAED50E8DD38A866EC64AAE'
    $hash64='7E296A3A9246C2F3C07B758E071DC08F6F6A9E125428E695E156C6464BBAB0E4'

    function Test64Hash($path,$hash) {
        return ((Test-Path -LiteralPath $path -PathType Leaf) -and ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -eq $hash))
    }
    function Copy64Checked($from,$to,$hash) {
        if (!(Test64Hash $from $hash)) {throw "Nieprawidlowa suma zrodla: $from"}
        if (!(Test-Path -LiteralPath $to -PathType Leaf)) {Copy-Item -LiteralPath $from -Destination $to}
        if (!(Test64Hash $to $hash)) {throw "Nieprawidlowa kopia: $to"}
    }
    function Replace64Loader($from,$expected,$label) {
        if (!(Test64Hash $from $expected)) {throw "Nieprawidlowy obraz do aktywacji: $from"}
        $tmp=Join-Path $b ("loader64-"+[guid]::NewGuid()+".tmp")
        $prev=Join-Path $dir64 ("previous-"+[guid]::NewGuid()+".bak")
        Copy-Item -LiteralPath $from -Destination $tmp
        if (!(Test64Hash $tmp $expected)) {Remove-Item -LiteralPath $tmp -Force; throw 'Blad kopii tymczasowej EFI'}
        if (!(Test-Path -LiteralPath $target -PathType Leaf)) {throw 'Brak aktywnego loadera'}
        $activeHash=(Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
        if ($activeHash -notin $hash62,$hash63,$hash64) {Remove-Item -LiteralPath $tmp -Force; throw 'Aktywny loader zmienil sie. Przerwano.'}
        Move-Item -LiteralPath $target -Destination $prev
        try {
            Move-Item -LiteralPath $tmp -Destination $target
            if (!(Test64Hash $target $expected)) {throw 'Blad weryfikacji aktywnego loadera'}
        } catch {
            if (Test-Path -LiteralPath $target) {Move-Item -LiteralPath $target -Destination ($tmp+'.bad')}
            if (Test-Path -LiteralPath $prev) {Move-Item -LiteralPath $prev -Destination $target}
            throw
        }
        Write-Host "Aktywny loader: $label. Poprzedni obraz: $prev"
    }

    if (!(Test64Hash (Join-Path $b 'bootx64.efi') 'E103C5D02657879F141B086ED703584D28BB9E2721B423333BE085EE1B4D397B')) {
        throw 'Nieznany shim bootx64.efi. Bez zmian.'
    }
    $is62=Test64Hash $target $hash62
    $is63=Test64Hash $target $hash63
    $is64=Test64Hash $target $hash64
    if (!$is62 -and !$is63 -and !$is64) {throw 'Nieznany grubx64.efi. Bez zmian.'}

    if ($a -eq '18') {
        if ($is62) {
            $backupDirectory=Join-Path $root 'Patriot63'
            $backupFile=Join-Path $backupDirectory 'GNU62.bak'
            $backupHash=$hash62
            $backupLabel='GNU-EFI 6.2'
        } elseif ($is63) {
            $backupDirectory=$dir64
            $backupFile=$saved63
            $backupHash=$hash63
            $backupLabel='GNU-EFI 6.3'
        } elseif ($is64) {
            $backupDirectory=$dir64
            $backupFile=Join-Path $dir64 'GNU64.active.bak'
            $backupHash=$hash64
            $backupLabel='GNU-EFI 6.4'
        } else {
            throw 'Nie mozna wykonac kopii nieznanego loadera.'
        }
        if ((Read-Host "Utworzyc osobna kopie $backupLabel oraz refind.conf. Wpisz TAK") -cne 'TAK') {return}
        New-Item -ItemType Directory -Force -Path $backupDirectory | Out-Null
        Copy64Checked $target $backupFile $backupHash
        $menuCopy=Join-Path $backupDirectory ("refind-"+[guid]::NewGuid()+".conf.bak")
        Copy-Item -LiteralPath $conf -Destination $menuCopy
        if ((Get-FileHash -LiteralPath $menuCopy -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $conf -Algorithm SHA256).Hash) {
            Remove-Item -LiteralPath $menuCopy -Force -ErrorAction SilentlyContinue
            throw 'Nie udalo sie zweryfikowac kopii refind.conf.'
        }
        Write-Host "Kopia loadera: $backupFile"
        Write-Host "Kopia konfiguracji: $menuCopy"
        Write-Host 'Kopia zakonczona. Nie skopiowano ani nie utworzono nowego obrazu EFI.'
        return
    }

    if ($a -eq '14') {
        if (!$secure) {throw 'Secure Boot musi pozostac wlaczony.'}
        if (!$is63) {throw 'Przygotowanie 6.4 wymaga aktywnego Patriot 6.3. Z 6.2 najpierw wykonaj K, U, zatwierdz GNU63.efi w MOK i uruchom V.'}
        if (!(Test64Hash $src64 $hash64)) {throw 'Brak poprawnego GNU64.efi w pakiecie 6.4.'}
        if ((Get-Volume -DriveLetter ($root.Substring(0,1))).SizeRemaining -lt 4MB) {throw 'Zwolnij przynajmniej 4 MB na Patriocie.'}
        if (!(Select-String -LiteralPath $conf -SimpleMatch '# Patriot41')) {throw 'Nie rozpoznano menu Patriot.'}
        if (!(Select-String -LiteralPath $conf -Pattern '^\s*menuentry\s+"Ustawienia"\s*\{')) {throw 'Brak wpisu Ustawienia.'}
        if ((Read-Host "Skopiowac osobno GNU64.efi z pakietu na $root i zachowac aktywne 6.3. Wpisz TAK") -cne 'TAK') {return}
        New-Item -ItemType Directory -Force -Path $dir64 | Out-Null
        Copy64Checked $src64 $staged64 $hash64
        Write-Host "Utworzono plik: $staged64"
        Write-Host "SHA-256 GNU64.efi: $hash64"
        Write-Host 'Operacja zakonczyla sie bez wykonywania kopii loadera. Do tego sluzy osobna opcja K.'
        Write-Host 'Nadal aktywny jest Patriot 6.3. Po przygotowaniu K + P uruchom MOK dla Patriot64\GNU64.efi, a potem G.'
        return
    }
    if ($a -eq '15') {
        if (!$secure) {throw 'Secure Boot musi pozostac wlaczony.'}
        if (!$is63) {throw 'Aktywacja wymaga, aby nadal aktywny byl Patriot 6.3.'}
        if (!(Test64Hash $saved63 $hash63)) {throw 'Brak zweryfikowanej kopii GNU63.bak. Najpierw wykonaj K.'}
        if (!(Test64Hash $staged64 $hash64)) {throw 'Brak zweryfikowanego Patriot64\GNU64.efi. Najpierw wykonaj P.'}
        if (Test-Path -LiteralPath $driver) {throw 'Zewnetrzny sterownik pada nadal jest aktywny. Uzyj opcji 4.'}
        if ((Read-Host 'Jesli w MokManager zatwierdziles hash dokladnie Patriot64\GNU64.efi, wpisz MOK') -cne 'MOK') {return}
        Replace64Loader $staged64 $hash64 'Patriot 6.4'
        Write-Host 'Patriot 6.4 aktywny. F8=monitor, F11=TV. F12=proba wspolnego GOP.'
        Write-Host 'Ustawienia patriot63.cfg zostaly zachowane.'
        return
    }

    if ($a -eq '16') {
        if (!$is64) {throw 'Powrot do 6.3 wymaga aktywnego Patriot 6.4.'}
        if (!(Test64Hash $saved63 $hash63)) {throw 'Brak poprawnej kopii Patriot64\GNU63.bak.'}
        if ((Read-Host 'Przywroc zweryfikowany Patriot 6.3. Wpisz TAK') -cne 'TAK') {return}
        Replace64Loader $saved63 $hash63 'Patriot 6.3 (rollback)'
        Write-Host 'Przywrocono Patriot 6.3. Ustawienia i MOK pozostaja zachowane.'
        return
    }

    if ($a -eq '17') {
        if ($is62) {
            Write-Host 'Patriot 6.2 jest juz aktywny. Nie wykonano zadnych zmian.'
            return
        }
        if (!$is63 -and !$is64) {throw 'Powrot do 6.2 jest dostepny tylko z 6.3 lub 6.4.'}
        $saved62=Join-Path $root 'Patriot63\GNU62.bak'
        $bundled62=Join-Path $PSScriptRoot 'GNU\GNU62.efi'
        if (Test64Hash $saved62 $hash62) {$restore62=$saved62}
        elseif (Test64Hash $bundled62 $hash62) {$restore62=$bundled62}
        else {throw 'Brak zweryfikowanego obrazu GNU62.efi.'}
        if ((Read-Host 'Przywroc Patriot 6.2. Wpisz TAK') -cne 'TAK') {return}
        New-Item -ItemType Directory -Force -Path $dir64 | Out-Null
        Replace64Loader $restore62 $hash62 'Patriot 6.2 (rollback)'
        Write-Host 'Przywrocono Patriot 6.2. MOK dla 6.3/6.4 nie zostal usuniety.'
        return
    }
}

if ($a -in '1','11','12','13') {
    $dir54=Join-Path $root 'Patriot63'
    $saved=Join-Path $dir54 'GNU62.bak'
    $gnu=Join-Path $dir54 'GNU63.efi'
    $src=Join-Path $PSScriptRoot 'GNU/GNU63.efi'
    $target=Join-Path $b 'grubx64.efi'
    $oldHash='D62EF372F13407B05CD085E5C089F107C3C1B5D6F6ABF3FE6BA47EF58883E7D6'
    $gnuHash='4AF35352D239706FD791BD3AE0C6E33773F15CFD4AAED50E8DD38A866EC64AAE'
    $new64Hash='7E296A3A9246C2F3C07B758E071DC08F6F6A9E125428E695E156C6464BBAB0E4'
    function Test54Hash($path,$hash) {
        return ((Test-Path -LiteralPath $path -PathType Leaf) -and ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -eq $hash))
    }
    function Copy54Checked($from,$to,$hash) {
        if (!(Test54Hash $from $hash)){throw "Blad SHA256 zrodla $from"}
        if (!(Test-Path -LiteralPath $to)){Copy-Item -LiteralPath $from -Destination $to}
        if (!(Test54Hash $to $hash)){throw "Blad lub konflikt kopii $to"}
    }
    if (!(Test54Hash (Join-Path $b 'bootx64.efi') 'E103C5D02657879F141B086ED703584D28BB9E2721B423333BE085EE1B4D397B')){throw 'Inny shim niz w raporcie. Przerwano.'}
    $isOld=Test54Hash $target $oldHash
    $isGnu=Test54Hash $target $gnuHash
    $is64=Test54Hash $target $new64Hash
    if ((Test-Path $target) -and !$isOld -and !$isGnu -and !$is64){throw 'Nieznany grubx64.efi. Bez zmian. Wymagany jest zweryfikowany Patriot 6.2, 6.3 lub 6.4.'}
    if ($a -eq '1'){
        if (!$isGnu -and !$is64){throw 'Opcja 1 wymaga aktywnej wersji 6.3 lub 6.4.'}
        if (Test-Path $driver){throw 'Najpierw wylacz zewnetrzny sterownik opcja 4'}
        if ((Read-Host "Patriot $root ustaw AUTO, DP 2560x1080, TV 4K i F6. Wpisz TAK") -cne 'TAK'){return}
        Set-PatriotAutoProfile
        return
    }
    if ($a -eq '11'){
        if ((Get-Volume -DriveLetter ($root.Substring(0,1))).SizeRemaining -lt 4MB){throw 'Zwolnij przynajmniej 4 MB na Patriocie'}
        if (!$isOld -or !(Test54Hash $src $gnuHash)){throw 'Wymagany znany GNU62 i prawidlowy GNU63.efi'}
        if (!(Select-String -LiteralPath $conf -SimpleMatch '# Patriot41')){throw 'Oczekiwano menu Patriot 4.1+'}
        if (!(Select-String -LiteralPath $conf -Pattern '^\s*menuentry\s+"Ustawienia"\s*\{')){throw 'Brak wpisu Ustawienia w refind.conf'}
        if ((Read-Host "Skopiowac osobno GNU63.efi z pakietu na $root. Kopia GNU62 jest osobna opcja K. Wpisz TAK") -cne 'TAK'){return}
        New-Item -ItemType Directory -Force -Path $dir54 | Out-Null
        Copy54Checked $src $gnu $gnuHash
        Write-Host "Utworzono plik: $gnu"
        Write-Host "SHA256 calego pliku GNU63.efi: $gnuHash"
        Write-Host 'Nie wykonano kopii loadera ani nie zmieniono aktywnego grubx64.efi.'
        Write-Host 'Przed aktywacja wykonaj K, wylacz zewnetrzny sterownik opcja 4 i zatwierdz GNU63.efi w MOK.'
        return
    }
    if (!(Test54Hash $saved $oldHash)){
        if ($a -ne '13'){throw 'Brak poprawnej kopii GNU62. Najpierw wykonaj osobna kopie opcja K.'}
        $saved=Join-Path $PSScriptRoot 'GNU\GNU62.efi'
        if (!(Test54Hash $saved $oldHash)){throw 'Brak prawidlowej kopii 6.2 na USB i w pakiecie'}
        Write-Host 'Uzyje oryginalnego GNU62.efi z pakietu po kontroli SHA256.'
    }
    if ($a -eq '12'){
        if (!$isOld -or !(Test54Hash $gnu $gnuHash)){throw 'Najpierw wykonaj U i sprawdz aktywny loader'}
        if (Test-Path $driver){throw 'Najpierw wylacz pad opcja 4'}
        if ((Read-Host 'Aktywacja z AUTO, DP 2560x1080, TV 4K i F6. Tylko po zatwierdzeniu Patriot63/GNU63.efi w MokManager wpisz MOK') -cne 'MOK'){return}
        Set-PatriotAutoProfile
        $from=$gnu
        $expected=$gnuHash
    } else {
        if ((Read-Host 'Przywroc GNU62 bez zewnetrznego sterownika. Wpisz TAK') -cne 'TAK'){return}
        DisablePatriotPad
        if ($isOld){Write-Host 'GNU62 aktywny, pad wbudowany';return}
        New-Item -ItemType Directory -Force -Path $dir54 | Out-Null
        $from=$saved
        $expected=$oldHash
    }
    $tmp=Join-Path $b ("loader-"+[guid]::NewGuid()+".tmp")
    Copy54Checked $from $tmp $expected
    $prev=Join-Path $dir54 ("previous-"+[guid]::NewGuid()+".bak")
    if(Test-Path $target){
        if (!(Test54Hash $target $oldHash) -and !(Test54Hash $target $gnuHash)){throw 'Plik docelowy zmienil sie. Przerwano.'}
        Move-Item -LiteralPath $target -Destination $prev
    }
    try {
        Move-Item -LiteralPath $tmp -Destination $target
        if (!(Test54Hash $target $expected)){throw 'Blad kontroli loadera'}
    } catch {
        if (Test-Path $prev){
            if (Test-Path $target){Move-Item -LiteralPath $target -Destination ($tmp+'.bad')}
            Move-Item -LiteralPath $prev -Destination $target
        }
        throw
    }
    if ($a -eq '12'){Write-Host 'GNU-EFI 6.3 aktywny. F9 > Testy > 4 > K: DP i HDMI po 15 s. F6 i lewy analog.'}
    else {Write-Host 'Przywrocono Patriot 6.2. Pad wbudowany.'}
    return
}

if ($a -eq '7'){
    $old=Get-Content -LiteralPath $conf -Raw
    if ($old -notmatch '(?m)^# Patriot41\r?$' -or $old -match '[^\x00-\x7f]' -or $old -match '(?im)^[ \t]*include\b'){throw 'Oczekiwano menu Patriot 4.1'}
    $pattern='(?im)^[ \t]*timeout[ \t]+(-?\d+)[ \t]*(?:#[^\r\n]*)?(?=\r?$)'
    $hits=[regex]::Matches($old,$pattern)
    if ($hits.Count -ne 1){throw 'Brak jednoznacznego timeout'}
    $num=$hits[0].Groups[1]
    Write-Host "Obecny czas: $($num.Value) s"
    $sec=Read-Host 'Wpisz czas w sekundach (5, 10, 20, 30, 60) lub Enter aby anulowac'
    if ($sec -eq ''){return}
    if ($sec -notin '5','10','20','30','60'){throw 'Dozwolone: 5, 10, 20, 30, 60'}
    if ($num.Value -eq $sec){Write-Host 'Bez zmian'; return}
    $new=$old.Remove($num.Index,$num.Length).Insert($num.Index,$sec)
    New-Item -ItemType Directory -Force -Path $bak | Out-Null
    $id=[guid]::NewGuid().ToString()
    Copy-Item $conf "$bak\$id.conf"
    if ((Get-Content "$bak\$id.conf" -Raw) -cne $old){throw 'Blad kopii'}
    Set-Content "$bak\$id.sha256" (Get-FileHash "$bak\$id.conf").Hash -Encoding ASCII
    Set-Content "$bak\last.txt" $id -Encoding ASCII
    try {
        [IO.File]::WriteAllText($conf,$new,[Text.Encoding]::ASCII)
        if ([IO.File]::ReadAllText($conf) -cne $new){throw 'Blad zapisu'}
    } catch {Copy-Item "$bak\$id.conf" $conf -Force; throw}
    Write-Host "Zapisano $sec s. Zmiana od kolejnego uruchomienia Patriota."
    return
}
if ($a -eq '4'){DisablePatriotPad; Write-Host 'Sterownik zewnetrzny wylaczony. Obsluga pada jest wbudowana w Patriot 6.4.'; return}
throw 'Ta opcja jest niedostepna w aktualizacji 6.3'
