#include "TheTakanosu_Elite.h"
#include <QtWidgets/QApplication>
#include <windows.h>
#include <QProcess>
#include <QTimer>
#include <cstring>
#include <QFile>

// Kaldırıcı bu iki modu "--done-file <yol>" ve "--pid-file <yol>" ile çalıştırır (PowerShell sarmalayıcı açmadan zaman aşımlı bekleme):
// başlarken kendi PID'i pid-file'a yazılır (zaman aşımında yalnız bu süreç öldürülsün), iş bitince çıkış kodu done-file'a yazılır.
// done-file ATOMİK yazılır: önce geçici dosya, sonra yeniden adlandırma; kaldırıcı yarım/boş içeriği "bitmedi" sayar.
// Yollar QCoreApplication::arguments()'tan alınır (Unicode güvenli). Yol verilmediyse hiçbir şey yazılmaz.
static QString cli_arg(const QString& name)
{
    const QStringList a = QCoreApplication::arguments();
    for (int i = 1; i + 1 < a.size(); ++i) if (a[i] == name) return a[i + 1];
    return QString();
}

static void cli_write_pid()
{
    const QString path = cli_arg("--pid-file");
    if (path.isEmpty()) return;
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(QByteArray::number(static_cast<qlonglong>(QCoreApplication::applicationPid())));
        f.close(); // hemen boşalt: kaldırıcı zaman aşımında bu dosyadan PID okur
    }
}

static int finish_cli(int code)
{
    const QString path = cli_arg("--done-file");
    if (!path.isEmpty()) {
        const QString tmp = path + ".tmp";
        QFile f(tmp);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(QByteArray::number(code));
            f.close();
            QFile::remove(path);
            if (!QFile::rename(tmp, path)) QFile::remove(tmp);
        }
    }
    return code;
}

int main(int argc, char *argv[])
{
    // 🧪 Öz-test modu: tek kopya kilidini atla, diğer açık kopyaları kapat, tüm profilleri test edip rapor yaz
    bool self_test = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--selftest") == 0) self_test = true;
        // Kaldırıcı çağırır: şifreli DNS modu açıksa önceki DNS ayarlarını geri yükle ve çık
        if (strcmp(argv[i], "--restore-dns") == 0) {
            QCoreApplication core(argc, argv);
            cli_write_pid();
            const bool v6 = takanosu_restore_ipv6_dns();
            return finish_cli((takanosu_restore_dns() && v6) ? 0 : 1);
        }
        if (strcmp(argv[i], "--scan-games") == 0 && i + 1 < argc) {
            QCoreApplication core(argc, argv);
            QFile f(QString::fromLocal8Bit(argv[i + 1]));
            if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return 1;
            f.write(takanosu_scan_games_report().toUtf8());
            return 0;
        }
        if (strcmp(argv[i], "--tunnel-cleanup") == 0) {
            QCoreApplication core(argc, argv);
            cli_write_pid();
            return finish_cli(takanosu_tunnel_cleanup() ? 0 : 1);
        }
    }
    if (self_test) {
        QApplication app(argc, argv);
        app.setQuitOnLastWindowClosed(false);
        QProcess::execute("taskkill.exe", { "/F", "/FI", QString("PID ne %1").arg(GetCurrentProcessId()), "/IM", "TheTakanosu_Elite.exe" });
        const QStringList args = app.arguments();
        const int at = args.indexOf("--selftest");
        const QString report = (at + 1 < args.size()) ? args[at + 1] : QCoreApplication::applicationDirPath() + "/selftest_report.txt";
        TheTakanosu_Elite window;
        QTimer::singleShot(500, &window, [&window, report]() { window.run_self_test(report); });
        return app.exec();
    }

    // Tek kopya kilidi: iki kopya aynı anda iki DPI motoru çalıştırıp birbirini bozmasın.
    // Uygulama zaten açıksa (ör. tepside), mevcut pencereyi öne getirip çık.
    HANDLE instance_mutex = CreateMutexW(nullptr, FALSE, L"Local\\TheTakanosu_Elite_SingleInstance");
    if (instance_mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        AllowSetForegroundWindow(ASFW_ANY);
        PostMessageW(HWND_BROADCAST, RegisterWindowMessageW(L"TheTakanosu_Elite_Show"), 0, 0);
        CloseHandle(instance_mutex);
        return 0;
    }

    QApplication app(argc, argv);
    // Tepsi uygulaması: pencere gizliyken açılan bir mesaj kutusu kapanınca uygulama kapanmasın
    app.setQuitOnLastWindowClosed(false);

    TheTakanosu_Elite window;
    // Görev Zamanlayıcı açılışta "--tray" ile başlatır: pencere açılmadan sadece tepside çalışır
    if (!app.arguments().contains("--tray")) {
        window.show();
    }

    const int code = app.exec();
    if (instance_mutex) CloseHandle(instance_mutex);
    return code;
}
