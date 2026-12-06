#pragma once
// Fail-closed durumda (tam mod + kill-switch) NRPT catch-all kuralı '.' -> 127.0.0.54'e gider (tunel::kFailClosedAddr).
// Windows'ta 53 gibi düşük portlar ayrıcalıklı değildir: standart bir kullanıcı sahipsiz bir loopback adresini bağlayıp tüm DNS
// sorgularını ele geçirebilirdi. Bu sınıf adresi SO_EXCLUSIVEADDRUSE ile kendisi tutar (başkası, SO_REUSEADDR ile bile, bağlanamaz)
// ve hiçbir sorguya yanıt vermez: UDP'yi okumaz, TCP'yi dinlemez (bağlantı reddedilir). Sonuç "DNS kesik", ama sahipsiz değil.
// .54 tam mod + kill-switch süresince HİÇ bırakılmaz (sing-box'ın dinlediği .53'ten ayrı olduğu için bırakma/bind yarışı yoktur).
// NRPT, sing-box'ın .53'ü gerçekten tuttuğu sahip PID ile doğrulanınca .53'e çevrilir (bkz. loopback_owner_pids).
// Bu başlık winsock2.h içerir: windows.h'den ÖNCE eklenmelidir (TheTakanosu_Elite.cpp'nin ilk satırı).
// Kalan risk (bilinçli kabul edildi): uygulama kapanınca (ya da çökünce) soketler kapanır, ama kill-switch AÇIKSA catch-all '.' -> 127.0.0.54 NRPT kuralı
// kalıcıdır ve bilerek kalır (kapanışta DNS'in sızmasına izin vermemek için). Tutucu yalnız süreç yaşarken var olduğundan, uygulama kapalıyken aynı
// makinedeki BAŞKA bir standart kullanıcı 127.0.0.54:53'ü bağlayıp DNS sorgularını yanıtlayabilir (ör. sahte yanıt). Tek kullanıcılı bir kişisel
// bilgisayarda pratik risk düşüktür. Bunu istemeyen kullanıcı kill-switch'i kapatarak çıkabilir (kural silinir, DNS normale döner).
// Normal kapanışta (yıkıcı) önce NRPT .54'e geri alınır (ekle-sonra-sil betiğiyle, catch-all hiç kesilmez), sonra sing-box öldürülür.
#include "dns_sahip.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <vector>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")

class LoopbackDnsHolder {
public:
    // Adres 127.x.y.z biçiminde (host sırası); varsayılan 127.0.0.54. Port 53, UDP+TCP.
    explicit LoopbackDnsHolder(unsigned long host_addr = 0x7F000036UL) : addr_(host_addr) {}

    // Her iki soketi de bağlar. Biri bağlanamazsa hiçbirini tutmaz ve false döner (adres başka süreçte olabilir).
    bool hold() {
        if (held()) return true;
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
        started_ = true;
        udp_ = open_bound(SOCK_DGRAM, IPPROTO_UDP);
        tcp_ = open_bound(SOCK_STREAM, IPPROTO_TCP);
        if (udp_ == INVALID_SOCKET || tcp_ == INVALID_SOCKET) { release(); return false; }
        return true;
    }
    void release() {
        if (udp_ != INVALID_SOCKET) { closesocket(udp_); udp_ = INVALID_SOCKET; }
        if (tcp_ != INVALID_SOCKET) { closesocket(tcp_); tcp_ = INVALID_SOCKET; }
        if (started_) { WSACleanup(); started_ = false; }
    }
    bool held() const { return udp_ != INVALID_SOCKET && tcp_ != INVALID_SOCKET; }

private:
    SOCKET open_bound(int type, int proto) const {
        SOCKET s = socket(AF_INET, type, proto);
        if (s == INVALID_SOCKET) return INVALID_SOCKET;
        const BOOL excl = TRUE;
        sockaddr_in a = {};
        a.sin_family = AF_INET;
        a.sin_port = htons(53);
        a.sin_addr.S_un.S_addr = htonl(addr_);
        if (setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&excl), sizeof(excl)) != 0
            || bind(s, reinterpret_cast<sockaddr*>(&a), sizeof(a)) != 0) {
            closesocket(s);
            return INVALID_SOCKET;
        }
        return s; // TCP: dinlenmez (listen yok), bağlantı denemeleri reddedilir
    }
    unsigned long addr_;
    SOCKET udp_ = INVALID_SOCKET;
    SOCKET tcp_ = INVALID_SOCKET;
    bool started_ = false;
};

// host_addr:53'ü UDP'de (udp=true) ya da TCP dinleyici olarak (udp=false) tutan süreçlerin PID'leri (karar mantığı: dns_sahip.h).
// Soket sahipliği tablosu okunamazsa ok=false (çağıran bunu "doğrulanamadı" sayar). Adres 0.0.0.0 ile bağlı soketler
// (host_addr'ı da kapsar) ayrıca listelenir.
inline std::vector<DWORD> loopback_owner_pids(unsigned long host_addr, bool udp, bool* ok) {
    std::vector<DWORD> pids;
    if (ok) *ok = false;
    for (int attempt = 0; attempt < 3; ++attempt) {
        DWORD size = 0;
        if (udp) GetExtendedUdpTable(nullptr, &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0);
        else GetExtendedTcpTable(nullptr, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
        if (size == 0) return pids;
        std::vector<unsigned char> buf(size + 4096);
        DWORD sz = static_cast<DWORD>(buf.size());
        const DWORD rc = udp ? GetExtendedUdpTable(buf.data(), &sz, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0)
                             : GetExtendedTcpTable(buf.data(), &sz, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
        if (rc == ERROR_INSUFFICIENT_BUFFER) continue;
        if (rc != NO_ERROR) return pids;
        std::vector<dns_sahip::SockRow> rows;
        if (udp) {
            const auto* t = reinterpret_cast<const MIB_UDPTABLE_OWNER_PID*>(buf.data());
            for (DWORD i = 0; i < t->dwNumEntries; ++i) rows.push_back({ t->table[i].dwLocalAddr, t->table[i].dwLocalPort, t->table[i].dwOwningPid });
        } else {
            const auto* t = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID*>(buf.data());
            for (DWORD i = 0; i < t->dwNumEntries; ++i) rows.push_back({ t->table[i].dwLocalAddr, t->table[i].dwLocalPort, t->table[i].dwOwningPid });
        }
        for (uint32_t p : dns_sahip::owner_pids(rows, htonl(host_addr), htons(53))) pids.push_back(p);
        if (ok) *ok = true;
        return pids;
    }
    return pids;
}

// 127.0.0.53:53'ü yalnız beklenen süreç (sing-box) tutuyor mu? Karar: dns_sahip::owned_only_by.
inline bool loopback_dns_owned_by(unsigned long host_addr, DWORD pid) {
    bool ok_u = false, ok_t = false;
    const std::vector<DWORD> u = loopback_owner_pids(host_addr, true, &ok_u);
    const std::vector<DWORD> t = loopback_owner_pids(host_addr, false, &ok_t);
    return dns_sahip::owned_only_by(std::vector<uint32_t>(u.begin(), u.end()), ok_u, std::vector<uint32_t>(t.begin(), t.end()), ok_t, pid);
}
