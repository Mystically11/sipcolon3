#include <QApplication>
#include <QSocketNotifier>
#include "ui/MainWindow.h"

#include <csignal>
#include <sys/socket.h>
#include <unistd.h>

static int signalFds[2];

static void onQuitSignal(int) {
    char c = 1;
    [[maybe_unused]] auto n = ::write(signalFds[0], &c, 1);
}

static void setupQuitSignals(QApplication &app) {
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, signalFds) != 0) return;

    auto *notifier = new QSocketNotifier(signalFds[1], QSocketNotifier::Read, &app);
    QObject::connect(notifier, &QSocketNotifier::activated, &app, [notifier]() {
        notifier->setEnabled(false);
        char c;
        [[maybe_unused]] auto n = ::read(signalFds[1], &c, 1);
        QApplication::quit();
    });

    struct sigaction sa = {};
    sa.sa_handler = onQuitSignal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    for (int sig : {SIGINT, SIGTERM, SIGHUP}) {
        ::sigaction(sig, &sa, nullptr);
    }
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    app.setApplicationName("sipcolon3");
    app.setOrganizationName("mystically");
    app.setOrganizationDomain("mystically.dev");
    app.setApplicationVersion(APP_VERSION);
    app.setDesktopFileName("dev.mystically.sipcolon3");
    app.setWindowIcon(QIcon(":/icons/sipcolon3.png"));

    setupQuitSignals(app);

    MainWindow w;
    w.show();

    return app.exec();
}
