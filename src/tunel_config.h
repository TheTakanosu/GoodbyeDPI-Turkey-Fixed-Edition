#pragma once
// ==========================================
// 🛡️ TÜNEL YAPILANDIRMASI (saf mantık)
// WireGuard .conf / vless:// ayrıştırma ve sing-box yapılandırması üretimi (whitelist ve full mod).
// QtCore + QtNetwork (QHostAddress) kullanır; uygulamadan bağımsız test edilebilir (bkz. test/tunel_test.cpp).
// Yapılandırma yalnız QJson ile üretilir (dize birleştirme yok). ÖZEL ANAHTAR HİÇBİR YERE LOGLANMAZ.
// ==========================================
#include "tunel_liste.h"
#include <QByteArray>
#include <QFile>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTextStream>
#include <QUrl>
#include <QUrlQuery>

namespace tunel {

// DNS adresleri: sing-box dns-in 127.0.0.53'te dinler (NRPT sorguları oraya yollar). Fail-closed (kill-switch) durumunda NRPT catch-all'u
// 127.0.0.54'e yönlenir; o adresi uygulama kesintisiz tutar (dns_tutucu.h) ve hiçbir sorguya yanıt vermez. sing-box'ın .53'ü gerçekten
// tuttuğu sahip PID ile doğrulanınca NRPT .53'e çevrilir. İki adres FARKLI olmalı: .53'ün bırakıldığı pencere hiçbir NRPT kuralının hedefi olmaz.
inline constexpr const char* kDnsInAddr = "127.0.0.53";
inline constexpr const char* kFailClosedAddr = "127.0.0.54";

// Tünel bağlantısı: WireGuard .conf (Proton, Mullvad...) ya da vless:// (kullanıcının kendi sunucusu, Reality)
struct WgConf {
    bool ok = false; QString error, private_key, peer_key, psk, host, name; int port = 0; QStringList addresses;
    bool vless = false; QString uuid, flow, sni, fingerprint, public_key, short_id;
};

// WireGuard anahtarı: 32 bayt, base64 (44 karakter, sonda '=')
inline bool valid_wg_key(const QString& k) {
    static const QRegularExpression re(QRegularExpression::anchoredPattern("[A-Za-z0-9+/]{43}="));
    if (!re.match(k).hasMatch()) return false;
    const auto r = QByteArray::fromBase64Encoding(k.toLatin1());
    return r && r.decoded.size() == 32;
}

inline WgConf parse_wg_conf(const QString& path) {
    WgConf c;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) { c.error = "Dosya açılamadı."; return c; }
    QString section;
    QTextStream in(&f);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith('[')) { section = line.toLower(); continue; }
        if (line.startsWith('#')) {
            // Proton gibi sağlayıcılar sunucu adını [Peer] altına yorum olarak yazar (# NL-FREE#15)
            if (section == "[peer]" && c.name.isEmpty()) c.name = line.mid(1).trimmed();
            continue;
        }
        const int eq = line.indexOf('=');
        if (eq < 0) continue;
        const QString key = line.left(eq).trimmed().toLower();
        const QString val = line.mid(eq + 1).trimmed();
        if (section == "[interface]" && key == "privatekey") c.private_key = val;
        else if (section == "[interface]" && key == "address") { for (const QString& a : val.split(',')) if (!a.trimmed().isEmpty()) c.addresses << a.trimmed(); }
        else if (section == "[peer]" && key == "publickey") c.peer_key = val;
        else if (section == "[peer]" && key == "presharedkey") c.psk = val;
        else if (section == "[peer]" && key == "endpoint") {
            const int colon = val.lastIndexOf(':');
            if (colon > 0) { c.host = val.left(colon).remove('[').remove(']'); c.port = val.mid(colon + 1).toInt(); }
        }
    }
    static const QRegularExpression key_re("^[A-Za-z0-9+/]{42,43}=?$");
    if (!key_re.match(c.private_key).hasMatch() || !key_re.match(c.peer_key).hasMatch()) c.error = "Anahtarlar okunamadı. Bu bir WireGuard .conf dosyası mı?";
    else if (!c.psk.isEmpty() && !valid_wg_key(c.psk)) c.error = "PresharedKey geçersiz (32 baytlık base64 olmalı).";
    else if (c.host.isEmpty() || c.port <= 0 || c.port > 65535) c.error = "Sunucu adresi (Endpoint) okunamadı.";
    else if (c.addresses.isEmpty()) c.error = "Tünel adresi (Address) okunamadı.";
    else c.ok = true;
    if (c.name.isEmpty()) c.name = c.host;
    return c;
}

// vless://UUID@sunucu:443?security=reality&sni=...&pbk=...&sid=...&flow=xtls-rprx-vision&fp=chrome#ad
inline WgConf parse_vless_url(const QString& text) {
    using kara_liste::valid_domain;
    WgConf c;
    c.vless = true;
    const QUrl u(text.trimmed());
    const QUrlQuery q(u);
    static const QRegularExpression uuid_re("^[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}$");
    static const QRegularExpression key_re("^[A-Za-z0-9_-]{43}$");
    static const QRegularExpression sid_re("^[0-9a-fA-F]{0,16}$");
    static const QRegularExpression host_re("^[A-Za-z0-9.:-]{1,253}$");
    c.uuid = u.userName();
    c.host = u.host();
    c.port = u.port(443);
    c.sni = q.queryItemValue("sni");
    c.public_key = q.queryItemValue("pbk");
    c.short_id = q.queryItemValue("sid");
    c.flow = q.queryItemValue("flow");
    c.fingerprint = q.queryItemValue("fp").isEmpty() ? QString("chrome") : q.queryItemValue("fp");
    c.name = u.fragment(QUrl::FullyDecoded).trimmed();
    if (u.scheme() != "vless") c.error = "Bağlantı vless:// ile başlamalı.";
    else if (q.queryItemValue("security") != "reality") c.error = "Şimdilik yalnız Reality (security=reality) destekleniyor.";
    else if (!uuid_re.match(c.uuid).hasMatch()) c.error = "UUID okunamadı.";
    else if (!host_re.match(c.host).hasMatch() || c.port <= 0 || c.port > 65535) c.error = "Sunucu adresi okunamadı.";
    else if (!key_re.match(c.public_key).hasMatch() || !sid_re.match(c.short_id).hasMatch() || !valid_domain(c.sni)) c.error = "Reality bilgileri (pbk/sid/sni) okunamadı.";
    else if (!c.flow.isEmpty() && c.flow != "xtls-rprx-vision") c.error = "Desteklenmeyen flow: " + c.flow;
    else c.ok = true;
    if (c.name.isEmpty()) c.name = c.host;
    return c;
}

struct ConfigOptions {
    Mod mod = Mod::Whitelist;
    QStringList domains;            // whitelist: tünelden geçecek; full: doğrudan çıkacak
    QStringList direct_processes;   // full: doğrudan süreçler; whitelist: yok sayılır (yalnız sabit yt-dlp/mpv/ffmpeg)
    QStringList direct_cidrs;       // full: kullanıcı ek CIDR'lar
    bool geoip_tr = false;          // full: yerel tunnel/rules/geoip-tr.srs kuralı (dosya varlığını çağıran denetler)
    bool killswitch = false;        // yapılandırmaya etkisi YOK: kill-switch NRPT betik tarafında (Paket B)
};

namespace detail {

// Whitelist modu: eski build_singbox_config(const WgConf&, const QStringList& domains) ile BİREBİR aynı çıktı
// (TheTakanosu_Elite.cpp'den taşındı; davranış değişmemeli).
inline QByteArray build_whitelist(const WgConf& c, const QStringList& domains) {
    const QJsonArray dom = QJsonArray::fromStringList(domains);
    QJsonObject dns{
        { "servers", QJsonArray{
            QJsonObject{ { "type", "fakeip" }, { "tag", "fake" }, { "inet4_range", "198.18.0.0/15" }, { "inet6_range", "fc00::/18" } },
            // Gerçek adresler tünelin içinden (şifreli DNS ile) çözülür; ISS bu sorguları göremez
            QJsonObject{ { "type", "https" }, { "tag", "tunnel-dns" }, { "server", "1.1.1.1" }, { "detour", "wg" } } } },
        { "rules", QJsonArray{ QJsonObject{ { "domain_suffix", dom }, { "server", "fake" } } } },
        { "final", "tunnel-dns" },
        { "strategy", "ipv4_only" },
    };
    QJsonArray tun_addr{ "172.19.0.1/30", "fdfe:dcba:9876::1/126" };
    QJsonArray inbounds{
        QJsonObject{ { "type", "tun" }, { "tag", "tun-in" }, { "interface_name", "Elite Tunel" }, { "address", tun_addr },
                     { "auto_route", true }, { "strict_route", false },
                     { "route_address", QJsonArray{ "198.18.0.0/15", "fc00::/18" } }, { "stack", "gvisor" } },
        QJsonObject{ { "type", "direct" }, { "tag", "dns-in" }, { "listen", kDnsInAddr }, { "listen_port", 53 } },
    };
    QJsonObject peer{ { "address", c.host }, { "port", c.port }, { "public_key", c.peer_key },
                      { "allowed_ips", QJsonArray{ "0.0.0.0/0", "::/0" } }, { "persistent_keepalive_interval", 25 } };
    if (!c.psk.isEmpty()) peer["pre_shared_key"] = c.psk; // sing-box 1.14.3 wireguard endpoint peers[].pre_shared_key
    QJsonObject wg{ { "type", "wireguard" }, { "tag", "wg" }, { "system", false }, { "mtu", 1420 },
                    { "address", QJsonArray::fromStringList(c.addresses) }, { "private_key", c.private_key },
                    { "peers", QJsonArray{ peer } } };
    QJsonObject route{
        { "rules", QJsonArray{
            QJsonObject{ { "inbound", "dns-in" }, { "action", "hijack-dns" } },
            // Windows tünel kartına da DNS sunucusu (172.19.0.2) atanıyor; oraya düşen sorgular cevapsız kalırsa
            // tüm siteler 12 sn bekliyordu. Kart DNS'i ayrıca siliniyor, buraya düşen olursa da cevaplanıyor.
            QJsonObject{ { "ip_cidr", QJsonArray{ "172.19.0.2/32", "fdfe:dcba:9876::2/128" } }, { "port", 53 }, { "action", "hijack-dns" } },
            // Tünelden geçmeyecek programlar: YouTube veri merkezi IP'lerinden gelen yt-dlp isteklerini "bot musun?" diye
            // engelliyor (Ghost Engine/mpv şarkıları açamıyordu, 2026-10-13). Bunlar ev IP'sinden doğrudan çıkar.
            QJsonObject{ { "process_name", QJsonArray{ "yt-dlp.exe", "mpv.exe", "ffmpeg.exe" } }, { "outbound", "direct" } },
            // sing-box 1.12+: tünele yollamadan önce alan adı açıkça çözülmeli
            QJsonObject{ { "domain_suffix", dom }, { "action", "resolve" }, { "server", "tunnel-dns" }, { "strategy", "ipv4_only" } },
            QJsonObject{ { "domain_suffix", dom }, { "outbound", "wg" } } } },
        { "final", "direct" },
        { "auto_detect_interface", true },
        { "find_process", true },
        { "default_domain_resolver", "tunnel-dns" },
    };
    // Not: tünel çıkışının etiketi her iki türde de "wg" (DNS ve yönlendirme kuralları ona bakıyor)
    QJsonArray outbounds{ QJsonObject{ { "type", "direct" }, { "tag", "direct" } } };
    QJsonArray endpoints;
    if (c.vless) {
        QJsonObject vless{ { "type", "vless" }, { "tag", "wg" }, { "server", c.host }, { "server_port", c.port }, { "uuid", c.uuid },
            { "tls", QJsonObject{ { "enabled", true }, { "server_name", c.sni },
                                  { "utls", QJsonObject{ { "enabled", true }, { "fingerprint", c.fingerprint } } },
                                  { "reality", QJsonObject{ { "enabled", true }, { "public_key", c.public_key }, { "short_id", c.short_id } } } } } };
        if (!c.flow.isEmpty()) vless["flow"] = c.flow;
        outbounds.append(vless);
    }
    else endpoints.append(wg);
    QJsonObject root{
        { "log", QJsonObject{ { "level", "warn" } } },
        { "dns", dns }, { "inbounds", inbounds }, { "outbounds", outbounds },
        { "route", route },
    };
    if (!endpoints.isEmpty()) root["endpoints"] = endpoints;
    // Sahte IP ↔ alan adı eşleşmesi diske yazılır: tünel yeniden başlayınca tarayıcının önbellekteki 198.18.x
    // adresleri boşa düşmesin (yoksa site açılmıyor; 2026-10-13'te TikTok'ta yaşandı)
    root["experimental"] = QJsonObject{ { "cache_file", QJsonObject{ { "enabled", true }, { "path", "cache.db" }, { "store_fakeip", true } } } };
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

// Normalize edilmiş bir CIDR sahte IP (fakeip) aralığıyla çakışıyor mu: 198.18.0.0/15 ve fc00::/18 ASLA doğrudan/dışlanmış olamaz
inline bool overlaps_fakeip(const QString& cidr) {
    const QPair<QHostAddress, int> sub = QHostAddress::parseSubnet(cidr);
    if (sub.first.isNull() || sub.second < 0) return true; // ayrıştırılamayan güvenli tarafta: dışla
    const QPair<QHostAddress, int> f4(QHostAddress(QStringLiteral("198.18.0.0")), 15);
    const QPair<QHostAddress, int> f6(QHostAddress(QStringLiteral("fc00::")), 18);
    return sub.first.isInSubnet(f4) || f4.first.isInSubnet(sub) ||
           sub.first.isInSubnet(f6) || f6.first.isInSubnet(sub);
}

inline bool wg_has_ipv6(const WgConf& c) {
    if (c.vless) return false; // VLESS sunucusunun v6 desteği bilinmez: güvenli taraf (v6 reddedilir, sızmaz)
    for (const QString& a : c.addresses) if (a.contains(':')) return true;
    return false;
}

// Full mod: tüm trafik tünelden, doğrudan listedekiler tüneli atlar. sing-box 1.14.3 hedeflenir.
// "doğrulanmalı" işaretli alanlar sing-box dokümantasyonuna/gerçek çalıştırmaya karşı denetlenmeden kesin kabul edilmemeli.
inline QByteArray build_full(const WgConf& c, const ConfigOptions& o) {
    // Her girdi yeniden doğrulanır (çağıran süzmüş olsa bile); ifconfig.co ve onun ebeveyni doğrudan listede olamaz
    QStringList direct;
    for (const QString& d : sanitize_domains(o.domains)) {
        if (domain_matches(check_domain(), QStringList{ d }) || domain_matches(d, QStringList{ check_domain() })) continue;
        direct << d;
    }
    // Özgün harfler korunur, farklıysa küçük harfli kopya da eklenir: sing-box 1.14.3'te process_name eşleşmesinin büyük/küçük harf
    // duyarlılığı doğrulanmalı; iki biçim de verilirse hangisi geçerli olursa olsun eşleşir.
    QStringList procs;
    for (const QString& p : sanitize_processes(o.direct_processes)) {
        procs << p;
        const QString lo = p.toLower();
        if (lo != p && !procs.contains(lo)) procs << lo;
    }
    QStringList cidrs;
    for (const QString& x : sanitize_cidrs(o.direct_cidrs)) if (!overlaps_fakeip(x)) cidrs << x;

    const QJsonArray dom = QJsonArray::fromStringList(direct);

    // ---- DNS ----
    QJsonArray dns_rules;
    // Doğrudan alan adları sahte IP alır: uygulama 198.18.x'e bağlanır, sing-box alan adını geri bulur (sniff/ECH'ye bağlı değil)
    // ve route'ta direct-dns ile çözüp doğrudan çıkarır. Geri kalanı gerçek adrese tunnel-dns ile (tünelin içinden) çözülür.
    if (!direct.isEmpty()) dns_rules.append(QJsonObject{ { "domain_suffix", dom }, { "server", "fake" } });
    QJsonObject dns{
        { "servers", QJsonArray{
            QJsonObject{ { "type", "https" }, { "tag", "tunnel-dns" }, { "server", "1.1.1.1" }, { "detour", "wg" } },
            QJsonObject{ { "type", "https" }, { "tag", "direct-dns" }, { "server", "1.1.1.1" } },
            QJsonObject{ { "type", "https" }, { "tag", "bootstrap" }, { "server", "1.1.1.1" } },
            QJsonObject{ { "type", "fakeip" }, { "tag", "fake" }, { "inet4_range", "198.18.0.0/15" }, { "inet6_range", "fc00::/18" } } } },
        { "rules", dns_rules },
        { "final", "tunnel-dns" },
        { "strategy", "ipv4_only" },
    };

    // ---- TUN ----
    // 198.18.0.0/15 (sahte IP) asla dışlanmaz: dışlanırsa doğrudan alan adları çalışmaz.
    // DOĞRULANMALI: özel aralıklar (192.168/16 vb.) tünel dışı kalır; router/ISS DNS'i bu aralıktaysa DNS sorguları
    // tünelin dışına sızabilir (sing-box DNS'i hijack ediyorsa sızmaz). Gerçek ağda sızıntı testiyle doğrulanmadı.
    QStringList excl{ "10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16", "169.254.0.0/16",
                      "100.64.0.0/10", // tartışmalı: CGNAT/Tailscale aralığı; kullanıcı kararıyla çıkarılabilir
                      "224.0.0.0/4", "255.255.255.255/32", "fe80::/10", "ff00::/8", "fd00::/8" };
    // Sunucu IP literal ise tünel paketleri kendi içinden geçmesin (sing-box auto_detect_interface ile de korur)
    QHostAddress ep;
    if (ep.setAddress(c.host)) {
        const QString epc = ep.toString() + (ep.protocol() == QAbstractSocket::IPv6Protocol ? "/128" : "/32");
        if (!overlaps_fakeip(epc) && !excl.contains(epc)) excl << epc;
    }
    for (const QString& x : cidrs) if (!excl.contains(x)) excl << x;

    QJsonArray tun_addr{ "172.19.0.1/30", "fdfe:dcba:9876::1/126" };
    QJsonArray inbounds{
        // route_address YOK: auto_route varsayılan rotayı (0.0.0.0/0, ::/0) alır; route_exclude_address doğrudan kalanlar.
        QJsonObject{ { "type", "tun" }, { "tag", "tun-in" }, { "interface_name", "Elite Tunel" }, { "address", tun_addr },
                     { "auto_route", true }, { "strict_route", true }, { "mtu", 1400 },
                     { "stack", "mixed" }, // performans doğrulanmalı; sorun çıkarsa "gvisor"
                     { "route_exclude_address", QJsonArray::fromStringList(excl) } },
        QJsonObject{ { "type", "direct" }, { "tag", "dns-in" }, { "listen", kDnsInAddr }, { "listen_port", 53 } },
    };

    // ---- Tünel çıkışı (etiket her iki türde "wg") ----
    // Sunucu adı tünelsiz çözülsün (döngü/kilitlenme olmasın): domain_resolver = bootstrap
    QJsonArray outbounds{ QJsonObject{ { "type", "direct" }, { "tag", "direct" } } };
    QJsonArray endpoints;
    if (c.vless) {
        QJsonObject vless{ { "type", "vless" }, { "tag", "wg" }, { "server", c.host }, { "server_port", c.port }, { "uuid", c.uuid },
            { "domain_resolver", "bootstrap" },
            { "tls", QJsonObject{ { "enabled", true }, { "server_name", c.sni },
                                  { "utls", QJsonObject{ { "enabled", true }, { "fingerprint", c.fingerprint } } },
                                  { "reality", QJsonObject{ { "enabled", true }, { "public_key", c.public_key }, { "short_id", c.short_id } } } } } };
        if (!c.flow.isEmpty()) vless["flow"] = c.flow;
        outbounds.append(vless);
    } else {
        QJsonObject peer{ { "address", c.host }, { "port", c.port }, { "public_key", c.peer_key },
                          { "allowed_ips", QJsonArray{ "0.0.0.0/0", "::/0" } }, { "persistent_keepalive_interval", 25 } };
        if (!c.psk.isEmpty()) peer["pre_shared_key"] = c.psk; // sing-box 1.14.3 wireguard endpoint peers[].pre_shared_key
        QJsonObject wg{ { "type", "wireguard" }, { "tag", "wg" }, { "system", false }, { "mtu", 1420 },
                        { "address", QJsonArray::fromStringList(c.addresses) }, { "private_key", c.private_key },
                        { "peers", QJsonArray{ peer } },
                        { "domain_resolver", "bootstrap" } }; // wireguard endpoint'inde bu alan: doğrulanmalı (dial alanları)
        endpoints.append(wg);
    }

    // ---- Yönlendirme: SIRA kritik ----
    QJsonArray rules;
    rules.append(QJsonObject{ { "action", "sniff" } });
    rules.append(QJsonObject{ { "inbound", "dns-in" }, { "action", "hijack-dns" } });
    rules.append(QJsonObject{ { "protocol", "dns" }, { "action", "hijack-dns" } });
    // Windows tünel kartına atanan DNS sunucusu (172.19.0.2): oraya düşen sorgular da cevaplansın
    rules.append(QJsonObject{ { "ip_cidr", QJsonArray{ "172.19.0.2/32", "fdfe:dcba:9876::2/128" } }, { "port", 53 }, { "action", "hijack-dns" } });
    // ip_is_private: yerel ağ doğrudan. Doğrulanmalı: sing-box bu kümeye 198.18.0.0/15'i katmıyor olmalı; fc00::/18 (v6 sahte
    // aralık) fc00::/7 içinde kaldığı için v6 sahte IP kullanılırsa yanlış eşleşir. strategy ipv4_only olduğundan v6 sahte IP dağıtılmaz.
    rules.append(QJsonObject{ { "ip_is_private", true }, { "outbound", "direct" } });
    if (!procs.isEmpty()) rules.append(QJsonObject{ { "process_name", QJsonArray::fromStringList(procs) }, { "outbound", "direct" } });
    if (!cidrs.isEmpty()) rules.append(QJsonObject{ { "ip_cidr", QJsonArray::fromStringList(cidrs) }, { "outbound", "direct" } });
    if (!direct.isEmpty()) {
        // Sahte IP'den geri bulunan alan adı tünelsiz (direct-dns) çözülür, sonra doğrudan çıkar
        rules.append(QJsonObject{ { "domain_suffix", dom }, { "action", "resolve" }, { "server", "direct-dns" }, { "strategy", "ipv4_only" } });
        rules.append(QJsonObject{ { "domain_suffix", dom }, { "outbound", "direct" } });
    }
    QJsonObject route;
    if (o.geoip_tr) {
        // Yerel .srs dosyası (uzak rule-set yok). Yol sing-box çalışma klasörüne (tunnel/) göredir.
        rules.append(QJsonObject{ { "rule_set", QJsonArray{ "geoip-tr" } }, { "outbound", "direct" } });
        route["rule_set"] = QJsonArray{ QJsonObject{ { "type", "local" }, { "tag", "geoip-tr" }, { "format", "binary" }, { "path", "rules/geoip-tr.srs" } } };
    }
    // VLESS: QUIC (udp/443) tünelde sorun çıkarır, tarayıcı TCP'ye düşsün. Doğrudan kurallardan SONRA olduğu için doğrudan siteler etkilenmez.
    if (c.vless) rules.append(QJsonObject{ { "network", "udp" }, { "port", 443 }, { "action", "reject" } });
    // Tünelde IPv6 yoksa v6 trafiği sızmasın ya da takılmasın: reddet (uygulama v4'e döner)
    if (!wg_has_ipv6(c)) rules.append(QJsonObject{ { "ip_version", 6 }, { "action", "reject" } });
    route["rules"] = rules;
    route["final"] = "wg";
    route["auto_detect_interface"] = true;
    route["find_process"] = true;
    route["default_domain_resolver"] = QJsonObject{ { "server", "bootstrap" }, { "strategy", "ipv4_only" } };

    QJsonObject root{
        { "log", QJsonObject{ { "level", "warn" } } },
        { "dns", dns }, { "inbounds", inbounds }, { "outbounds", outbounds },
        { "route", route },
    };
    if (!endpoints.isEmpty()) root["endpoints"] = endpoints;
    // Sahte IP ↔ alan adı eşleşmesi diske yazılır (tünel yeniden başlayınca önbellekteki 198.18.x adresleri boşa düşmesin)
    root["experimental"] = QJsonObject{ { "cache_file", QJsonObject{ { "enabled", true }, { "path", "cache.db" }, { "store_fakeip", true } } } };
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

} // namespace detail

inline QByteArray build_singbox_config(const WgConf& c, const ConfigOptions& o) {
    return o.mod == Mod::Full ? detail::build_full(c, o) : detail::build_whitelist(c, o.domains);
}

} // namespace tunel
