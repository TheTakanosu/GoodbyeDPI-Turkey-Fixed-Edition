// Tünel saf mantığının testi (tunel_liste.h + tunel_config.h): uygulamayı açmadan, ağ/sing-box olmadan.
// Derleme ve çalıştırma: test\calistir.cmd (Qt6Core + Qt6Network gerekir)
#include "../src/tunel_config.h"
#include "../src/nrpt_betik.h"
#include "../src/dns_sahip.h"
#include "../src/dns_dogrula.h"
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <cstdio>

using namespace tunel;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("  BASARISIZ: %s (satir %d)\n", #cond, __LINE__); ++failures; } } while (0)

static const QString KEY = "PRIVKEY_SECRET_MARKER_0123456789abcdefg=";

static WgConf sample_wg(const QString& host = "198.51.100.9", const QStringList& addrs = { "10.2.0.2/32" }) {
    WgConf c; c.ok = true; c.private_key = KEY; c.peer_key = "PEERKEY_PUBLIC_0123456789abcdefghijklmn="; c.host = host; c.port = 51820;
    c.addresses = addrs; c.name = "test";
    return c;
}
static WgConf sample_vless() {
    WgConf c; c.ok = true; c.vless = true; c.uuid = "11111111-2222-3333-4444-555555555555"; c.host = "vpn.example.org"; c.port = 443;
    c.sni = "www.microsoft.com"; c.flow = "xtls-rprx-vision"; c.fingerprint = "chrome";
    c.public_key = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQ"; c.short_id = "0123abcd";
    return c;
}

static QJsonObject obj(const QByteArray& b) { return QJsonDocument::fromJson(b).object(); }
static bool arr_has(const QJsonArray& a, const QString& s) { for (const QJsonValue& v : a) if (v.toString() == s) return true; return false; }
// Anahtarı olan ilk kuralın dizini (start'tan itibaren), yoksa -1
static int find_rule(const QJsonArray& rules, const QString& key, int start = 0) {
    for (int i = start; i < rules.size(); ++i) if (rules[i].toObject().contains(key)) return i;
    return -1;
}
static int find_action(const QJsonArray& rules, const QString& action, int start = 0) {
    for (int i = start; i < rules.size(); ++i) if (rules[i].toObject().value("action").toString() == action) return i;
    return -1;
}

// Eski TheTakanosu_Elite.cpp build_singbox_config(const WgConf&, const QStringList&) fonksiyonunun BİREBİR kopyası (regresyon referansı).
static QByteArray ref_whitelist(const WgConf& c, const QStringList& domains) {
    const QJsonArray dom = QJsonArray::fromStringList(domains);
    QJsonObject dns{
        { "servers", QJsonArray{
            QJsonObject{ { "type", "fakeip" }, { "tag", "fake" }, { "inet4_range", "198.18.0.0/15" }, { "inet6_range", "fc00::/18" } },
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
        QJsonObject{ { "type", "direct" }, { "tag", "dns-in" }, { "listen", "127.0.0.53" }, { "listen_port", 53 } },
    };
    QJsonObject peer{ { "address", c.host }, { "port", c.port }, { "public_key", c.peer_key },
                      { "allowed_ips", QJsonArray{ "0.0.0.0/0", "::/0" } }, { "persistent_keepalive_interval", 25 } };
    QJsonObject wg{ { "type", "wireguard" }, { "tag", "wg" }, { "system", false }, { "mtu", 1420 },
                    { "address", QJsonArray::fromStringList(c.addresses) }, { "private_key", c.private_key },
                    { "peers", QJsonArray{ peer } } };
    QJsonObject route{
        { "rules", QJsonArray{
            QJsonObject{ { "inbound", "dns-in" }, { "action", "hijack-dns" } },
            QJsonObject{ { "ip_cidr", QJsonArray{ "172.19.0.2/32", "fdfe:dcba:9876::2/128" } }, { "port", 53 }, { "action", "hijack-dns" } },
            QJsonObject{ { "process_name", QJsonArray{ "yt-dlp.exe", "mpv.exe", "ffmpeg.exe" } }, { "outbound", "direct" } },
            QJsonObject{ { "domain_suffix", dom }, { "action", "resolve" }, { "server", "tunnel-dns" }, { "strategy", "ipv4_only" } },
            QJsonObject{ { "domain_suffix", dom }, { "outbound", "wg" } } } },
        { "final", "direct" },
        { "auto_detect_interface", true },
        { "find_process", true },
        { "default_domain_resolver", "tunnel-dns" },
    };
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
    root["experimental"] = QJsonObject{ { "cache_file", QJsonObject{ { "enabled", true }, { "path", "cache.db" }, { "store_fakeip", true } } } };
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);

    std::printf("1) parse_mod / mod_to_string\n");
    CHECK(parse_mod("") == Mod::Whitelist);
    CHECK(parse_mod("x") == Mod::Whitelist);
    CHECK(parse_mod("whitelist") == Mod::Whitelist);
    CHECK(parse_mod("full") == Mod::Full);
    CHECK(parse_mod("FULL") == Mod::Full);   // büyük/küçük harf duyarsız
    CHECK(parse_mod(" Full ") == Mod::Full);
    CHECK(parse_mod("fullx") == Mod::Whitelist);
    CHECK(mod_to_string(Mod::Full) == "full");
    CHECK(mod_to_string(Mod::Whitelist) == "whitelist");
    CHECK(parse_mod(mod_to_string(Mod::Full)) == Mod::Full);

    std::printf("2) domain_matches\n");
    CHECK(domain_matches("youtube.com", { "youtube.com" }));
    CHECK(domain_matches("www.youtube.com", { "youtube.com" }));
    CHECK(domain_matches("a.b.youtube.com", { "youtube.com" }));
    CHECK(!domain_matches("notyoutube.com", { "youtube.com" }));
    CHECK(!domain_matches("youtube.com.evil.org", { "youtube.com" }));
    CHECK(!domain_matches("youtube.com", { "www.youtube.com" })); // ebeveyn, alt alan girdisini kapsamaz
    CHECK(domain_matches("YouTube.COM", { "youtube.com" }));
    CHECK(domain_matches("youtube.com.", { "youtube.com" }));
    CHECK(domain_matches("  cdn.YouTube.com. ", { "x.org", "YOUTUBE.com" }));
    CHECK(!domain_matches("", { "youtube.com" }));
    CHECK(!domain_matches("youtube.com", {}));
    CHECK(domain_matches("foo.tr", { "tr" }));
    CHECK(!domain_matches("footr", { "tr" }));

    std::printf("3) normalize_domain_input\n");
    CHECK(normalize_domain_input("https://WWW.Example.com/path?x=1#y") == "example.com");
    CHECK(normalize_domain_input("http://sub.example.com") == "sub.example.com");
    CHECK(normalize_domain_input("example.com.") == "example.com");
    CHECK(normalize_domain_input("  www.example.com/ ") == "example.com");
    CHECK(normalize_domain_input("example.com?x=1") == "example.com");
    CHECK(normalize_domain_input("") == "");

    std::printf("4) sanitize_domains\n");
    {
        const QStringList r = sanitize_domains({ "Discord.com", "discord.com", "discord.com.", " a.org ", "a.com\";calc", "10.0.0.11",
                                                 "1.2.3.4", "foo.123", "tr", "TR", "com", "-a.com", "bad domain.com", "", "x.com;rm", "::1", "http://a.com" });
        CHECK(r == QStringList({ "discord.com", "a.org", "tr" }));
    }
    CHECK(!sanitize_domains({ "10.0.0.11" }).contains("10.0.0.11"));
    CHECK(sanitize_domains({ "xn--bcher-kva.com" }) == QStringList({ "xn--bcher-kva.com" }));
    CHECK(sanitize_domains({ "a1.com", "b.c1" }) == QStringList({ "a1.com", "b.c1" })); // rakam içeren ama tamamı rakam olmayan TLD ok
    {
        QStringList big;
        for (int i = 0; i < 5000; ++i) big << QString("site%1.example.com").arg(i);
        CHECK(sanitize_domains(big).size() == 2000);
        CHECK(sanitize_domains(big, 10).size() == 10);
        CHECK(sanitize_domains(big).first() == "site0.example.com"); // sıra korunur
    }
    {
        const QStringList def = default_direct_domains();
        CHECK(def.contains("tr"));
        CHECK(def.contains("discord.com") && def.contains("ipinfo.io") && def.contains("akbank.com"));
        CHECK(!def.contains("ifconfig.co"));
        CHECK(sanitize_domains(def) == def); // varsayılan liste kendi süzgecinden aynen geçmeli (tr dahil)
    }

    std::printf("5) sanitize_processes\n");
    {
        const QStringList r = sanitize_processes({ "yt-dlp.exe", "YT-DLP.EXE", "Discord.exe", "..\\evil.exe", "C:\\x\\a.exe", "a.exe;calc",
                                                   "x.txt", "my game.exe", ".exe", "", QString(65, 'a') + ".exe", "a'b.exe" });
        CHECK(r == QStringList({ "yt-dlp.exe", "Discord.exe", "my game.exe" }));
    }

    std::printf("6) sanitize_cidrs\n");
    CHECK(sanitize_cidrs({ "10.0.0.0/8" }) == QStringList({ "10.0.0.0/8" }));
    CHECK(sanitize_cidrs({ "10.1.2.3/8" }) == QStringList({ "10.0.0.0/8" }));  // ağ adresine indirgenir
    CHECK(sanitize_cidrs({ "1.2.3.4" }) == QStringList({ "1.2.3.4/32" }));
    CHECK(sanitize_cidrs({ "203.0.113.0/24", "203.0.113.77/24" }) == QStringList({ "203.0.113.0/24" })); // tekrar
    CHECK(sanitize_cidrs({ "2001:db8::1/32" }) == QStringList({ "2001:db8::/32" }));
    CHECK(sanitize_cidrs({ "0.0.0.0/0", "1.2.3.4/33", "300.1.1.1/8", "1.2/16", "a.com", "1.2.3.4/8;calc", "1.2.3.4/", "/8", "::/0", "", "1.2.3.4/-1", "fe80::1%eth0/10" }).isEmpty());

    std::printf("7) filter_engine_list: whitelist (mevcut davranis)\n");
    {
        const QStringList lines = { "youtube.com", "www.youtube.com", "notyoutube.com", "discord.com", "ifconfig.co", "api.ifconfig.co", "vpn.example.org", "other.net" };
        const QStringList r = filter_engine_list(lines, Mod::Whitelist, { "youtube.com" }, { "discord.com" }, { "vpn.example.org" });
        CHECK(r == QStringList({ "notyoutube.com", "discord.com", "other.net" }));
        // eski davranış: tünel listesi + ifconfig.co çıkar, başka hiçbir şey çıkmaz; doğrudan liste whitelist'te etkisiz
        const QStringList r2 = filter_engine_list(lines, Mod::Whitelist, {}, { "discord.com" }, {});
        CHECK(r2 == QStringList({ "youtube.com", "www.youtube.com", "notyoutube.com", "discord.com", "vpn.example.org", "other.net" }));
    }

    std::printf("8) filter_engine_list: full\n");
    {
        const QStringList lines = { "discord.com", "cdn.discord.com", "notdiscord.com", "youtube.com", "foo.tr", "tr", "cdn.discord.com.evil.org", "ifconfig.co", "vpn.example.org", "" };
        const QStringList direct = { "discord.com", "tr", "ifconfig.co", "vpn.example.org" };
        const QStringList r = filter_engine_list(lines, Mod::Full, { "youtube.com" }, direct, { "vpn.example.org" });
        // yalnız doğrudan listeyle kesişenler; ifconfig.co (listede olsa bile) ve extra_exclude çıkar
        CHECK(r == QStringList({ "discord.com", "cdn.discord.com", "foo.tr", "tr" }));
        // ebeveyn/alt alan asimetrisi: doğrudan girdi alt alan ise ebeveyn satır atılır, alt alan satırı kalır
        const QStringList r2 = filter_engine_list({ "discord.com", "cdn.discord.com", "a.cdn.discord.com" }, Mod::Full, {}, { "cdn.discord.com" }, {});
        CHECK(r2 == QStringList({ "cdn.discord.com", "a.cdn.discord.com" }));
        // boş doğrudan liste -> boş sonuç
        CHECK(filter_engine_list(lines, Mod::Full, {}, {}, {}).isEmpty());
        // tünel listesi full modda süzmeye girmez
        CHECK(filter_engine_list({ "youtube.com" }, Mod::Full, { "youtube.com" }, { "youtube.com" }, {}) == QStringList({ "youtube.com" }));
    }

    std::printf("9) build_singbox_config: whitelist regresyonu (eski cikti ile anlamsal esitlik)\n");
    {
        const QStringList doms = { "youtube.com", "instagram.com", "ifconfig.co" };
        ConfigOptions o; o.mod = Mod::Whitelist; o.domains = doms;
        o.direct_processes = { "Discord.exe" }; o.direct_cidrs = { "10.9.0.0/16" }; o.geoip_tr = true; o.killswitch = true; // whitelist'te etkisiz
        const WgConf wg = sample_wg();
        CHECK(obj(build_singbox_config(wg, o)) == obj(ref_whitelist(wg, doms)));
        CHECK(build_singbox_config(wg, o) == ref_whitelist(wg, doms)); // bayt düzeyinde de aynı
        const WgConf vl = sample_vless();
        CHECK(obj(build_singbox_config(vl, o)) == obj(ref_whitelist(vl, doms)));
        // alan adı süzgeci whitelist dalında uygulanmaz (eski davranış: çağıran ne verirse o)
        ConfigOptions o2; o2.domains = { "a.com" };
        const QJsonObject j = obj(build_singbox_config(wg, o2));
        CHECK(j["route"].toObject()["final"].toString() == "direct");
        CHECK(j["inbounds"].toArray()[0].toObject().contains("route_address"));
        CHECK(!j["inbounds"].toArray()[0].toObject()["strict_route"].toBool());
        CHECK(!j["route"].toObject().contains("rule_set"));
        // özel anahtar yalnız endpoint içinde, bir kez
        const QByteArray raw = build_singbox_config(wg, o2);
        CHECK(raw.count(KEY.toUtf8()) == 1);
        CHECK(j["endpoints"].toArray()[0].toObject()["private_key"].toString() == KEY);
        CHECK(build_singbox_config(vl, o2).count(KEY.toUtf8()) == 0);
    }

    std::printf("10) build_singbox_config: full (WireGuard)\n");
    {
        ConfigOptions o; o.mod = Mod::Full;
        o.domains = { "discord.com", "tr", "ifconfig.co", "a.com\";calc", "10.0.0.11" };
        o.direct_processes = { "Discord.exe", "bad;.exe", "yt-dlp.exe" };
        o.direct_cidrs = { "203.0.113.0/24", "198.18.5.0/24", "198.0.0.0/8", "8.8.8.8/32", "garbage" };
        o.geoip_tr = true;
        const WgConf wg = sample_wg("198.51.100.9", { "10.2.0.2/32" });
        const QByteArray raw = build_singbox_config(wg, o);
        const QJsonObject j = obj(raw);
        CHECK(!j.isEmpty());
        const QJsonObject route = j["route"].toObject();
        const QJsonArray rules = route["rules"].toArray();
        CHECK(route["final"].toString() == "wg");
        CHECK(route["auto_detect_interface"].toBool());
        CHECK(route["find_process"].toBool());
        CHECK(route["default_domain_resolver"].toObject()["server"].toString() == "bootstrap");

        // kural sırası
        CHECK(rules[0].toObject()["action"].toString() == "sniff");
        CHECK(rules[1].toObject()["inbound"].toString() == "dns-in" && rules[1].toObject()["action"].toString() == "hijack-dns");
        CHECK(rules[2].toObject()["protocol"].toString() == "dns" && rules[2].toObject()["action"].toString() == "hijack-dns");
        CHECK(arr_has(rules[3].toObject()["ip_cidr"].toArray(), "172.19.0.2/32") && rules[3].toObject()["port"].toInt() == 53);
        const int i_priv = find_rule(rules, "ip_is_private");
        const int i_proc = find_rule(rules, "process_name");
        int i_cidr = -1;
        for (int i = 4; i < rules.size(); ++i) if (rules[i].toObject().contains("ip_cidr")) { i_cidr = i; break; }
        const int i_res = find_action(rules, "resolve");
        const int i_dom = find_rule(rules, "domain_suffix", i_res + 1);
        const int i_set = find_rule(rules, "rule_set");
        const int i_v6 = find_rule(rules, "ip_version");
        CHECK(i_priv == 4);
        CHECK(i_proc > i_priv && i_cidr > i_proc && i_res > i_cidr && i_dom == i_res + 1 && i_set > i_dom && i_v6 > i_set);
        CHECK(i_v6 == rules.size() - 1);
        CHECK(rules[i_dom].toObject()["outbound"].toString() == "direct");
        CHECK(rules[i_res].toObject()["server"].toString() == "direct-dns");
        CHECK(find_rule(rules, "network") == -1); // udp/443 reddi yalnız VLESS'te
        const QJsonArray dd = rules[i_res].toObject()["domain_suffix"].toArray();
        CHECK(dd.size() == 2 && arr_has(dd, "discord.com") && arr_has(dd, "tr"));
        CHECK(!arr_has(dd, "ifconfig.co"));
        CHECK(!raw.contains("calc") && !raw.contains("10.0.0.11") && !raw.contains("bad;"));
        const QJsonArray procs = rules[i_proc].toObject()["process_name"].toArray();
        CHECK(procs.size() == 3 && arr_has(procs, "Discord.exe") && arr_has(procs, "discord.exe") && arr_has(procs, "yt-dlp.exe")); // küçük harfli kopya yalnız farklıysa eklenir
        const QJsonArray ucidr = rules[i_cidr].toObject()["ip_cidr"].toArray();
        CHECK(arr_has(ucidr, "203.0.113.0/24") && arr_has(ucidr, "8.8.8.8/32"));
        CHECK(!arr_has(ucidr, "198.18.5.0/24") && !arr_has(ucidr, "198.0.0.0/8")); // sahte IP aralığıyla çakışanlar atılır
        const QJsonObject rs = route["rule_set"].toArray()[0].toObject();
        CHECK(rs["type"].toString() == "local" && rs["tag"].toString() == "geoip-tr" && rs["path"].toString().endsWith("geoip-tr.srs"));
        CHECK(!raw.contains("http://") && !raw.contains("\"remote\"")); // uzak rule-set yok

        // TUN
        const QJsonObject tun = j["inbounds"].toArray()[0].toObject();
        CHECK(!tun.contains("route_address"));
        CHECK(tun["strict_route"].toBool() && tun["auto_route"].toBool());
        CHECK(tun["mtu"].toInt() == 1400);
        CHECK(tun["stack"].toString() == "mixed");
        const QJsonArray ex = tun["route_exclude_address"].toArray();
        CHECK(arr_has(ex, "10.0.0.0/8") && arr_has(ex, "192.168.0.0/16") && arr_has(ex, "224.0.0.0/4") && arr_has(ex, "fe80::/10"));
        CHECK(arr_has(ex, "198.51.100.9/32"));        // endpoint IP literal -> dışlanır
        CHECK(arr_has(ex, "203.0.113.0/24") && arr_has(ex, "8.8.8.8/32"));
        bool fake_excluded = false;
        for (const QJsonValue& v : ex) if (v.toString().startsWith("198.18.") || v.toString().startsWith("fc00:") || v.toString() == "198.0.0.0/8") fake_excluded = true;
        CHECK(!fake_excluded); // 198.18.0.0/15 ASLA dışlanmaz
        CHECK(j["inbounds"].toArray()[1].toObject()["listen"].toString() == "127.0.0.53");

        // DNS
        const QJsonObject dns = j["dns"].toObject();
        CHECK(dns["final"].toString() == "tunnel-dns" && dns["strategy"].toString() == "ipv4_only");
        QStringList tags;
        for (const QJsonValue& v : dns["servers"].toArray()) tags << v.toObject()["tag"].toString();
        CHECK(tags == QStringList({ "tunnel-dns", "direct-dns", "bootstrap", "fake" }));
        CHECK(dns["servers"].toArray()[0].toObject()["detour"].toString() == "wg");
        CHECK(!dns["servers"].toArray()[1].toObject().contains("detour") && !dns["servers"].toArray()[2].toObject().contains("detour"));
        CHECK(dns["rules"].toArray().size() == 1 && dns["rules"].toArray()[0].toObject()["server"].toString() == "fake");

        // endpoint + özel anahtar
        CHECK(raw.count(KEY.toUtf8()) == 1);
        const QJsonObject ep = j["endpoints"].toArray()[0].toObject();
        CHECK(ep["private_key"].toString() == KEY && ep["tag"].toString() == "wg" && ep["domain_resolver"].toString() == "bootstrap");
        CHECK(j["experimental"].toObject()["cache_file"].toObject()["store_fakeip"].toBool());
    }

    std::printf("11) build_singbox_config: full, uc durumlar\n");
    {
        // geoip kapalı, süreç/cidr yok, domain adı IP olmayan endpoint, IPv6 adresli WG
        ConfigOptions o; o.mod = Mod::Full; o.domains = { "discord.com" };
        const WgConf wg = sample_wg("vpn.example.net", { "10.2.0.2/32", "fd00:1::2/128" });
        const QJsonObject j = obj(build_singbox_config(wg, o));
        const QJsonObject route = j["route"].toObject();
        const QJsonArray rules = route["rules"].toArray();
        CHECK(!route.contains("rule_set"));
        CHECK(find_rule(rules, "rule_set") == -1 && find_rule(rules, "process_name") == -1);
        CHECK(find_rule(rules, "ip_version") == -1); // tünelde IPv6 var: v6 reddedilmez
        const QJsonArray ex = j["inbounds"].toArray()[0].toObject()["route_exclude_address"].toArray();
        CHECK(ex.size() == 10); // yalnız sabit liste, endpoint alan adı olduğu için /32 eklenmez
        // boş doğrudan liste: alan adı kuralı ve DNS kuralı yok, yine de geçerli ve her şey tünelden
        ConfigOptions e; e.mod = Mod::Full; e.domains = { "ifconfig.co", "co" };
        const QJsonObject je = obj(build_singbox_config(wg, e));
        CHECK(je["dns"].toObject()["rules"].toArray().isEmpty());
        CHECK(find_rule(je["route"].toObject()["rules"].toArray(), "domain_suffix") == -1);
        CHECK(je["route"].toObject()["final"].toString() == "wg");
        // IPv6 endpoint literal -> /128
        const QJsonObject j6 = obj(build_singbox_config(sample_wg("2001:db8::7"), o));
        CHECK(arr_has(j6["inbounds"].toArray()[0].toObject()["route_exclude_address"].toArray(), "2001:db8::7/128"));
    }

    std::printf("12) build_singbox_config: full (VLESS Reality)\n");
    {
        ConfigOptions o; o.mod = Mod::Full; o.domains = { "discord.com" }; o.direct_cidrs = { "203.0.113.0/24" };
        const WgConf vl = sample_vless();
        const QByteArray raw = build_singbox_config(vl, o);
        const QJsonObject j = obj(raw);
        CHECK(!j.contains("endpoints"));
        const QJsonObject out = j["outbounds"].toArray()[1].toObject();
        CHECK(out["type"].toString() == "vless" && out["tag"].toString() == "wg" && out["domain_resolver"].toString() == "bootstrap");
        CHECK(out["flow"].toString() == "xtls-rprx-vision");
        CHECK(!raw.contains(KEY.toUtf8()) && !raw.contains("private_key"));
        const QJsonArray rules = j["route"].toObject()["rules"].toArray();
        const int i_udp = find_rule(rules, "network");
        const int i_dom = find_action(rules, "resolve");
        const int i_v6 = find_rule(rules, "ip_version");
        CHECK(i_udp > i_dom && i_v6 > i_udp); // udp/443 reddi doğrudan kurallardan sonra
        CHECK(rules[i_udp].toObject()["network"].toString() == "udp" && rules[i_udp].toObject()["port"].toInt() == 443 && rules[i_udp].toObject()["action"].toString() == "reject");
        CHECK(j["route"].toObject()["final"].toString() == "wg");
        // vless sunucusu alan adı: /32 dışlama eklenmez
        CHECK(!arr_has(j["inbounds"].toArray()[0].toObject()["route_exclude_address"].toArray(), "vpn.example.org/32"));
    }

    std::printf("13) parse_vless_url / parse_wg_conf (cpp'den birebir tasinan)\n");
    {
        const WgConf c = parse_vless_url("vless://11111111-2222-3333-4444-555555555555@vpn.example.org:8443?security=reality&sni=www.microsoft.com&pbk=abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQ&sid=0123abcd&flow=xtls-rprx-vision&fp=firefox#Ev%20Sunucu");
        CHECK(c.ok && c.vless && c.host == "vpn.example.org" && c.port == 8443 && c.sni == "www.microsoft.com" && c.fingerprint == "firefox" && c.name == "Ev Sunucu");
        CHECK(!parse_vless_url("https://x.com").ok);
        CHECK(!parse_vless_url("vless://11111111-2222-3333-4444-555555555555@h.com:443?security=tls").ok);
        QTemporaryDir tmp;
        const QString p = tmp.path() + "/a.conf";
        { QFile f(p); f.open(QIODevice::WriteOnly); f.write(
            "[Interface]\nPrivateKey = " + KEY.toUtf8() + "\nAddress = 10.2.0.2/32, fd00::2/128\n[Peer]\n# NL-FREE#15\nPublicKey = PEERKEY_PUBLIC_0123456789abcdefghijklmn=\nEndpoint = 198.51.100.9:51820\n"); }
        // anahtar deseni gerçek base64 ister; örnek değerler desene uymaz, bu yüzden yalnız alan ayrıştırma ve hata yolu denetlenir
        const WgConf w = parse_wg_conf(p);
        CHECK(w.host == "198.51.100.9" && w.port == 51820 && w.addresses.size() == 2 && w.name == "NL-FREE#15");
        CHECK(!parse_wg_conf(tmp.path() + "/yok.conf").ok);
    }

    std::printf("12) WireGuard PresharedKey + DNS adresleri\n");
    {
        const QByteArray k_priv = QByteArray(32, '\x01').toBase64(), k_pub = QByteArray(32, '\x02').toBase64(), k_psk = QByteArray(32, '\x03').toBase64();
        QTemporaryDir tmp;
        auto parse_with = [&](const QByteArray& psk_line) {
            const QString p = tmp.path() + "/psk.conf";
            QFile f(p); f.open(QIODevice::WriteOnly | QIODevice::Truncate);
            f.write("[Interface]\nPrivateKey = " + k_priv + "\nAddress = 10.2.0.2/32\n[Peer]\nPublicKey = " + k_pub + "\n" + psk_line + "Endpoint = 198.51.100.9:51820\n");
            f.close();
            return parse_wg_conf(p);
        };
        const WgConf none = parse_with("");
        CHECK(none.ok && none.psk.isEmpty());
        const WgConf with = parse_with("PresharedKey = " + k_psk + "\n");
        CHECK(with.ok && with.psk == QString::fromLatin1(k_psk));
        CHECK(!parse_with("PresharedKey = abc\n").ok);                                        // base64 degil / kisa
        CHECK(!parse_with("PresharedKey = " + QByteArray(16, '\x03').toBase64() + "\n").ok);   // gecerli base64 ama 16 bayt
        CHECK(!parse_with("PresharedKey = " + k_psk.left(43) + "!\n").ok);                     // gecersiz karakter
        // sing-box 1.14.3: endpoints[0].peers[0].pre_shared_key; PSK yoksa alan hic yazilmaz
        ConfigOptions o; o.mod = Mod::Whitelist; o.domains = { "a.com" };
        const QJsonObject pj = obj(build_singbox_config(with, o))["endpoints"].toArray()[0].toObject()["peers"].toArray()[0].toObject();
        CHECK(pj["pre_shared_key"].toString() == QString::fromLatin1(k_psk));
        const QJsonObject nj = obj(build_singbox_config(none, o))["endpoints"].toArray()[0].toObject()["peers"].toArray()[0].toObject();
        CHECK(!nj.contains("pre_shared_key"));
        ConfigOptions of; of.mod = Mod::Full;
        const QJsonObject fj = obj(build_singbox_config(with, of))["endpoints"].toArray()[0].toObject()["peers"].toArray()[0].toObject();
        CHECK(fj["pre_shared_key"].toString() == QString::fromLatin1(k_psk));
        // DNS adresleri: dns-in .53, fail-closed .54 (birbirinden farkli)
        CHECK(QString(kDnsInAddr) == "127.0.0.53" && QString(kFailClosedAddr) == "127.0.0.54" && QString(kDnsInAddr) != QString(kFailClosedAddr));
        CHECK(valid_wg_key(QString::fromLatin1(k_psk)) && !valid_wg_key("x"));
    }

    std::printf("14) nrpt_script (ks_addr, kip, whitelist)\n");
    {
        // etiketli kurallar her zaman önce silinir, Clear-DnsClientCache ile biter
        const QString clr = nrpt_script({});
        CHECK(clr.contains("Remove-DnsClientNrptRule") && clr.contains(kNrptComment) && clr.contains("Clear-DnsClientCache"));
        // çıkış kodu sözleşmesi: hata = 1 (Stop + catch), başarı = açıkça 0; önbellek temizleme hatası kuralları başarısız saymaz
        CHECK(clr.startsWith("$ErrorActionPreference='Stop'; try {") && clr.endsWith("} catch { exit 1 }; exit 0"));
        CHECK(clr.contains("Clear-DnsClientCache -ErrorAction SilentlyContinue"));
        // sonuç doğrulaması: temizlikte 0 kural, kill-switch'te 1 (ad alanı '.' + adres), whitelist'te alan adı sayısı kadar
        CHECK(clr.contains("$v.Count -ne 0"));
        CHECK(nrpt_script({}, true, true).contains("$v.Count -ne 1") && nrpt_script({}, true, true).contains("$v[0].NameServers -contains '127.0.0.54'"));
        CHECK(nrpt_script({ "a.com", "b.com" }).contains("$v.Count -ne 2") && nrpt_script({ "a.com'; calc; '" }).contains("$v.Count -ne 0"));
        CHECK(nrpt_script({ "youtube.com" }).startsWith("$ErrorActionPreference='Stop'; try {") && nrpt_script({}, true, true).endsWith("} catch { exit 1 }; exit 0"));
        CHECK(!clr.contains("Add-DnsClientNrptRule"));
        // full + kill-switch kapalı: yalnız temizlik
        CHECK(!nrpt_script({}, true, false).contains("Add-DnsClientNrptRule"));
        // full + kill-switch: varsayılan .54, açıkça verilirse .53
        const QString ks54 = nrpt_script({}, true, true);
        CHECK(ks54.contains("-Namespace '.' -NameServers '127.0.0.54'") && !ks54.contains("127.0.0.53"));
        const QString ks53 = nrpt_script({}, true, true, kDnsInAddr);
        CHECK(ks53.contains("-Namespace '.' -NameServers '127.0.0.53'") && !ks53.contains("127.0.0.54"));
        CHECK(ks54.count("Add-DnsClientNrptRule") == 1 && ks53.count("Add-DnsClientNrptRule") == 1);
        // catch-all tespiti (.54 tutucusu): betik metninden değil nrpt_script parametrelerinden (full && killswitch) türetilir;
        // türetilen değer üretilen betiğin gerçekte '.' ad alanı kuralı eklemesiyle tutarlı olmalı (alan adı kuralları ve salt temizlik sayılmaz)
        CHECK(nrpt_adds_catchall(true, true) && !nrpt_adds_catchall(true, false) && !nrpt_adds_catchall(false, true) && !nrpt_adds_catchall(false, false));
        for (int f = 0; f < 2; ++f)
            for (int k = 0; k < 2; ++k) {
                const QString sc = nrpt_script(f ? QStringList() : QStringList{ "youtube.com" }, f != 0, k != 0);
                CHECK(nrpt_adds_catchall(f != 0, k != 0) == sc.contains("-Namespace '.' -NameServers"));
            }
        CHECK(ks53.contains("-Namespace '.' -NameServers") && !clr.contains("-Namespace '.' -NameServers"));
        CHECK(ks54.indexOf("Remove-DnsClientNrptRule") > ks54.indexOf("Add-DnsClientNrptRule")); // kill-switch: önce ekle, sonra eski kuralları sil
        CHECK(ks54.contains("$old=@(Get-DnsClientNrptRule") && ks54.contains("$old | ForEach-Object { Remove-DnsClientNrptRule")); // yalnız eski anlık görüntü silinir
        { const QString w1 = nrpt_script({ "a.com" }); CHECK(w1.indexOf("Remove-DnsClientNrptRule") < w1.indexOf("Add-DnsClientNrptRule")); } // whitelist: sil-sonra-ekle
        // full modda alan adı kuralı yok, kart DNS sıfırlama yok
        const QString fd = nrpt_script({ "youtube.com" }, true, true);
        CHECK(!fd.contains("youtube.com") && !fd.contains("Set-DnsClientServerAddress"));
        // whitelist: geçerli alan adı .53'e, geçersiz alan adı betiğe hiç girmez
        const QString wl = nrpt_script({ "youtube.com", "a.com'; calc; '", "bad domain.com" });
        CHECK(wl.contains("-Namespace '.youtube.com','youtube.com' -NameServers '127.0.0.53'") && wl.count("Add-DnsClientNrptRule") == 1);
        CHECK(!wl.contains("calc") && !wl.contains("bad domain") && wl.contains("Set-DnsClientServerAddress"));
    }

    std::printf("15) dns_sahip: loopback_owner_pids karar mantigi\n");
    {
        using dns_sahip::SockRow;
        // ağ bayt sırası (little-endian ana makine): 127.0.0.53 -> 0x3500007F, 127.0.0.54 -> 0x3600007F, port 53 -> 0x3500
        const uint32_t A53 = 0x3500007Fu, A54 = 0x3600007Fu, ANY = 0u;
        const uint16_t P53 = 0x3500;
        const std::vector<SockRow> rows = {
            { A53, 0x3500, 100 }, { A54, 0x3500, 200 }, { ANY, 0x3500, 300 },  // .53, .54, 0.0.0.0:53
            { A53, 0x5000, 400 },                                                  // başka port
            { 0x0100007Fu, 0x3500, 500 },                                          // 127.0.0.1:53 (alakasız adres)
            { A53, 0xABCD3500u, 600 },                                             // üst 16 bit yok sayılır
        };
        CHECK(dns_sahip::owner_pids(rows, A53, P53) == std::vector<uint32_t>({ 100, 300, 600 }));
        CHECK(dns_sahip::owner_pids(rows, A54, P53) == std::vector<uint32_t>({ 200, 300 }));
        CHECK(dns_sahip::owner_pids({}, A53, P53).empty());
        // sahiplik: yalnız beklenen PID; yabancı PID, 0.0.0.0 yabancısı, tablo okunamadı, UDP kaydı yok -> reddedilir
        CHECK(dns_sahip::owned_only_by({ 100 }, true, {}, true, 100));
        CHECK(dns_sahip::owned_only_by({ 100, 100 }, true, { 100 }, true, 100));
        CHECK(!dns_sahip::owned_only_by({ 100, 300 }, true, {}, true, 100));      // 0.0.0.0'da yabancı dinleyici (Docker/Hyper-V gibi)
        CHECK(!dns_sahip::owned_only_by({ 100 }, true, { 300 }, true, 100));      // TCP'de yabancı
        CHECK(!dns_sahip::owned_only_by({}, true, {}, true, 100));                 // kimse yok
        CHECK(!dns_sahip::owned_only_by({ 100 }, false, {}, true, 100));           // UDP tablosu okunamadı
        CHECK(!dns_sahip::owned_only_by({ 100 }, true, { 100 }, false, 100));      // TCP tablosu okunamadı
    }

    // DNS doğrulayıcıları: sondaki/ortadaki satır sonu (netsh satır enjeksiyonu) reddedilir
    {
        CHECK(dns_dogrula::safe_ip("1.1.1.1"));
        CHECK(dns_dogrula::safe_ip("2606:4700:4700::1111"));
        CHECK(!dns_dogrula::safe_ip("1.1.1.1\n"));
        CHECK(!dns_dogrula::safe_ip("1.1.1.1\r"));
        CHECK(!dns_dogrula::safe_ip("1.1.1.1\nprimary"));
        CHECK(!dns_dogrula::safe_ip("fe80::1\n"));
        CHECK(dns_dogrula::safe_ip_list("1.1.1.1\nprimary").isEmpty());
        CHECK(dns_dogrula::safe_ip_list("1.1.1.1\n").isEmpty());
        CHECK(dns_dogrula::safe_ip_list("1.1.1.1, 1.0.0.1;9.9.9.9") == QStringList({ "1.1.1.1", "1.0.0.1", "9.9.9.9" }));
        // NOT: "bad" yalnız onaltılık harflerden oluştuğu için safe_ip'i geçer; geçersiz parça olarak "xyz;name" (onaltılık olmayan harfler) kullanılır
        CHECK(dns_dogrula::safe_ip_list("1.1.1.1 xyz;name 8.8.8.8") == QStringList({ "1.1.1.1", "8.8.8.8" }));
    }

    std::printf(failures == 0 ?"\nTUM TESTLER GECTI\n" : "\n%d TEST BASARISIZ\n", failures);
    return failures == 0 ? 0 : 1;
}
