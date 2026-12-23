#pragma once
// ==========================================
// NRPT betiği üretimi (saf mantık, test/tunel_test.cpp'de denenir). Yalnız QString üretir, PowerShell çalıştırmaz.
// ==========================================
#include "kara_liste.h"
#include "tunel_config.h"
#include <QString>
#include <QStringList>

namespace tunel {

inline constexpr const char* kNrptComment = "TheTakanosu Elite Tunel";

// Her çalıştırmada yorum etiketli TÜM eski kurallar silinir (eski mod/kill-switch kalıntısı kalmaz) ve mod'a göre yenileri eklenir: kill-switch'te ekle-sonra-sil, diğerlerinde sil-sonra-ekle.
// Whitelist: alan adı başına kural + tünel kartı DNS sıfırlama (mevcut davranış).
// Full: alan adı kuralı YOK, kart DNS sıfırlama ATLANIR (strict_route diğer kartlardaki DNS'i keser, kartın DNS'i sing-box'ta yakalanır);
//       kill-switch açıksa catch-all '.' -> ks_addr (varsayılan .54; sing-box sahipliği doğrulanınca .53). Betiğe yalnız doğrulanmış alan adları ve sabit metinler girer.
// Çıkış kodu sözleşmesi (çağıranlar "kod 0 = kurallar yazıldı" diye yaslanır): betik $ErrorActionPreference='Stop' ile try içinde çalışır,
// herhangi bir Remove/Add hatası catch'te çıkış kodunu 1 yapar; hatasız bitişte açıkça 0. Yalnız önbellek temizleme (Clear-DnsClientCache) ve
// tünel kartı DNS sıfırlama bilerek hata saymaz (-ErrorAction SilentlyContinue): kuralların yazılması bunlara bağlı değil.
inline QString nrpt_script(const QStringList& domains, bool full = false, bool killswitch = false, const char* ks_addr = kFailClosedAddr) {
    QString s;
    if (!full && !domains.isEmpty()) {
        // Tünel kartının DNS sunucusunu sil (kart birkaç saniye içinde oluşur)
        s += "for ($i = 0; $i -lt 20 -and -not (Get-NetAdapter -Name 'Elite Tunel' -ErrorAction SilentlyContinue); $i++) { Start-Sleep -Milliseconds 500 }; "
             "Set-DnsClientServerAddress -InterfaceAlias 'Elite Tunel' -ResetServerAddresses -ErrorAction SilentlyContinue; ";
    }
    int expected = 0; // betik sonunda NRPT'de kalması beklenen etiketli kural sayısı
    if (full && killswitch) {
        // Fail-closed catch-all: EKLE-SONRA-SİL. Eski etiketli kurallar önce anlık görüntüye alınır, yeni catch-all eklenir, sonra yalnız eski kurallar silinir:
        // betik (zaman aşımı, süreç sonu) herhangi bir noktada kesilse de DNS'te en az bir catch-all kalır (sil-sonra-ekle'de ara an kural yoktu).
        // Varsayılan 127.0.0.54 (uygulamanın tuttuğu, yanıt vermeyen adres); sing-box doğrulanınca çağıran .53 verir.
        s += QString("$c='%1'; $old=@(Get-DnsClientNrptRule | Where-Object { $_.Comment -eq $c }); "
                     "Add-DnsClientNrptRule -Namespace '.' -NameServers '%2' -Comment $c | Out-Null; "
                     "$old | ForEach-Object { Remove-DnsClientNrptRule -Name $_.Name -Force }; ").arg(kNrptComment, QLatin1String(ks_addr));
        expected = 1;
    } else {
        s += QString("$c='%1'; Get-DnsClientNrptRule | Where-Object { $_.Comment -eq $c } | ForEach-Object { Remove-DnsClientNrptRule -Name $_.Name -Force }; ").arg(kNrptComment);
    }
    if (!full) { // full + kill-switch kapalı: yalnız temizlik (yukarıda)
        for (const QString& d : domains) {
            if (!kara_liste::valid_domain(d)) continue; // alan adı betiğe girmeden doğrulanır
            s += QString("Add-DnsClientNrptRule -Namespace '.%1','%1' -NameServers '%2' -Comment $c | Out-Null; ").arg(d, QLatin1String(kDnsInAddr));
            ++expected;
        }
    }
    s += "Clear-DnsClientCache -ErrorAction SilentlyContinue; ";
    // Sonuç doğrulaması: cmdlet'ler yutulmuş bir hata bırakmış olabilir (WMI uçuştaki işlemi tamamlayabilir); gerçek durum beklenenle eşleşmezse kod 1.
    s += QString("$v = @(Get-DnsClientNrptRule | Where-Object { $_.Comment -eq $c }); if ($v.Count -ne %1) { exit 1 }").arg(expected);
    if (full && killswitch) {
        s += QString("; if (-not ($v[0].Namespace -contains '.' -and $v[0].NameServers -contains '%1')) { exit 1 }").arg(QLatin1String(ks_addr));
    }
    return QString("$ErrorActionPreference='Stop'; try { ") + s + QString(" } catch { exit 1 }; exit 0");
}

// nrpt_script(full, killswitch) çıktısı catch-all ('.') NRPT kuralı ekler mi? (.54 tutucusunun bırakılıp bırakılmayacağına karar verirken kuyruktaki
// işlere bakılır.) Karar betik METNİNDEN değil, betiği üreten parametrelerden türetilir: metin biçimi değişince sessizce bozulmasın.
inline constexpr bool nrpt_adds_catchall(bool full, bool killswitch) { return full && killswitch; }

} // namespace tunel
