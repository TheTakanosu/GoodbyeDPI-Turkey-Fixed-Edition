#pragma once
// ==========================================
// DNS betiklerine gömülen değerlerin doğrulaması (saf mantık, test/tunel_test.cpp'de denenir).
// anchoredPattern: "^...$" sondaki "\n" öncesinde de eşleşirdi (satır sonu enjeksiyonu); burada tam eşleşme zorunlu.
// ==========================================
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace dns_dogrula {

inline bool safe_ip(const QString& s) {
    static const QRegularExpression re(QRegularExpression::anchoredPattern("[0-9A-Fa-f:.]{2,45}"));
    return re.match(s).hasMatch();
}

// Boşluk, virgül ya da noktalı virgülle ayrılmış adres listesi; yalnız geçerli olanlar döner (LF/CR içeren parça reddedilir)
inline QStringList safe_ip_list(const QString& s) {
    QStringList out;
    for (const QString& part : s.split(QRegularExpression("[ ,;]+"), Qt::SkipEmptyParts)) {
        if (safe_ip(part)) out << part;
    }
    return out;
}

} // namespace dns_dogrula
