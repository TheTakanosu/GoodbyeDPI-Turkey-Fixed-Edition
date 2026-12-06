#pragma once
// ==========================================
// 🛡️ TÜNEL LİSTELERİ (saf mantık)
// Tünel modu (whitelist / full), doğrudan çıkış listeleri ve GoodbyeDPI/Zapret liste süzme.
// Yalnız QtCore + QHostAddress (QtNetwork) kullanır; uygulamadan bağımsız test edilebilir (bkz. test/tunel_test.cpp).
// Ayar dosyası (settings.ini) kullanıcı yazabilir ve uygulama yönetici yetkisiyle çalışır: her değer burada doğrulanır.
// ==========================================
#include "kara_liste.h"
#include <QHostAddress>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>

namespace tunel {

enum class Mod { Whitelist, Full };

// "full" (büyük/küçük harf duyarsız, boşluklar kırpılır) -> Full; boş, bilinmeyen -> Whitelist (eski kurulumlar bozulmaz)
inline Mod parse_mod(const QString& s) {
    return s.trimmed().compare(QLatin1String("full"), Qt::CaseInsensitive) == 0 ? Mod::Full : Mod::Whitelist;
}

inline QString mod_to_string(Mod m) {
    return m == Mod::Full ? QStringLiteral("full") : QStringLiteral("whitelist");
}

// Çıkışı ölçen alan adı: tünelde HER ZAMAN tünelden geçer, full modda doğrudan listede olamaz
inline QString check_domain() { return QStringLiteral("ifconfig.co"); }

// Full modun varsayılan "doğrudan çıkacak siteler" listesi
inline QStringList default_direct_domains() {
    return {
        // Discord: yurt dışı IP'den giriş/ses sorunları; uygulama kendi testlerinde de doğrudan bağlanıyor
        "discord.com", "discord.gg", "discordapp.com", "discordapp.net", "discord.media", "discordstatus.com",
        // Uygulamanın kendi ISS tespiti
        "ipinfo.io",
        // Türkiye: yurt dışı IP'yi reddeden bankalar, ödeme ve yerel hizmetler.
        // "tr" tek etiketli (TLD) özel girdidir: valid_domain kabul etmez, sanitize_domains bunu tanır.
        "tr", "akbank.com", "denizbank.com", "enpara.com", "papara.com", "iyzico.com", "paytr.com",
        "sahibinden.com", "trendyol.com", "hepsiburada.com", "getir.com", "yemeksepeti.com",
        "exxen.com", "tabii.com", "puhutv.com", "midas.app",
    };
}

// Kullanıcının yazdığı metinden alan adını ayıklar: şema, yol/sorgu/parça, "www." ve sondaki nokta atılır.
// Sonuç henüz doğrulanmış DEĞİLDİR (ekleme düğmesi ayrıca sanitize/geçerlilik denetimi yapmalı).
inline QString normalize_domain_input(const QString& in) {
    QString d = in.trimmed().toLower();
    d.remove(QRegularExpression("^[a-z][a-z0-9+.-]*://"));
    d.remove(QRegularExpression("[/?#].*$"));
    while (d.endsWith('.')) d.chop(1);
    if (d.startsWith("www.")) d = d.mid(4);
    return d;
}

// Tam eşleşme ya da alt alan ("cdn.discord.com" ~ "discord.com"); "notyoutube.com" ~ "youtube.com" DEĞİL.
inline bool domain_matches(const QString& entry, const QStringList& list) {
    QString e = entry.trimmed().toLower();
    while (e.endsWith('.')) e.chop(1);
    if (e.isEmpty()) return false;
    for (const QString& raw : list) {
        QString d = raw.trimmed().toLower();
        while (d.endsWith('.')) d.chop(1);
        if (d.isEmpty()) continue;
        if (e == d || e.endsWith("." + d)) return true;
    }
    return false;
}

// Geçerli liste girdisi mi (küçük harfe çevrilmiş, kırpılmış giriş beklenir).
// valid_domain + IP biçimi reddi + sayısal son etiket reddi ("10.0.0.11" alan adı sayılmaz). Tek istisna: "tr".
inline bool valid_entry(const QString& d) {
    if (d == QLatin1String("tr")) return true;
    if (!kara_liste::valid_domain(d)) return false;
    static const QRegularExpression all_digits("^[0-9]+$");
    if (all_digits.match(d.section('.', -1)).hasMatch()) return false; // sayısal TLD: IPv4 benzeri
    QHostAddress ip;
    if (ip.setAddress(d)) return false; // ek güvence: IP olarak ayrışabiliyorsa alan adı değildir
    return true;
}

// Ayar/liste girdilerini süzer: küçük harf, sondaki nokta temizliği, geçerlilik, tekrar yok, üst sınır (varsayılan 2000)
inline QStringList sanitize_domains(const QStringList& raw, int max_count = 2000) {
    QStringList out;
    QSet<QString> seen;
    for (QString d : raw) {
        if (out.size() >= max_count) break;
        d = d.trimmed().toLower();
        while (d.endsWith('.')) d.chop(1);
        if (!valid_entry(d) || seen.contains(d)) continue;
        seen.insert(d);
        out << d;
    }
    return out;
}

// Süreç adı: yol yok, yalnız ^[A-Za-z0-9._ -]{1,64}\.exe$ ; tekrar (büyük/küçük harf duyarsız) atılır, üst sınır 2000
inline QStringList sanitize_processes(const QStringList& raw) {
    static const QRegularExpression re("^[A-Za-z0-9._ -]{1,64}\\.exe$", QRegularExpression::CaseInsensitiveOption);
    QStringList out;
    QSet<QString> seen;
    for (const QString& r : raw) {
        if (out.size() >= 2000) break;
        const QString p = r.trimmed();
        if (!re.match(p).hasMatch()) continue;
        const QString key = p.toLower();
        if (seen.contains(key)) continue;
        seen.insert(key);
        out << p;
    }
    return out;
}

// CIDR'ı ağ adresine indirgenmiş standart biçime çevirir ("10.1.2.3/8" -> "10.0.0.0/8"); tek IP /32 ya da /128 olur.
// Geçersizse false. Önek 0 reddedilir (tüm trafiği doğrudan yapar).
inline bool normalize_cidr(const QString& raw, QString* out) {
    const QString s = raw.trimmed();
    static const QRegularExpression charset("^[0-9A-Fa-f:.]{2,45}(/[0-9]{1,3})?$");
    if (!charset.match(s).hasMatch()) return false;
    const int slash = s.indexOf('/');
    const QString addr_s = slash < 0 ? s : s.left(slash);
    if (!addr_s.contains(':')) {
        // Qt kısa IPv4 yazımlarını ("1.2") kabul edebilir; tam dört parça iste
        static const QRegularExpression v4("^[0-9]{1,3}(\\.[0-9]{1,3}){3}$");
        if (!v4.match(addr_s).hasMatch()) return false;
    }
    QHostAddress a;
    if (!a.setAddress(addr_s)) return false;
    const bool v6 = a.protocol() == QAbstractSocket::IPv6Protocol;
    if (!v6 && a.protocol() != QAbstractSocket::IPv4Protocol) return false;
    const int maxp = v6 ? 128 : 32;
    int prefix = maxp;
    if (slash >= 0) {
        bool ok = false;
        prefix = s.mid(slash + 1).toInt(&ok);
        if (!ok) return false;
    }
    if (prefix < 1 || prefix > maxp) return false;
    QHostAddress net;
    if (!v6) {
        const quint32 mask = prefix == 32 ? 0xFFFFFFFFu : ~(0xFFFFFFFFu >> prefix);
        net = QHostAddress(a.toIPv4Address() & mask);
    } else {
        Q_IPV6ADDR b = a.toIPv6Address();
        for (int i = 0; i < 16; ++i) {
            const int bits = prefix - i * 8;
            const quint8 m = bits >= 8 ? 0xFF : (bits <= 0 ? 0x00 : static_cast<quint8>(0xFF << (8 - bits)));
            b[i] = b[i] & m;
        }
        net = QHostAddress(b);
    }
    if (out) *out = net.toString() + "/" + QString::number(prefix);
    return true;
}

// Geçerli CIDR'lar (normalize edilmiş), tekrarsız, üst sınır 2000
inline QStringList sanitize_cidrs(const QStringList& raw) {
    QStringList out;
    QSet<QString> seen;
    for (const QString& r : raw) {
        if (out.size() >= 2000) break;
        QString n;
        if (!normalize_cidr(r, &n) || seen.contains(n)) continue;
        seen.insert(n);
        out << n;
    }
    return out;
}

// GoodbyeDPI/Zapret listesi süzme.
// Whitelist: tünele giden siteler (ve ifconfig.co, extra_exclude) listeden çıkar: motorun sahte paketi tünele düşmesin (mevcut davranış).
// Full: yalnız doğrudan listeyle TAM kapsanan girdiler kalır (girdi doğrudan girdinin kendisi ya da alt alanı olmalı);
//       ebeveyn girdi ("discord.com" listede, doğrudan "cdn.discord.com") atılır, çünkü kapsamı doğrudan listeyi aşar.
//       ifconfig.co ve extra_exclude (Reality sni/host) her iki modda atılır.
inline QStringList filter_engine_list(const QStringList& lines, Mod mod, const QStringList& tunnel_domains,
                                      const QStringList& direct_domains, const QStringList& extra_exclude) {
    QStringList always = extra_exclude;
    always << check_domain();
    QStringList kept;
    for (const QString& line : lines) {
        if (mod == Mod::Whitelist) {
            if (domain_matches(line, tunnel_domains) || domain_matches(line, always)) continue;
        } else {
            if (!domain_matches(line, direct_domains) || domain_matches(line, always)) continue;
        }
        kept << line;
    }
    return kept;
}

} // namespace tunel
