[Setup]
; 🚀 BUM! UYGULAMA KİMLİĞİ VE YAYINCI BİLGİLERİ
AppId={{TAKANOSU-ELITE-SIBER-ZIRH-V1}
AppName=The Takanosu Elite
AppVersion=1.3.0
AppPublisher=TheTakanosu
AppPublisherURL=https://github.com/TheTakanosu/GoodbyeDPI-Turkey-Fixed-Edition
AppSupportURL=https://github.com/TheTakanosu/GoodbyeDPI-Turkey-Fixed-Edition
AppUpdatesURL=https://github.com/TheTakanosu/GoodbyeDPI-Turkey-Fixed-Edition
; Revo ve Denetim Masasında dümdüz ve temiz görünmesi için zırh:
UninstallDisplayName=The Takanosu Elite
DirExistsWarning=no
; Kurulum klasörü seçilemez (güvenlik): yol kodda doğrulanır, bkz. CheckInstallDir
DisableDirPage=yes

; Varsayılan Kurulum Yeri (Program Files dizini)
DefaultDirName={commonpf64}\TheTakanosu Elite
DisableProgramGroupPage=yes
DefaultGroupName=The Takanosu Elite

; Kurulum dosyası deponun cikti\ klasörüne çıkar (git'te yok sayılır)
OutputDir={#SourcePath}..\cikti
; 🚀 Sürüm ismi v1.3.0 Setup olarak güncellendi! (Uygulama içi güncelleyici "TheTakanosu_Elite...._Setup.exe" adını arar)
OutputBaseFilename=TheTakanosu_Elite_v1.3.0_Setup

; 🎨 GÖRSEL TASARIM AYARLARI
SetupIconFile={#SourcePath}..\x64\Release\assets\icon.ico
UninstallDisplayIcon={app}\TheTakanosu_Elite.exe
WizardStyle=modern

; 🚀 YÖNETİCİ İZNİ ZORUNLULUĞU (Çok Önemli!)
PrivilegesRequired=admin
; Uygulama 64 bit: 64 bit Windows'ta Program Files'a (x86 degil) kurulur. 32 bit Windows ArchitecturesAllowed ile zaten reddedilir ({commonpf64} orada gecersiz olurdu).
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2
SolidCompression=yes

[Languages]
Name: "turkish"; MessagesFile: "compiler:Languages\Turkish.isl"

[Messages]
turkish.WelcomeLabel1=The Takanosu Elite Kurulum Sihirbazına Hoş Geldiniz!
turkish.WelcomeLabel2=Bu sihirbaz, bilgisayarınıza özgür ve sansürsüz internetin anahtarını (The Takanosu Elite v1.3.0) kuracaktır.%n%nDevam etmeden önce lütfen diğer tüm uygulamaları kapatın. Kuruluma hazır olduğunuzda 'İleri' butonuna basın!
turkish.WizardReady=The Takanosu Elite Kuruluma Hazır!
turkish.ReadyLabel2=Elite motorunu (GoodbyeDPI + Zapret), güncel kara listeyi ve gerekli tüm ağ protokollerini yüklemek için 'Kur' butonuna basın.
turkish.FinishedHeadingLabel=The Takanosu Elite Başarıyla Kuruldu!
turkish.FinishedLabelNoIcons=DPI engelleri parçalandı, sansür duvarı delindi! Özgür internetin tadını çıkarın.

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[InstallDelete]
; v1.1.0'ın çalışırken ürettiği geçici .bat ve log dosyalarını temizle (artık kullanılmıyorlar)
Type: files; Name: "{app}\*.bat"
Type: files; Name: "{app}\takanosu_logs.txt"
Type: filesandordirs; Name: "{app}\update_cache"

; VC++ çalışma zamanı APP-LOCAL dağıtılır ({app} içinde, exe'nin yanında): kurulu exe "MSVCP140.dll bulunamadı" ile hiç açılmıyordu (temiz Windows'ta
; VC++ Redistributable yok) ve kaldırmadaki --tunnel-cleanup/--restore-dns bu yüzden sessizce zaman aşımına düşüyordu. DLL'ler derlemeden önce
; VS'nin VC\Redist\MSVC\<sürüm>\x64\Microsoft.VC*.CRT klasöründen x64\Release'e kopyalanır (docs\gelistirme.md); yoksa paket derlenmez.
#if !FileExists(SourcePath + "..\x64\Release\vcruntime140.dll") || !FileExists(SourcePath + "..\x64\Release\vcruntime140_1.dll") || !FileExists(SourcePath + "..\x64\Release\msvcp140.dll") || !FileExists(SourcePath + "..\x64\Release\msvcp140_1.dll") || !FileExists(SourcePath + "..\x64\Release\msvcp140_2.dll")
  #error VC++ calisma zamani DLL'leri x64\Release altinda yok. VC\Redist\MSVC\<surum>\x64\Microsoft.VC*.CRT\*.dll dosyalarini x64\Release altina kopyalayin (docs\gelistirme.md).
#endif

[Files]
; Ana derlenmiş motor paketleniyor
Source: "{#SourcePath}..\x64\Release\TheTakanosu_Elite.exe"; DestDir: "{app}"; Flags: ignoreversion
; Bütün DLL'ler, assets, goodbyedpi, zapret ve blacklist dahil ediliyor; geçici dosyalar dışlanıyor
Source: "{#SourcePath}..\x64\Release\*"; Excludes: "TheTakanosu_Elite.exe,vc_redist.x64.exe,*.bat,takanosu_logs.txt,startup_task.xml,update_cache,dns_backup.json,selftest_report.txt,ozel-liste.txt,eski-liste.txt,baglanti.conf,baglanti.vless,tunnel\cache.db,tunnel\config.json,config.json,motor-liste.txt,motor-ozel-liste.txt"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

; NOT: Başlangıçta çalıştırma artık uygulamanın kendisi tarafından Görev Zamanlayıcı ile ayarlanıyor.
; (Yönetici yetkisi isteyen programları Windows "Run" kaydından açılışta sessizce engelliyordu.)

[Icons]
; Masaüstü ve Başlat Menüsü Kısayolları
Name: "{autoprograms}\The Takanosu Elite"; Filename: "{app}\TheTakanosu_Elite.exe"
Name: "{autodesktop}\The Takanosu Elite"; Filename: "{app}\TheTakanosu_Elite.exe"; Tasks: desktopicon

[Run]
; Kurulum bittikten sonra otomatik çalıştırma tikinin admin yetkisini tetiklemesi için shellexec modu active!
Filename: "{app}\TheTakanosu_Elite.exe"; Description: "{cm:LaunchProgram,The Takanosu Elite}"; Flags: nowait postinstall skipifsilent shellexec
Filename: "https://github.com/TheTakanosu/GoodbyeDPI-Turkey-Fixed-Edition/discussions/2"; Description: "Projeyi GitHub'da Ziyaret Et ve Destekle!"; Flags: shellexec runasoriginaluser postinstall unchecked

[UninstallRun]
; 1. AÇIK OLAN BÜTÜN EXE'LERİ ACIMADAN ÖLDÜR
Filename: "{sys}\taskkill.exe"; Parameters: "/F /IM TheTakanosu_Elite.exe"; Flags: runhidden; RunOnceId: "KillApp"
Filename: "{sys}\taskkill.exe"; Parameters: "/F /IM goodbyedpi.exe"; Flags: runhidden; RunOnceId: "KillGdpi"
Filename: "{sys}\taskkill.exe"; Parameters: "/F /IM winws.exe"; Flags: runhidden; RunOnceId: "KillWinws"
; sing-box kapatma, --restore-dns ve --tunnel-cleanup artik [Code] icindeki CurUninstallStepChanged'de calisir:
; uygulama exe'si kaldirici sessizken gizli bir hata/guvenlik kutusunda takilirsa waituntilterminated sonsuza dek beklerdi;
; [Code] tarafi zaman asimli bekler (RunAppBounded). sing-box komutundaki yol da orada tek tirnaktan kacirilir.

; 2. BAŞLANGIÇ GÖREVİNİ SİL
Filename: "{sys}\schtasks.exe"; Parameters: "/Delete /TN ""TheTakanosu Elite"" /F"; Flags: runhidden; RunOnceId: "DelTask"

; 3. ESKİ SÜRÜM SERVİSLERİNİ VE ÇEKİRDEK SÜRÜCÜLERİNİ DURDUR / SİL (WinDivert zırhı aktif)
Filename: "{sys}\sc.exe"; Parameters: "stop ""GoodbyeDPI_Elite"""; Flags: runhidden; RunOnceId: "StopSvc"
Filename: "{sys}\sc.exe"; Parameters: "delete ""GoodbyeDPI_Elite"""; Flags: runhidden; RunOnceId: "DelSvc"
Filename: "{sys}\sc.exe"; Parameters: "stop ""WinDivert"""; Flags: runhidden; RunOnceId: "StopWd"
Filename: "{sys}\sc.exe"; Parameters: "delete ""WinDivert"""; Flags: runhidden; RunOnceId: "DelWd"
Filename: "{sys}\sc.exe"; Parameters: "stop ""WinDivert1.4"""; Flags: runhidden; RunOnceId: "StopWd14"
Filename: "{sys}\sc.exe"; Parameters: "delete ""WinDivert1.4"""; Flags: runhidden; RunOnceId: "DelWd14"

; 4. ⏱️ Windows'un sys dosyasını kilitten kurtarması için kısa bekleme
Filename: "{sys}\cmd.exe"; Parameters: "/c ping 127.0.0.1 -n 3 > nul"; Flags: runhidden waituntilterminated; RunOnceId: "Wait"

; 5. 🚀 ELVEDA VE ANKET EKRANI
; explorer.exe üzerinden açıyoruz: böylece tarayıcı kaldırıcının YÖNETİCİ yetkisini devralmadan, normal kullanıcı olarak açılır.
; Yalnız elle (etkileşimli) kaldırmada açılır: /SILENT ve /VERYSILENT kaldırmada (ör. yeni sürüme geçiş, betikli dağıtım) açılmaz.
; [UninstallRun] Check fonksiyonları KURULUM sırasında değerlendirilir (UninstallSilent orada çağrılamaz: "Expression error"),
; bu yüzden anket [Code] içinde CurUninstallStepChanged(usPostUninstall) adımında açılır.

[Code]
// Kaldırma anketi (upstream): yalnız sessiz olmayan kaldırmada, kaldırma bittikten sonra (usPostUninstall) açılır.
// explorer.exe üzerinden: tarayıcı kaldırıcının yönetici yetkisini devralmadan normal kullanıcı olarak açılır.
const
  SurveyUrl = 'https://docs.google.com/forms/d/e/1FAIpQLScS714WWFmrRAKRmIJE3yYDJ_TL_HskwTnUhOi43LJ_TTFgig/viewform?usp=dialog';

// Zaman damgalı günlük satırı (kurulum/kaldırma günlüğünde adımların süresi görünsün)
procedure LogT(const Msg: String);
begin
  Log(GetDateTimeString('hh:nn:ss', '-', ':') + ' ' + Msg);
end;

// PowerShell tek tırnaklı dizge içine konacak metni kaçırır. PowerShell yalnız ASCII ' değil, U+2018..U+201B
// tırnaklarını da tek tırnak sayar; dördü de ikilenir.
function PsQuote(const S: String): String;
begin
  Result := S;
  StringChangeEx(Result, '''', '''''', True);
  StringChangeEx(Result, #$2018, #$2018#$2018, True);
  StringChangeEx(Result, #$2019, #$2019#$2019, True);
  StringChangeEx(Result, #$201A, #$201A#$201A, True);
  StringChangeEx(Result, #$201B, #$201B#$201B, True);
end;

// Yalnız {app}\tunnel altındaki sing-box'ı kapatır (başka istemcilerin sing-box'ı kapanmasın)
procedure KillOwnSingBox();
var
  ResultCode: Integer;
  TunnelDir: String;
begin
  TunnelDir := PsQuote(ExpandConstant('{app}\tunnel\'));
  Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
    '-NoProfile -NonInteractive -Command "Get-Process sing-box -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith(''' + TunnelDir + ''', ''OrdinalIgnoreCase'') } | Stop-Process -Force"',
    '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
end;

// Etiketli ("TheTakanosu Elite Tunel") NRPT kurallarını silen sabit PowerShell argümanları (kaldırma yedeği ve eski x86 göç yedeği ortak kullanır).
function NrptCleanupArgs(): String;
begin
  // Clear-DnsClientCache finally içinde: bir kural silinemese bile (catch, çıkış kodu 1) önbellek yine temizlenir
  Result := '-NoProfile -NonInteractive -Command "$ErrorActionPreference=''Stop''; $rc=0; try { Get-DnsClientNrptRule | Where-Object { $_.Comment -eq ''TheTakanosu Elite Tunel'' } | ForEach-Object { Remove-DnsClientNrptRule -Name $_.Name -Force } } catch { $rc=1 } finally { Clear-DnsClientCache -ErrorAction SilentlyContinue }; exit $rc"';
end;

// Uygulama exe'sini bir komut moduyla (--tunnel-cleanup / --restore-dns) çalıştırır ve en çok TimeoutMs bekler.
// PowerShell sarmalayıcı yok (soğuk PowerShell başlatması yavaş): uygulama başlarken PID'ini --pid-file'a, işi bitirince çıkış kodunu
// --done-file'a (geçici dosyaya yazıp yeniden adlandırarak, yani atomik) yazar; burada done-file beklenir. Boş içerik "henüz bitmedi" sayılır.
// Süre dolarsa YALNIZ bu çağrının süreci (PID biliniyorsa taskkill /T /PID, bilinmiyorsa {app} yolundaki exe) öldürülür:
// başka bir klasördeki aynı adlı exe'ye dokunulmaz. (usUninstall'ın başındaki ad bazlı taskkill bilerek farklı: kaldırılan uygulamanın
// çalışan her kopyası kapanmalı.) Dönüş: uygulamanın çıkış kodu; zaman aşımı/başlatma hatası 1 ya da -1.
function ReadDoneFile(const F: String; var Code: Integer): Boolean;
var
  S: AnsiString;
  T: String;
begin
  Result := False;
  if not FileExists(F) then Exit;
  if not LoadStringFromFile(F, S) then Exit;
  T := Trim(String(S));
  if T = '' then Exit;
  Code := StrToIntDef(T, 1);
  Result := True;
end;

// Gecici dosya (done/pid) {tmp} altinda DEGIL, {app} altinda tutulur: kok yalniz SYSTEM + Administrators yazabilir (Users yalniz okur),
// yani ayni kullanicinin yukseltilmemis bir sureci sonuc dosyasini taklit edemez ve PID dosyasiyla baska bir sureci oldurtemez.
// {tmp} ise Inno'nun korumali temp klasorudur; yukseltilmis uygulama exe'si oraya yazamiyor olabilir (kaldirmada 131 sn'lik zaman asimi).
function AppTempFile(const Kind: String; TimeoutMs: Integer): String;
begin
  Result := ExpandConstant('{app}\_unins_' + Kind + '_' + IntToStr(TimeoutMs) + '.txt');
end;

// Zaman asiminda neden sonuc gelmedigini loga yazar: dosyalar, exe, calisan kopya
procedure LogCliDiag(const DoneFile, PidFile, Exe: String);
var
  ResultCode: Integer;
  Lst: String;
  S: AnsiString;
begin
  LogT('tani: done=' + IntToStr(Ord(FileExists(DoneFile))) + ' done.tmp=' + IntToStr(Ord(FileExists(DoneFile + '.tmp'))) +
    ' pid=' + IntToStr(Ord(FileExists(PidFile))) + ' exe=' + IntToStr(Ord(FileExists(Exe))) + ' appdir=' + IntToStr(Ord(DirExists(ExtractFilePath(Exe)))));
  Lst := ExpandConstant('{app}\_unins_tasklist.txt');
  DeleteFile(Lst);
  if Exec(ExpandConstant('{cmd}'), '/c tasklist /FI "IMAGENAME eq TheTakanosu_Elite.exe" /FO CSV /NH > "' + Lst + '" 2>&1', '', SW_HIDE, ewWaitUntilTerminated, ResultCode) and
     LoadStringFromFile(Lst, S) then
    LogT('tani: tasklist=' + Trim(String(S)));
  DeleteFile(Lst);
end;

// Uygulama exe'sinin su an calisip calismadigini (TheTakanosu_Elite.exe adli herhangi bir kopya) tasklist ile bakar.
function AppRunning(): Boolean;
var
  ResultCode: Integer;
  Lst: String;
  S: AnsiString;
begin
  Result := True; // bilinemezse "calisiyor" say: erken pes etme
  Lst := ExpandConstant('{app}\_unins_tasklist.txt');
  DeleteFile(Lst);
  if Exec(ExpandConstant('{cmd}'), '/c tasklist /FI "IMAGENAME eq TheTakanosu_Elite.exe" /FO CSV /NH > "' + Lst + '" 2>&1', '', SW_HIDE, ewWaitUntilTerminated, ResultCode) and
     LoadStringFromFile(Lst, S) then
    Result := Pos('TheTakanosu_Elite.exe', String(S)) > 0;
  DeleteFile(Lst);
end;

function NowTicks(): Cardinal;
  external 'GetTickCount@kernel32.dll stdcall';

function RunAppBounded(const Arg: String; TimeoutMs: Integer): Integer;
var
  ResultCode, Waited, Pid, NextProbe: Integer;
  StartTick: Cardinal;
  DoneFile, PidFile, Exe: String;
  S: AnsiString;
  Done, Died: Boolean;
begin
  Result := -1;
  Died := False;
  Exe := ExpandConstant('{app}\TheTakanosu_Elite.exe');
  DoneFile := AppTempFile('done', TimeoutMs);
  PidFile := AppTempFile('pid', TimeoutMs);
  DeleteFile(DoneFile);
  DeleteFile(DoneFile + '.tmp');
  DeleteFile(PidFile);
  LogT('basliyor: ' + Arg + ' (sinir ' + IntToStr(TimeoutMs) + ' ms)');
  if not Exec(Exe, Arg + ' --done-file "' + DoneFile + '" --pid-file "' + PidFile + '"', '', SW_HIDE, ewNoWait, ResultCode) then
  begin
    LogT('baslatilamadi: ' + Arg + ', hata=' + IntToStr(ResultCode) + ' ' + SysErrorMessage(ResultCode));
    Exit;
  end;
  // Gecen sure GetTickCount ile olculur: dongu sayaci (200 ms x tur) tasklist cagrilarinin ve dosya okumalarinin suresini saymiyor, sinir uzuyordu.
  StartTick := NowTicks();
  Waited := 0;
  NextProbe := 6000;
  Done := ReadDoneFile(DoneFile, Result);
  while (Waited < TimeoutMs) and (not Done) and (not Died) do
  begin
    Sleep(200);
    Waited := Integer(NowTicks() - StartTick);
    Done := ReadDoneFile(DoneFile, Result);
    // ~3 sn'de bir: exe hic calismiyor ve sonuc da yoksa (acilista olmus, yuklenememis) zaman asimini bekleme.
    // 6 sn'den once bakilmaz (yeni surecin gorunmesi icin pay).
    if (not Done) and (Waited >= NextProbe) then
    begin
      NextProbe := Waited + 3000;
      if not AppRunning() then
      begin
        Done := ReadDoneFile(DoneFile, Result); // son bir kez: bitis ile kontrol arasinda yazilmis olabilir
        Died := not Done;
      end;
    end;
  end;
  if Done then
    LogT('bitti: ' + Arg + ', cikis=' + IntToStr(Result) + ', ~' + IntToStr(Waited) + ' ms')
  else
  begin
    Pid := 0;
    if FileExists(PidFile) and LoadStringFromFile(PidFile, S) then Pid := StrToIntDef(Trim(String(S)), 0);
    if Died then
      LogT('UYGULAMA SONUC YAZMADAN CIKTI: ' + Arg + ' (' + IntToStr(Waited) + ' ms), pid=' + IntToStr(Pid))
    else
      LogT('ZAMAN ASIMI: ' + Arg + ' (' + IntToStr(Waited) + ' ms), pid=' + IntToStr(Pid));
    LogCliDiag(DoneFile, PidFile, Exe);
    if Died then
    begin
      // surec yok: oldurulecek bir sey yok
    end
    else if Pid > 0 then
      Exec(ExpandConstant('{sys}\taskkill.exe'), '/T /F /PID ' + IntToStr(Pid), '', SW_HIDE, ewWaitUntilTerminated, ResultCode)
    else
      Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
        '-NoProfile -NonInteractive -Command "Get-Process TheTakanosu_Elite -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -eq ''' + PsQuote(Exe) + ''' } | Stop-Process -Force"',
        '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    Result := 1;
  end;
  DeleteFile(DoneFile);
  DeleteFile(DoneFile + '.tmp');
  DeleteFile(PidFile);
end;

// icacls'i çalıştırır; başlatılamazsa ya da çıkış kodu sıfırdan farklıysa RaiseException ile hata verir (HardenAcls yakalayıp telafi eder).
procedure RunIcaclsOrFail(const Args: String);
var
  ResultCode: Integer;
begin
  if (not Exec(ExpandConstant('{sys}\icacls.exe'), Args, '', SW_HIDE, ewWaitUntilTerminated, ResultCode)) or (ResultCode <> 0) then
  begin
    LogT('icacls basarisiz: ' + Args + ' kod=' + IntToStr(ResultCode));
    RaiseException('icacls hata kodu ' + IntToStr(ResultCode));
  end;
end;

// Bir klasörün DACL'ını TEK atomik çağrıyla değiştirir (korumalı: üst klasörden miras yok; SDDL'de adı geçmeyen açık ACE de silinir).
// icacls /grant:r yalnız adı geçen SID'lerin ACE'lerini değiştirir, kökte önceden konmuş yabancı bir açık ACE'yi bırakırdı.
// SY = SYSTEM, BA = Administrators, BU = Users (0x1200a9 = okuma + çalıştırma). Yalnız DACL yazılır (sahip/grup değişmez).
procedure SetDaclOrFail(const Dir, Sddl: String);
var
  ResultCode: Integer;
begin
  if (not Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
        '-NoProfile -NonInteractive -Command "try { $s = New-Object System.Security.AccessControl.DirectorySecurity; ' +
        '$s.SetSecurityDescriptorSddlForm(''' + Sddl + '''); Set-Acl -LiteralPath ''' + PsQuote(Dir) + ''' -AclObject $s -ErrorAction Stop; exit 0 } catch { Write-Error $_; exit 1 }"',
        '', SW_HIDE, ewWaitUntilTerminated, ResultCode)) or (ResultCode <> 0) then
  begin
    LogT('DACL yazilamadi: ' + Dir + ' kod=' + IntToStr(ResultCode));
    RaiseException('DACL hata kodu ' + IntToStr(ResultCode));
  end;
end;

procedure ProtectRoot(WithUsers: Boolean);
begin
  if WithUsers then SetDaclOrFail(ExpandConstant('{app}'), 'D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;0x1200a9;;;BU)')
  else SetDaclOrFail(ExpandConstant('{app}'), 'D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)');
end;

procedure ProtectTunnel();
begin
  SetDaclOrFail(ExpandConstant('{app}\tunnel'), 'D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)');
end;

// Dir altındaki üst düzey girdilerin her birinde (SkipName hariç; '.' ve '..' ASLA: yoksa reset üst klasörlere yayılırdı) açık ACE'leri siler
// ve mirasa döndürür (/T alt ağaç, /L bağlantıyı değil kendisini). SkipName boşsa hiçbiri atlanmaz.
procedure ResetChildren(const Dir, SkipName: String);
var
  FR: TFindRec;
begin
  if not FindFirst(Dir + '\*', FR) then Exit;
  try
    repeat
      if (FR.Name <> '.') and (FR.Name <> '..') and ((SkipName = '') or (CompareText(FR.Name, SkipName) <> 0)) then
        RunIcaclsOrFail('"' + Dir + '\' + FR.Name + '" /reset /T /C /Q /L');
    until not FindNext(FR);
  finally
    FindClose(FR);
  end;
end;

// Erişim izinleri (SID ile, dilden bağımsız). {app}: SYSTEM + Administrators tam, Users okuma+çalıştırma.
// {app}\tunnel: yalnız SYSTEM + Administrators (config.json / baglanti.conf özel anahtar içerir). Uygulama yönetici olarak
// çalıştığı için tunnel klasörüne yazmaya devam eder. Sıra önemli: tunnel hiçbir an Users'a okunur hale gelmez.
//  1) tunnel atomik SDDL (yalnız SY+BA, korumalı), 2) kök atomik SDDL, ÖNCE Users OLMADAN, 3) sahip Administrators (/T),
//  4) tunnel HARİÇ kökün üst düzey girdilerinde açık ACE temizliği (tunnel'a hiç dokunulmaz), 5) tunnel'ın çocuklarında temizlik
//  (tunnel korumalı olduğu için çocuklar yalnız SY+BA miras alır) ve tunnel DACL'ı yeniden, 6) EN SON köke Users RX eklenir.
// İki kez çağrılır: ssInstall'da kopyalamadan önce ve ssPostInstall'da. Kısmi hatada tunnel koruması yeniden denenir, sonra kurulum durur.
procedure HardenAcls();
var
  ResultCode: Integer;
  Msg: String;
begin
  ForceDirectories(ExpandConstant('{app}\tunnel'));
  try
    ProtectTunnel();
    ProtectRoot(False);
    RunIcaclsOrFail('"' + ExpandConstant('{app}') + '" /setowner *S-1-5-32-544 /T /C /L');
    ResetChildren(ExpandConstant('{app}'), 'tunnel');
    ResetChildren(ExpandConstant('{app}\tunnel'), '');
    ProtectTunnel();
    ProtectRoot(True);
  except
    Msg := GetExceptionMessage;
    LogT('HardenAcls hata: ' + Msg + ', tunnel korumasi yeniden deneniyor');
    Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
      '-NoProfile -NonInteractive -Command "$s = New-Object System.Security.AccessControl.DirectorySecurity; $s.SetSecurityDescriptorSddlForm(''D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)''); Set-Acl -LiteralPath ''' + PsQuote(ExpandConstant('{app}\tunnel')) + ''' -AclObject $s"',
      '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    LogT('tunnel yeniden deneme kodu=' + IntToStr(ResultCode));
    RaiseException('Kurulum klasörünün erişim izinleri sıkılaştırılamadı (' + Msg + '). Kurulum yalnız NTFS sürücüye yapılabilir ve klasör üzerinde ' +
      'yönetici yetkisi gerekir. Kurulum durduruldu; tünel klasörü korumasız kalmasın diye yeniden korumayı denedim (kod ' + IntToStr(ResultCode) + '). ' +
      'Programı kaldırıp varsayılan klasöre (Program Files) yeniden kurun.');
  end;
end;

// ---- Kurulum yolu denetimi ----
// Kurulum yalnız Program Files altına yapılabilir: standart bir kullanıcının önceden hazırlayabileceği (C:\Takanosu gibi) bir yolda
// yönetici olarak çalışan uygulama dosyaları ele geçirilebilirdi. DisableDirPage tek başına yetmez: önceki kurulumun özel yolu
// (UsePreviousAppDir) ve /DIR= parametresi sayfayı atlar. Bu yüzden yol kodda doğrulanır.
function GetLongPathNameW(lpszShortPath: String; lpszLongPath: String; cchBuffer: Integer): Integer;
  external 'GetLongPathNameW@kernel32.dll stdcall';

// Var olan en uzun üst klasörü 8.3 biçimlerinden arındırıp (uzun ad, gerçek büyük-küçük harf) kalan kısmı ekler. Sonda '\' OLMAYAN tam yol döner.
function LongPathOf(const P: String): String;
var
  Full, Head, Tail, Buf: String;
  N: Integer;
begin
  Full := ExpandFileName(P);
  while (Length(Full) > 3) and (Full[Length(Full)] = '\') do Delete(Full, Length(Full), 1);
  Head := Full;
  Tail := '';
  while (Length(Head) > 3) and (not DirExists(Head)) do
  begin
    Tail := '\' + ExtractFileName(Head) + Tail;
    Head := RemoveBackslash(ExtractFilePath(Head));
  end;
  SetLength(Buf, 4096);
  N := GetLongPathNameW(Head, Buf, 4096);
  if (N > 0) and (N < 4096) then Head := Copy(Buf, 1, N);
  Result := RemoveBackslash(Head) + Tail;
end;

// LongPathOf'un küçük harfe çevrilmiş, sonda '\' olan karşılaştırma biçimi.
function NormalizeForCompare(const P: String): String;
begin
  Result := Lowercase(LongPathOf(P)) + '\';
end;

function UnderRoot(const AppNorm, Root: String): Boolean;
var
  R: String;
begin
  Result := False;
  if Root = '' then Exit;
  R := NormalizeForCompare(Root);
  Result := (Length(AppNorm) > Length(R)) and (Copy(AppNorm, 1, Length(R)) = R);
end;

// Yolun kendisi ya da var olan bir üst klasörü yeniden ayrıştırma noktası (junction/symlink) mı? (Derinlik savunması)
function HasReparsePoint(const P: String): Boolean;
var
  Cur: String;
  FR: TFindRec;
begin
  Result := False;
  Cur := RemoveBackslash(ExpandFileName(P));
  while Length(Cur) > 3 do
  begin
    if DirExists(Cur) and FindFirst(Cur, FR) then
    begin
      try
        if (FR.Attributes and $400) <> 0 then begin Result := True; Exit; end;
      finally
        FindClose(FR);
      end;
    end;
    Cur := RemoveBackslash(ExtractFilePath(Cur));
  end;
end;

// Boş dize: yol uygun. Aksi halde kullanıcıya gösterilecek açıklama.
function CheckInstallDir(): String;
var
  AppDir, AppNorm: String;
  Ok: Boolean;
begin
  AppDir := ExpandConstant('{app}');
  AppNorm := NormalizeForCompare(AppDir);
  // Yalnız {commonpf64} (uygulama 64 bit). Eski x86 sürümün Program Files (x86) klasörü KABUL EDİLMEZ: Inno'nun UsePreviousAppDir'i yalnız varsayılan
  // kayıt görünümüne bakar (64 bit modda x86 kurulumun WOW6432Node kaydını bulamaz), yani o yol zaten gelmez; eski x86 kurulum bunun yerine
  // PrepareToInstall'da kaldırılır (MigrateOldX86). ProgramW6432 ortam değişkeni KULLANILMAZ: yükseltilmiş sürecin ortamı kullanıcının HKCU\Environment'ından da kurulur.
  Ok := UnderRoot(AppNorm, ExpandConstant('{commonpf64}'));
  if not Ok then
    Result := 'Kurulum klasörü (' + AppDir + ') Program Files altında değil. Güvenlik nedeniyle The Takanosu Elite yalnız Program Files altına kurulabilir. ' +
      'Daha önce özel bir klasöre kurduysan: önce Denetim Masası > Uygulamalar bölümünden mevcut sürümü kaldır, sonra kurulumu varsayılan klasöre yeniden çalıştır.'
  else if HasReparsePoint(AppDir) then
    Result := 'Kurulum klasörü ya da üst klasörlerinden biri bir bağlantı noktası (junction/symlink). Güvenlik nedeniyle kurulum durduruldu; ' +
      'varsayılan Program Files klasörünü kullan.'
  else
    Result := '';
end;

// ---- Eski 32 bit (x86) kurulumdan 64 bit moda geçiş ----
// v1.3.0 ve öncesi 32 bit modda kuruluyordu: Uninstall anahtarı WOW6432Node'da (HKLM32), klasör Program Files (x86). Bu paket 64 bit modda kurulur ve
// Inno'nun önceki-kurulum aramaları (UsePreviousAppDir, RegKeyExists(HKLM,...)) yalnız 64 bit görünüme bakar: eski kurulum görünmez, iki kurulum yan yana kalırdı.
// Bu yüzden eski kurulum KURULUMDAN ÖNCE (PrepareToInstall) temizlenir. Eski kaldırıcı ÇALIŞTIRILMAZ: temizliği bu betik yapar (görev, NRPT, servisler, klasör, kayıt);
// görev (varsa) kurulum sonunda yeni exe yoluyla yeniden oluşturulur, eski DNS yedeği varsa kurulum sonunda yeni exe ile geri yüklenir.
// Temizlik kurulumdan SONRA yapılırsa yeni kurulumun görevini/kurallarını da silerdi: sıra kritik.
var
  OldX86Uninst: String;    // doğrulanmış eski kaldırıcı yolu (ÇALIŞTIRILMAZ; yalnız eski klasörü bulmak için); boş: eski x86 kurulum yok (ya da temizlendi)
  OldTaskExisted: Boolean; // temizlikten önce "TheTakanosu Elite" görevi vardı
  OldX86Triggered: Boolean; // bu kurulumda eski x86 göçü ya da bayat kayıt temizliği tetiklendi: başlangıç görevi yalnız o zaman yeniden kurulur
  StaleOldX86Removed: Boolean; // bayat eski x86 kaydı silindi: PrepareToInstall başında etiketli NRPT kuralları da temizlenir
  OldDnsBackupMoved: Boolean; // eski klasörden dns_backup.json yeni klasöre alındı: ssPostInstall'da --restore-dns çalışır

const
  UninstKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{TAKANOSU-ELITE-SIBER-ZIRH-V1}_is1';

// 1. OTONOM "ONAR / GÜNCELLE" BEYNİ
// Eski x86 kaydı "bayat" mı: kaldırıcı exe'si YOK ve eski klasör yok ya da boş (bozuk/yarım kaldırma, silinememiş kayıt). Böyle bir kayıt göç edecek bir şey
// taşımaz; silinip kurulum sürdürülür (yoksa kullanıcı kalıcı olarak kilitli kalırdı). Yol {commonpf32} altında değilse ya da klasörde herhangi bir şey varsa bayat SAYILMAZ.
function OldX86RecordIsStale(const U: String): Boolean;
var
  Dir: String;
  FR: TFindRec;
begin
  Result := False;
  if U = '' then Exit;
  if not UnderRoot(NormalizeForCompare(U), ExpandConstant('{commonpf32}')) then Exit;
  if FileExists(U) then Exit;
  Dir := RemoveBackslash(ExtractFilePath(U));
  if Dir = '' then Exit;
  if not DirExists(Dir) then begin Result := True; Exit; end;
  Result := True;
  if FindFirst(Dir + '\*', FR) then
  begin
    try
      repeat
        if (FR.Name <> '.') and (FR.Name <> '..') then begin Result := False; Break; end;
      until not FindNext(FR);
    finally
      FindClose(FR);
    end;
  end;
end;

// 1. OTONOM "ONAR / GÜNCELLE" BEYNİ
function InitializeSetup(): Boolean;
var
  S, Raw: String;
  CheckOther: Boolean; // HKLM64/HKCU "zaten kurulu, güncelle?" akışı sorulsun mu
begin
  Result := True;
  OldX86Uninst := '';
  OldTaskExisted := False;
  OldDnsBackupMoved := False;
  OldX86Triggered := False;
  StaleOldX86Removed := False;
  CheckOther := not RegKeyExists(HKLM32, UninstKey);
  if not CheckOther then
  begin
    // Kaldırıcı yolu registry'den okunur ve YÜKSELTİLMİŞ çalıştırılmadan önce doğrulanır: Program Files (x86) altında, unins*.exe, var olan dosya
    Raw := '';
    if RegQueryStringValue(HKLM32, UninstKey, 'UninstallString', S) then
    begin
      S := RemoveQuotes(Trim(S));
      Raw := S;
      if (Copy(Lowercase(ExtractFileName(S)), 1, 5) = 'unins') and (Lowercase(ExtractFileExt(S)) = '.exe') and FileExists(S) and
         UnderRoot(NormalizeForCompare(S), ExpandConstant('{commonpf32}')) then
        OldX86Uninst := S;
    end;
    if OldX86Uninst = '' then
    begin
      if OldX86RecordIsStale(Raw) then
      begin
        // Kaldırıcı da klasör de yok: kayıt artık hiçbir şeyi göstermiyor. Silinirse kurulum sürer; silinemezse kullanıcı bilgilendirilir (aşağıda).
        // NRPT temizliği burada DEĞİL (yan etki/bekleme yok; kullanıcı ilk sayfada iptal edebilir): PrepareToInstall başında StaleOldX86Removed ile çalışır.
        if RegDeleteKeyIncludingSubkeys(HKLM32, UninstKey) then
        begin
          OldX86Triggered := True;
          StaleOldX86Removed := True;
          CheckOther := True; // kayıt silindi: HKLM64/HKCU kaydı için normal güncelleme akışına düş
          LogT('eski x86 kurulum kaydi bayat (kaldirici ve klasor yok), kayit silindi, kurulum suruyor: ' + Raw);
        end
        else
          LogT('eski x86 kurulum kaydi bayat ama silinemedi: ' + Raw);
      end;
      if RegKeyExists(HKLM32, UninstKey) then
      begin
        LogT('eski x86 kurulum kaydi var ama kaldirici gecerli bir yerde degil');
        if not WizardSilent() then
          MsgBox('The Takanosu Elite''in eski 32 bit sürümü kurulu görünüyor ama kaldırıcısı beklenen yerde (Program Files (x86)) bulunamadı. ' +
            'Önce Denetim Masası > Uygulamalar bölümünden eski sürümü kaldırın, sonra kurulumu yeniden çalıştırın.', mbError, MB_OK);
        Result := False;
        Exit;
      end;
    end
    else
    begin
      OldX86Triggered := True;
      if not WizardSilent() then
        if MsgBox('The Takanosu Elite''in eski 32 bit sürümü bulundu. Yeni 64 bit sürümü kurmadan önce eski sürüm temizlenecek (özel site listen ve bağlantı ayarların korunur).' + #13#10 + #13#10 +
             'Devam edilsin mi?', mbConfirmation, MB_YESNO) = IDNO then
        begin
          Result := False;
          Exit;
        end;
    end;
  end;
  if CheckOther and (RegKeyExists(HKLM64, UninstKey) or RegKeyExists(HKEY_CURRENT_USER, UninstKey)) then
  begin
    // Sessiz kurulumda (uygulama içi güncelleme) soru sorma
    if not WizardSilent() then
    begin
      if MsgBox('The Takanosu Elite sisteminizde zaten kurulu!' + #13#10 + #13#10 + 'Mevcut dosyaların üzerine yazarak sistemi GÜNCELLEMEK veya ONARMAK ister misiniz?', mbConfirmation, MB_YESNO) = IDNO then
        Result := False;
    end;
  end;
end;

// Yol (dosya ya da klasör) bir ayrıştırma noktası mı (junction/symlink/mount point)? Var olmayan yol: False.
function IsReparse(const P: String): Boolean;
var
  FR: TFindRec;
begin
  Result := False;
  if FindFirst(P, FR) then
  begin
    try
      Result := (FR.Attributes and $400) <> 0;
    finally
      FindClose(FR);
    end;
  end;
end;

// Eski klasördeki kullanıcı dosyasını (yoksa/hedefte varsa dokunmadan) yeni klasöre kopyalar. Kaynak dosya ya da klasörü (eski klasör ve üstleri
// dahil) ayrıştırma noktasıysa KOPYALANMAZ (yükseltilmiş kopya bir bağlantıyı izleyip başka bir dosyayı korumalı klasöre taşımasın); kurulum durmaz, loglanır.
// Dönüş: False = dosya kopyalanması gerekirdi ama kopyalanmadı (şüpheli bağlantı ya da kopyalama hatası): eski klasör silinmemeli.
// Sabit bağlantı (hardlink) ayrıca denetlenemez: oluşturması hedef dosyada yazma erişimi ister (standart kullanıcı yönetici dosyasına bağlayamaz).
function CopyUserFile(const Src, Dst: String): Boolean;
begin
  Result := True;
  if not FileExists(Src) then Exit;
  if FileExists(Dst) then Exit;
  if IsReparse(Src) or HasReparsePoint(ExtractFileDir(Src)) then
  begin
    LogT('baglanti noktasi suphesi, kopyalanmadi: ' + Src);
    Result := False;
    Exit;
  end;
  if not CopyFile(Src, Dst, True) then
  begin
    LogT('kopyalanamadi: ' + Src);
    Result := False;
  end;
end;

function SetFileAttributesW(lpFileName: String; dwFileAttributes: Cardinal): Integer;
  external 'SetFileAttributesW@kernel32.dll stdcall';

// Klasör ağacını siler; ayrıştırma noktalarını (junction/symlink) İZLEMEZ: bağlantının kendisini kaldırır, hedefine girmez.
// (Inno'nun DelTree'sinin bağlantı davranışı bu paketle doğrulanamadığı için kendi özyinelemeli silmemiz kullanılır.)
procedure SafeDelTree(const Dir: String);
var
  FR: TFindRec;
  P: String;
begin
  if FindFirst(Dir + '\*', FR) then
  begin
    try
      repeat
        if (FR.Name <> '.') and (FR.Name <> '..') then
        begin
          P := Dir + '\' + FR.Name;
          if (FR.Attributes and $400) <> 0 then
          begin
            if (FR.Attributes and $10) <> 0 then RemoveDir(P) else DeleteFile(P);
          end
          else if (FR.Attributes and $10) <> 0 then
            SafeDelTree(P)
          else
          begin
            if (FR.Attributes and $1) <> 0 then SetFileAttributesW(P, $80);
            DeleteFile(P);
          end;
        end;
      until not FindNext(FR);
    finally
      FindClose(FR);
    end;
  end;
  RemoveDir(Dir);
end;

// v1.3.0'ın [Files] listesinden bilinen kök dosyalar ve alt klasörler. Eski klasörün adı beklenen "TheTakanosu Elite" değilse YALNIZ bunlar silinir
// (kullanıcının kendi koyduğu dosyalar ve kullanıcı ayarları kalır; klasör boşsa kaldırılır).
const
  OldKnownFiles = 'TheTakanosu_Elite.exe,Qt6Core.dll,Qt6Gui.dll,Qt6Network.dll,Qt6Widgets.dll,dxcompiler.dll,dxil.dll,icuuc.dll,concrt140.dll,msvcp140.dll,msvcp140_1.dll,msvcp140_2.dll,msvcp140_atomic_wait.dll,msvcp140_codecvt_ids.dll,vccorlib140.dll,vcruntime140.dll,vcruntime140_1.dll,vcruntime140_threads.dll,vc_redist.x64.exe,unins000.exe,unins000.dat,unins000.msg,dns_backup.json,takanosu_logs.txt,startup_task.xml,selftest_report.txt';
  OldKnownDirs = 'assets,generic,goodbyedpi,imageformats,networkinformation,platforms,styles,tls,tunnel,zapret,update_cache';

procedure DeleteKnownItems(const Dir, List: String; AreDirs: Boolean);
var
  S, Item, P: String;
  N: Integer;
begin
  S := List + ',';
  while S <> '' do
  begin
    N := Pos(',', S);
    Item := Copy(S, 1, N - 1);
    Delete(S, 1, N);
    if Item = '' then Continue;
    P := Dir + Item;
    if AreDirs then
    begin
      if DirExists(P) then
      begin
        if IsReparse(P) then RemoveDir(P) else SafeDelTree(P);
      end;
    end
    else if FileExists(P) then
    begin
      if not IsReparse(P) then SetFileAttributesW(P, $80);
      DeleteFile(P);
    end;
  end;
end;

// Eski kurulum klasörünü siler. YALNIZ doğrulanmışsa: {commonpf32} altında, kendisi kök değil, uygulama dosyası içeriyor, ayrıştırma noktası değil.
// Ad tam "TheTakanosu Elite" ise ağaç bağlantıları izlemeden silinir; değilse yalnız bilinen dosya/alt klasörler (OldKnownFiles/OldKnownDirs) silinir.
procedure RemoveOldFolder(const OldApp: String);
begin
  if not (UnderRoot(NormalizeForCompare(OldApp), ExpandConstant('{commonpf32}')) and
          (FileExists(OldApp + 'TheTakanosu_Elite.exe') or DirExists(OldApp + 'goodbyedpi')) and (not HasReparsePoint(OldApp))) then
  begin
    LogT('eski klasor silinmedi (dogrulama basarisiz): ' + OldApp);
    Exit;
  end;
  if CompareText(ExtractFileName(RemoveBackslash(OldApp)), 'TheTakanosu Elite') = 0 then
    SafeDelTree(RemoveBackslash(OldApp))
  else
  begin
    LogT('eski klasor adi beklenenden farkli: yalniz bilinen dosya/alt klasorler siliniyor: ' + OldApp);
    DeleteKnownItems(OldApp, OldKnownFiles, False);
    DeleteKnownItems(OldApp, OldKnownDirs, True);
    RemoveDir(RemoveBackslash(OldApp)); // yalnız boşsa kalkar
  end;
  LogT('eski klasor silme bitti, kaldi=' + IntToStr(Ord(DirExists(OldApp))));
end;

// Eski kurulum klasöründeki BİLİNEN süreçleri sonlandırır: yolu OldApp altında VE exe adı Names listesinde (virgüllü, sabit adlar) olanlar. OldApp sonda '\' ile biter:
// "TheTakanosu Elite2" gibi kardeş klasörler eşleşmez. Ad sınırı: eski kayıt paylaşılan bir klasörü (ör. Program Files (x86) kökü) gösterse bile yabancı
// süreçler (Edge, Steam...) öldürülmez. Komut satırı eşleşmesi YOK. Kendi PowerShell'imiz hariç.
const
  OldAppProcs = 'TheTakanosu_Elite.exe';
  OldEngineProcs = 'goodbyedpi.exe,winws.exe,sing-box.exe';

procedure KillOldProcs(const OldApp, Names: String);
var
  ResultCode: Integer;
begin
  Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
    '-NoProfile -NonInteractive -Command "$app=''' + PsQuote(OldApp) + '''; $n=(''' + Names + ''').Split('',''); ' +
    'Get-CimInstance Win32_Process | Where-Object { $_.ProcessId -ne $PID -and $_.ExecutablePath -and $n -contains $_.Name -and $_.ExecutablePath.StartsWith($app, ''OrdinalIgnoreCase'') } | ' +
    'ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }"',
    '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  LogT('eski klasordeki surecler (' + Names + ') sonlandirildi, kod=' + IntToStr(ResultCode));
end;

// Eski x86 kurulumun temizliği. Eski kaldırıcı HİÇ çalıştırılmaz (v1.3.0'ın kaldırıcısı uygulama exe'sini bekler, anket açar, CRT eksikliğinde kutu bırakırdı).
// Sırayla: başlangıç görevi silinir (eski uygulama yeniden başlatılmasın), eski uygulama süreci sonlandırılır, etiketli NRPT kuralları
// (sabit betik, koşulsuz), eski motor süreçleri (eski sing-box dahil; yalnız bilinen exe adları), eski servis/sürücüler, eski klasör (CopyOk: kullanıcı dosyaları yeni klasöre güvenle alındıysa), eski kısayollar, HKLM32 kaldırma kaydı.
// Kullanıcı dosyaları ve dns_backup.json bundan ÖNCE yeni klasöre alınmış olmalıdır (MigrateOldX86 öyle yapar).
procedure CleanupOldX86(const OldApp: String; CopyOk: Boolean);
var
  ResultCode: Integer;
begin
  Exec(ExpandConstant('{sys}\schtasks.exe'), '/Delete /TN "TheTakanosu Elite" /F', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  // Sıra: önce eski UYGULAMA (kuralları yeniden yazamasın), sonra NRPT kuralları (eski sing-box hâlâ 127.0.0.53'te dinlerken: kurallar sahipsiz adrese bakmaz),
  // en son eski motorlar (sing-box dahil).
  KillOldProcs(OldApp, OldAppProcs);
  Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'), NrptCleanupArgs(), '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  LogT('NRPT temizligi kod=' + IntToStr(ResultCode));
  KillOldProcs(OldApp, OldEngineProcs);
  Exec(ExpandConstant('{sys}\sc.exe'), 'stop "GoodbyeDPI_Elite"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Exec(ExpandConstant('{sys}\sc.exe'), 'delete "GoodbyeDPI_Elite"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Exec(ExpandConstant('{sys}\sc.exe'), 'stop "WinDivert"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Exec(ExpandConstant('{sys}\sc.exe'), 'delete "WinDivert"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Exec(ExpandConstant('{sys}\sc.exe'), 'stop "WinDivert1.4"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Exec(ExpandConstant('{sys}\sc.exe'), 'delete "WinDivert1.4"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Sleep(1500); // süreçler/sürücü dosya kilitlerini bıraksın
  if CopyOk then
    RemoveOldFolder(OldApp)
  else
    LogT('eski klasor SILINMEDI: bazi kullanici dosyalari yeni klasore alinamadi (bkz. onceki satirlar): ' + OldApp);
  DeleteFile(ExpandConstant('{autoprograms}\The Takanosu Elite.lnk'));
  DeleteFile(ExpandConstant('{autodesktop}\The Takanosu Elite.lnk'));
  if not RegDeleteKeyIncludingSubkeys(HKLM32, UninstKey) then LogT('eski kaldirma kaydi silinemedi');
end;

function OldTaskXmlPath(): String;
begin
  Result := ExpandConstant('{app}\_unins_oldtask.xml');
end;

// '' = tamam (ya da taşınacak eski kurulum yok); aksi halde kurulumu durduran açıklama
function MigrateOldX86(): String;
var
  OldApp, NewApp, Err: String;
  ResultCode: Integer;
  CopyOk, DnsSrcExisted, DnsDstExisted: Boolean;
begin
  Result := '';
  if OldX86Uninst = '' then Exit;
  // Yeniden deneme: önceki deneme eski kaydı zaten sildiyse göçü atla
  if not RegKeyExists(HKLM32, UninstKey) then
  begin
    LogT('eski x86 kurulum kaydi zaten yok, goc atlandi: ' + OldX86Uninst);
    OldX86Uninst := '';
    Exit;
  end;
  LogT('eski x86 kurulum temizleniyor (eski kaldirici CALISTIRILMAZ): ' + OldX86Uninst);
  OldApp := LongPathOf(ExtractFilePath(OldX86Uninst)) + '\';
  NewApp := ExpandConstant('{app}\');
  // 1) Yeni klasörü ÖNCE sıkılaştır, sonra kullanıcı dosyalarını (siteler, tünel bağlantısı) ve varsa şifreli DNS yedeğini eskisinden bu korumalı klasöre kopyala: eski klasör silinecek.
  //    Tünel dosyaları {app}\tunnel altına (yalnız SYSTEM + Administrators) iner; özel anahtar içerebilirler.
  //    dns_backup.json yeni klasörde AYNI adla durur: yeni exe aynı biçimi okur (v1.3.0 ile aynı: doh/adapters/keys); kurulum sonunda (ssPostInstall) --restore-dns çalışır.
  Err := '';
  CopyOk := True;
  DnsSrcExisted := FileExists(OldApp + 'dns_backup.json');
  DnsDstExisted := FileExists(NewApp + 'dns_backup.json');
  try
    ForceDirectories(ExpandConstant('{app}\tunnel'));
    HardenAcls();
    ForceDirectories(NewApp + 'goodbyedpi');
    if not CopyUserFile(OldApp + 'goodbyedpi\ozel-liste.txt', NewApp + 'goodbyedpi\ozel-liste.txt') then CopyOk := False;
    if not CopyUserFile(OldApp + 'goodbyedpi\eski-liste.txt', NewApp + 'goodbyedpi\eski-liste.txt') then CopyOk := False;
    // v1.1.0'dan gelen kurulum: kullanıcının siteleri turkey-blacklist.txt içinde (ozel-liste.txt/eski-liste.txt yok). ssInstall'daki yükseltme akışıyla aynı sonuç:
    // eski-liste.txt olarak alınır, uygulama ilk açılışta fark siteleri ozel-liste.txt'ye taşır. (eski-liste.txt artık var olduğundan ssInstall bu dosyayı yeniden yedeklemez.)
    if (not FileExists(OldApp + 'goodbyedpi\ozel-liste.txt')) and (not FileExists(OldApp + 'goodbyedpi\eski-liste.txt')) then
      if not CopyUserFile(OldApp + 'goodbyedpi\turkey-blacklist.txt', NewApp + 'goodbyedpi\eski-liste.txt') then CopyOk := False;
    if not CopyUserFile(OldApp + 'tunnel\baglanti.conf', NewApp + 'tunnel\baglanti.conf') then CopyOk := False;
    if not CopyUserFile(OldApp + 'tunnel\baglanti.vless', NewApp + 'tunnel\baglanti.vless') then CopyOk := False;
    if not CopyUserFile(OldApp + 'dns_backup.json', NewApp + 'dns_backup.json') then CopyOk := False;
  except
    Err := GetExceptionMessage;
  end;
  if Err <> '' then
  begin
    Result := 'Eski 32 bit sürümün ayarları yeni klasöre güvenle aktarılamadı (' + Err + '). Eski sürüm dokunulmadan bırakıldı; kurulum durduruldu.';
    Exit;
  end;
  // Bayrak yalnız bu göçte GERÇEKTEN kopyalandıysa True (kaynak vardı, hedef yoktu, şimdi var). Yeni klasörde zaten (x64 kurulumun kendi, etkin) yedek varsa
  // ona dokunulmaz (CopyUserFile üzerine yazmaz) ve bayrak kalkık kalır: --restore-dns o yedeği uygulayıp kullanıcının şifreli DNS modunu sessizce kapatmasın.
  // 'or': Back>Next ile PrepareToInstall yeniden çalışınca ilk denemede kalkan bayrak (hedef artık var) False'a ezilmesin.
  OldDnsBackupMoved := OldDnsBackupMoved or (DnsSrcExisted and (not DnsDstExisted) and FileExists(NewApp + 'dns_backup.json'));
  if DnsSrcExisted and DnsDstExisted and (not OldDnsBackupMoved) then
  begin
    LogT('yeni klasorde zaten dns_backup.json var: eski surumun yedegi geri yuklenmeyecek, mevcut yedege dokunulmadi');
    // Eski klasör silinince kaybolmasın diye yalnız arşiv olarak (geri yükleme yok) {app} altına kopyalanır; varsa üzerine yazılmaz
    if CopyUserFile(OldApp + 'dns_backup.json', NewApp + 'dns_backup.x86.json') then
      LogT('eski surumun dns yedegi dns_backup.x86.json olarak saklandi (yalniz arsiv)');
  end;
  // 2) Görev var mıydı? (silinecek; kurulum sonunda yeni yolla yeniden oluşturulur.) Görevin XML'i silinmeden önce korumalı {app} altına
  //    alınır: yeniden oluştururken kullanıcı (UserId) buradan okunur (yükseltilmiş sürecin $env:USERNAME'i oturumdaki kullanıcı olmayabilir).
  OldTaskExisted := Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
    '-NoProfile -NonInteractive -Command "try { $x = Export-ScheduledTask -TaskName ''TheTakanosu Elite'' -ErrorAction Stop } catch { exit 1 }; ' +
    '[IO.File]::WriteAllText(''' + PsQuote(OldTaskXmlPath()) + ''', $x, (New-Object Text.UTF8Encoding $false)); exit 0"',
    '', SW_HIDE, ewWaitUntilTerminated, ResultCode) and (ResultCode = 0);
  if not OldTaskExisted then
    OldTaskExisted := Exec(ExpandConstant('{sys}\schtasks.exe'), '/Query /TN "TheTakanosu Elite"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode) and (ResultCode = 0);
  // Önceki (yarım kalmış) denemeden kalan XML varsa görev o denemede silinmiş demektir: yine yeniden oluşturulur
  if (not OldTaskExisted) and FileExists(OldTaskXmlPath()) then OldTaskExisted := True;
  // 3) Temizlik (eski kaldırıcı çalıştırılmadan)
  CleanupOldX86(OldApp, CopyOk);
  if not CopyOk then
    if not WizardSilent() then
      SuppressibleMsgBox('Eski sürümün bazı kullanıcı dosyaları (site listeleri, tünel bağlantısı ya da DNS yedeği) yeni klasöre kopyalanamadı. ' +
        'Eski klasör SİLİNMEDİ; dosyalarını buradan alabilirsin:' + #13#10 + #13#10 + OldApp, mbInformation, MB_OK, IDOK);
  if RegKeyExists(HKLM32, UninstKey) then
  begin
    // Görev XML'i SİLİNMEZ: eski görev çoktan silindi; kurulum yeniden denenirse (kayıt zaten bayat sayılıp silinir) görev bu XML'den yeniden kurulur (RecreateStartupTask).
    Result := 'Eski 32 bit sürüm kaldırılamadı (kaldırma kaydı silinemedi). Önce Denetim Masası > Uygulamalar bölümünden eski sürümü kaldırın, sonra kurulumu yeniden çalıştırın.';
    Exit;
  end;
  OldX86Triggered := True;
  LogT('eski x86 kurulum temizlendi, gorev vardi=' + IntToStr(Ord(OldTaskExisted)) + ', dns yedegi tasindi=' + IntToStr(Ord(OldDnsBackupMoved)));
  OldX86Uninst := '';
end;

// Eski kaldırıcı "TheTakanosu Elite" görevini sildiyse (yeni exe yolu için) aynı ayarlarla yeniden oluşturur: oturum açılışında --tray, en yüksek yetki, 5 sn gecikme.
// Kullanıcı: silinmeden önce alınan görev XML'indeki UserId; ÇEVİRİDEN ÖNCE SID üzerinde süzülür (ad -> SID, SID olduğu gibi): yalnız S-1-5-21-* (yerel/etki alanı kullanıcıları) kabul edilir;
// SYSTEM, NT AUTHORITY/NT SERVICE (Türkçe adlarıyla da) gibi hesaplar SID'leriyle elenir. Kabul olunca hesap adına çevrilir; olmazsa yükseltilmiş sürecin USERDOMAIN\USERNAME'i.
// Önce Unregister (aynı adlı, başkasının oluşturduğu görevin güvenlik tanımlayıcısı devralınmasın), sonra Register.
// Hata kurulumu durdurmaz: uygulama ilk açılışta görevi kendi de onarabilir.
procedure RecreateStartupTask();
var
  ResultCode: Integer;
  Exe, Xml: String;
begin
  // Yalnız bu kurulumda eski x86 göçü ya da bayat kayıt temizliği tetiklendiyse: başka (örn. kullanıcının kendi) görev ya da eski artık XML'e dayanarak görev kurulmaz
  if not OldX86Triggered then begin DeleteFile(OldTaskXmlPath()); Exit; end;
  // Kurulum yeniden denemesinde göç atlanmış olabilir (kayıt bayat sayılıp silindi) ama önceki denemenin görev XML'i {app} altında kalmıştır
  if (not OldTaskExisted) and FileExists(OldTaskXmlPath()) then OldTaskExisted := True;
  if not OldTaskExisted then begin DeleteFile(OldTaskXmlPath()); Exit; end;
  Exe := PsQuote(ExpandConstant('{app}\TheTakanosu_Elite.exe'));
  Xml := PsQuote(OldTaskXmlPath());
  if (not Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
        '-NoProfile -NonInteractive -Command "$ErrorActionPreference=''Stop''; try { $u=$env:USERDOMAIN+''\''+$env:USERNAME; ' +
        'try { $o=([xml][IO.File]::ReadAllText(''' + Xml + ''', [Text.Encoding]::UTF8)).Task.Principals.Principal.UserId; ' +
        '$sid=$null; if ($o -match ''^S-1-'') { $sid=New-Object Security.Principal.SecurityIdentifier $o } elseif ($o) { $sid=(New-Object Security.Principal.NTAccount $o).Translate([Security.Principal.SecurityIdentifier]) }; ' +
        'if ($sid -and $sid.Value -like ''S-1-5-21-*'') { $u=$sid.Translate([Security.Principal.NTAccount]).Value } } catch { }; ' +
        '$a=New-ScheduledTaskAction -Execute ''' + Exe + ''' -Argument ''--tray''; $t=New-ScheduledTaskTrigger -AtLogOn -User $u; $t.Delay=''PT5S''; ' +
        '$p=New-ScheduledTaskPrincipal -UserId $u -LogonType Interactive -RunLevel Highest; ' +
        '$s=New-ScheduledTaskSettingsSet -MultipleInstances IgnoreNew -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit ([TimeSpan]::Zero) -Priority 4; ' +
        'Unregister-ScheduledTask -TaskName ''TheTakanosu Elite'' -Confirm:$false -ErrorAction SilentlyContinue; ' +
        'Register-ScheduledTask -TaskName ''TheTakanosu Elite'' -Action $a -Trigger $t -Principal $p -Settings $s | Out-Null } catch { exit 1 }; exit 0"',
        '', SW_HIDE, ewWaitUntilTerminated, ResultCode)) or (ResultCode <> 0) then
    LogT('baslangic gorevi yeniden olusturulamadi, kod=' + IntToStr(ResultCode))
  else
    LogT('baslangic gorevi yeni exe yoluyla yeniden olusturuldu');
  DeleteFile(OldTaskXmlPath());
end;

// Eski x86 kurulumun dns_backup.json'u yeni klasöre alındıysa: kurulum bittikten sonra yeni exe ile --restore-dns (sınırlı). Başarısızlık kurulumu durdurmaz.
procedure RestoreMovedDnsBackup();
var
  Code: Integer;
begin
  if not OldDnsBackupMoved then Exit;
  OldDnsBackupMoved := False;
  Code := RunAppBounded('--restore-dns', 75000);
  if Code = 0 then
    LogT('eski surumun sifreli DNS yedegi yeni exe ile geri yuklendi')
  else
  begin
    LogT('eski surumun DNS yedegi geri yuklenemedi (kod ' + IntToStr(Code) + '); yedek dosyasi durur, uygulama sonradan tekrar dener');
    if not WizardSilent() then
      MsgBox('Önceki sürümden kalan DNS ayarları otomatik geri yüklenemedi. Gerekirse ağ bağdaştırıcısı DNS ayarlarını elle kontrol edin.', mbInformation, MB_OK);
  end;
end;

// Kurulum tamamlanmadan bittiyse (iptal/hata) ve eski sürümün şifreli DNS yedeği yeni klasöre alınıp henüz geri yüklenmediyse (RestoreMovedDnsBackup bayrağı kaldırır):
// DNS ayarları hâlâ şifreli DNS modunda olabilir ve yedek yalnız yeni klasörde durur. Kullanıcıya yedeğin yeri ve elle kontrol söylenir.
procedure DeinitializeSetup();
var
  BackupPath: String;
begin
  if not OldDnsBackupMoved then Exit;
  BackupPath := '';
  try
    BackupPath := ExpandConstant('{app}\dns_backup.json');
  except
  end;
  LogT('kurulum tamamlanmadi, eski surumun sifreli DNS yedegi geri yuklenmedi: ' + BackupPath);
  if not WizardSilent() then
    MsgBox('Kurulum tamamlanmadı. Eski sürümün şifreli DNS yedeği yeni klasöre alınmıştı ama geri yüklenmedi:' + #13#10 + #13#10 + BackupPath + #13#10 + #13#10 +
      'Ağ bağlantın DNS ayarlarını elle kontrol et (Ayarlar > Ağ ve internet > DNS); gerekirse "Otomatik (DHCP)" seç.', mbInformation, MB_OK);
end;

// Sihirbaz aşamasında (kurulum başlamadan) denetle: mesaj dönerse kurulum iptal edilir. Eski x86 kurulum da burada, dosya kopyalamadan ÖNCE kaldırılır.
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  ResultCode: Integer;
begin
  // Bayat eski x86 kaydı silinmişse eski kurulumdan kalan etiketli NRPT kuralları sahipsiz adrese bakıp DNS'i bozmasın (sabit betik)
  if StaleOldX86Removed then
  begin
    StaleOldX86Removed := False;
    if Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'), NrptCleanupArgs(), '', SW_HIDE, ewWaitUntilTerminated, ResultCode) then
      LogT('bayat kayit icin NRPT temizligi kod=' + IntToStr(ResultCode))
    else
      LogT('bayat kayit icin NRPT temizligi baslatilamadi');
  end;
  Result := CheckInstallDir();
  if Result = '' then Result := MigrateOldX86();
end;

// 2. 🚀 BUM! KURULUM ÖNCESİ OTONOM SİBER TEMİZLİK!
procedure CurStepChanged(CurStep: TSetupStep);
var
  ResultCode: Integer;
begin
  // Inno Setup dosyaları kopyalamaya BAŞLAMADAN HEMEN ÖNCE bu kod çalışır!
  if CurStep = ssInstall then
  begin
    // Derinlik savunması: PrepareToInstall atlanmış olsa da yol burada yeniden denetlenir
    if CheckInstallDir() <> '' then RaiseException(CheckInstallDir());
    // Arka planda program veya DPI motorları açıksa kapat ki dosyalar kilitli kalmasın!
    Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM TheTakanosu_Elite.exe', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM goodbyedpi.exe', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM winws.exe', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    // Tünel motoru (dosyalar kilitli kalmasın; tam modda açıksa TUN kartı da düşer)
    KillOwnSingBox();
    // v1.1.0'ın kurduğu, bilgisayar açılışında kendiliğinden başlayan servisleri kaldır
    Exec(ExpandConstant('{sys}\sc.exe'), 'stop "GoodbyeDPI_Elite"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    Exec(ExpandConstant('{sys}\sc.exe'), 'delete "GoodbyeDPI_Elite"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    Exec(ExpandConstant('{sys}\sc.exe'), 'stop "WinDivert"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    Exec(ExpandConstant('{sys}\sc.exe'), 'stop "WinDivert1.4"', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);

    // Windows'un WinDivert.sys dosyasını kilit listesinden çıkarması için 1.5 saniye bekle
    Sleep(1500);

    // Kopyalamadan ÖNCE (uygulama ve motorlar kapandıktan sonra) klasörü ve izinleri sıkılaştır (hata olursa kurulum durur)
    HardenAcls();

    // v1.1.0'dan yükseltme: kullanıcının eklediği siteler turkey-blacklist.txt içindeydi ve bu dosyanın
    // üzerine yazılmak üzere. Önce yedekle; uygulama ilk açılışta kullanıcının sitelerini ozel-liste.txt'ye taşır.
    // (ozel-liste.txt varsa kurulum zaten v1.2.0+ ve kullanıcının siteleri ayrı dosyada.)
    if FileExists(ExpandConstant('{app}\goodbyedpi\turkey-blacklist.txt')) and
       not FileExists(ExpandConstant('{app}\goodbyedpi\ozel-liste.txt')) and
       not FileExists(ExpandConstant('{app}\goodbyedpi\eski-liste.txt')) then
      FileCopy(ExpandConstant('{app}\goodbyedpi\turkey-blacklist.txt'), ExpandConstant('{app}\goodbyedpi\eski-liste.txt'), True);
  end;

  // Dosyalar kopyalandıktan sonra izinleri sıkılaştır
  if CurStep = ssPostInstall then
  begin
    HardenAcls(); // hata kurulumu durdurur; bayrak True kalır, DeinitializeSetup doğru mesajı verir (sertleştirilmemiş klasörde exe çalıştırılmaz)
    // Görev yeniden kurma başarısızlığı (istisna) DNS geri yüklemeyi engellemesin
    try
      RecreateStartupTask();
    except
      LogT('baslangic gorevi yeniden olusturulurken istisna: ' + GetExceptionMessage);
    end;
    RestoreMovedDnsBackup();
  end;
end;

// Kaldırma: önce uygulama kapanır; sonra tünel DNS kuralları silinir (kritik, kısa), sonra şifreli DNS geri alınır.
// Her adım zaman damgalı günlüğe yazılır; uygulama çağrıları zaman aşımlıdır (RunAppBounded).
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  ResultCode, Code: Integer;
begin
  if CurUninstallStep = usUninstall then
  begin
    LogT('usUninstall basladi');
    Exec(ExpandConstant('{sys}\taskkill.exe'), '/T /F /IM TheTakanosu_Elite.exe', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
    LogT('uygulama kapatildi, kod=' + IntToStr(ResultCode));
    // --tunnel-cleanup: kendi sing-box'ını kapatır ve etiketli NRPT kurallarını siler
    Code := RunAppBounded('--tunnel-cleanup', 40000);
    if Code <> 0 then
    begin
      LogT('--tunnel-cleanup basarisiz (kod ' + IntToStr(Code) + '), sabit yedek betik calisiyor');
      KillOwnSingBox();
      Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
        NrptCleanupArgs(), '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
      LogT('yedek betik bitti, kod=' + IntToStr(ResultCode));
    end;
    Code := RunAppBounded('--restore-dns', 75000);
    if Code <> 0 then
    begin
      LogT('--restore-dns basarisiz (kod ' + IntToStr(Code) + ')');
      if not UninstallSilent() then
        MsgBox('Önceki DNS ayarları geri yüklenemedi. Gerekirse ağ bağdaştırıcısı DNS ayarlarını elle kontrol edin.', mbInformation, MB_OK);
    end;
    LogT('usUninstall bitti');
  end
  else if CurUninstallStep = usPostUninstall then
  begin
    if not UninstallSilent() then
      Exec(ExpandConstant('{win}\explorer.exe'), '"' + SurveyUrl + '"', '', SW_SHOWNORMAL, ewNoWait, ResultCode);
  end;
end;

[UninstallDelete]
; Kurulum kaldırılırken goodbyedpi/zapret klasörlerini ve içindeki o inatçı WinDivert64.sys dosyalarını KÖKTEN SİL!
Type: filesandordirs; Name: "{app}\goodbyedpi"
Type: filesandordirs; Name: "{app}\zapret"
; Göç ve kaldırma sırasında {app} altında oluşan geçici dosyalar (görev XML'i, tasklist/done/pid dosyaları)
Type: files; Name: "{app}\_unins_*"
Type: filesandordirs; Name: "{app}"
