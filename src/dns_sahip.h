#pragma once
// ==========================================
// 53. port sahipliği: saf karar mantığı (Windows API yok, test/tunel_test.cpp'de denenir).
// dns_tutucu.h soket tablosunu okuyup satırları buraya verir.
// Adres ve port değerleri tablodaki (ağ bayt sırası) biçimde, çağıran tarafından hazırlanmış olarak verilir.
// ==========================================
#include <cstdint>
#include <vector>

namespace dns_sahip {

struct SockRow { uint32_t local_addr; uint32_t local_port; uint32_t pid; }; // local_port: yalnız alt 16 bit anlamlı (MIB tablosu gibi)

// want_port'ta (alt 16 bit) ve want_addr'a ya da 0.0.0.0'a bağlı satırların sahip PID'leri (0.0.0.0 host_addr'ı da kapsar).
inline std::vector<uint32_t> owner_pids(const std::vector<SockRow>& rows, uint32_t want_addr, uint16_t want_port) {
    std::vector<uint32_t> pids;
    for (const SockRow& r : rows)
        if (static_cast<uint16_t>(r.local_port) == want_port && (r.local_addr == want_addr || r.local_addr == 0)) pids.push_back(r.pid);
    return pids;
}

// Adresi yalnız `pid` tutuyor mu? UDP'de en az bir kayıt ve hepsi `pid`; TCP dinleyicileri varsa onlar da `pid`.
// Tablolardan biri okunamadıysa (ok_*=false) doğrulanamadı sayılır.
inline bool owned_only_by(const std::vector<uint32_t>& udp, bool ok_udp, const std::vector<uint32_t>& tcp, bool ok_tcp, uint32_t pid) {
    if (!ok_udp || !ok_tcp || udp.empty()) return false;
    for (uint32_t p : udp) if (p != pid) return false;
    for (uint32_t p : tcp) if (p != pid) return false;
    return true;
}

} // namespace dns_sahip
