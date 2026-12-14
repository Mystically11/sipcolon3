#include "AccountDialog.h"
#include "AccountListDialog.h"
#include "CallBanner.h"
#include "CallWidget.h"
#include "CallHistoryWidget.h"
#include "DialPad.h"
#include "ErrorBanner.h"
#include "MainWindow.h"
#include "RingtoneDialog.h"
#include "../core/SipErrors.h"
#include "../core/SipManager.h"
#include "../core/UpdateChecker.h"

#include <qt6keychain/keychain.h>

#include <QApplication>
#include <QComboBox>
#include <QCloseEvent>
#include <QMenuBar>
#include <QLayout>
#include <QStatusBar>
#include <QMessageBox>
#include <QSettings>
#include <QToolBar>
#include <QFileDialog>
#include <QDir>
#include <QPainter>
#include <QDesktopServices>
#include <QTimer>

#include <utility>

#include <pjsip/sip_types.h>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_sip = new SipManager(this);
    m_callHistory = new CallHistory(this);
    m_updateChecker = new UpdateChecker(this);

    setupUi();
    setupMenu();
    setupTray();
    setupUpdateChecker();

    connect(m_sip, &SipManager::registrationState,
            this, &MainWindow::onRegistrationState, Qt::QueuedConnection);
    connect(m_sip, &SipManager::callState,
            this, &MainWindow::onCallState, Qt::QueuedConnection);
    connect(m_sip, &SipManager::callFailed,
            this, &MainWindow::onCallFailed, Qt::QueuedConnection);
    connect(m_sip, &SipManager::incomingCall,
            this, &MainWindow::onIncomingCall, Qt::QueuedConnection);

    connect(m_dialPad, &DialPad::callRequested,
            this, &MainWindow::onCallRequested);
    connect(m_dialPad, &DialPad::digitPressed,
            this, [this](const QString &d) {
                if (m_sip->isInCall()) m_sip->sendDtmf(d);
            });

    connect(m_callWidget, &CallWidget::hangupClicked, m_sip, &SipManager::hangupCall);
    connect(m_callWidget, &CallWidget::muteClicked, m_sip, &SipManager::toggleMute);
    connect(m_callWidget, &CallWidget::dtmfPressed, m_sip, &SipManager::sendDtmf);
    connect(m_callWidget, &CallWidget::holdClicked, m_sip, &SipManager::toggleHold);
    connect(m_callWidget, &CallWidget::acceptClicked, m_sip, &SipManager::acceptCall);
    connect(m_callWidget, &CallWidget::declineClicked, m_sip, &SipManager::hangupCall);

    autoRegister();
}

void MainWindow::setupUi() {
    setWindowTitle("sip:3");
    resize(400, 580);

    auto *central = new QWidget(this);
    auto *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    setCentralWidget(central);

    m_errorBanner = new ErrorBanner(central);
    centralLayout->addWidget(m_errorBanner);

    m_callBanner = new CallBanner(central);
    centralLayout->addWidget(m_callBanner);

    m_stack = new QStackedWidget(central);
    centralLayout->addWidget(m_stack, 1);

    m_dialPad = new DialPad(this);
    m_callWidget = new CallWidget(this);
    m_historyWidget = new CallHistoryWidget(m_callHistory, this);
    
    m_stack->addWidget(m_dialPad);
    m_stack->addWidget(m_callWidget);
    m_stack->addWidget(m_historyWidget);

    connect(m_stack, &QStackedWidget::currentChanged, this, &MainWindow::updateCallBanner);
    connect(m_callWidget, &CallWidget::callerChanged, m_callBanner, &CallBanner::setCaller);
    connect(m_callWidget, &CallWidget::statusChanged, m_callBanner, &CallBanner::setStatus);
    connect(m_callWidget, &CallWidget::muteChanged, m_callBanner, &CallBanner::setMuted);
    connect(m_callWidget, &CallWidget::holdChanged, m_callBanner, &CallBanner::setHeld);
    connect(m_callBanner, &CallBanner::muteClicked, m_callWidget, &CallWidget::toggleMute);
    connect(m_callBanner, &CallBanner::holdClicked, m_callWidget, &CallWidget::toggleHold);
    connect(m_callBanner, &CallBanner::hangupClicked, m_sip, &SipManager::hangupCall);
    connect(m_callBanner, &CallBanner::returnClicked, this, &MainWindow::closeOverlays);
    
    connect(m_historyWidget, &CallHistoryWidget::callRequested,
        this, &MainWindow::onCallRequested);

    auto *toolbar = addToolBar("Accounts");
    toolbar->setMovable(false);
    m_accountCombo = new QComboBox(this);
    m_accountCombo->setMinimumWidth(150);
    m_accountCombo->setToolTip("Active account");
    toolbar->addWidget(m_accountCombo);

    m_historyBtn = new QPushButton(this);
    m_historyBtn->setIcon(QIcon::fromTheme("shallow-history"));
    m_historyBtn->setToolTip("Call History");
    m_historyBtn->setCheckable(true);
    toolbar->addWidget(m_historyBtn);

    connect(m_historyBtn, &QPushButton::clicked, this, [this](bool checked) {
        if (checked) {
            m_historyWidget->setAccountId(m_sip->activeAccountId());
            m_stack->setCurrentWidget(m_historyWidget);
        } else {
            showBaseView();
        }
    });

    m_accountWarning = new QLabel(this);
    m_accountWarning->setPixmap(QIcon::fromTheme("dialog-warning").pixmap(16, 16));
    m_accountWarning->setToolTip("Account registration failed");
    m_accountWarning->hide();
    toolbar->addWidget(m_accountWarning);

    connect(m_accountCombo, &QComboBox::activated,
            this, [this](int) {
        const QString id = m_accountCombo->currentData().toString();
        m_sip->setActiveAccount(id);
        QSettings s;
        s.setValue("activeAccount", id);
        m_historyWidget->setAccountId(id);
        m_accountLabel->setText(m_sip->accountLabel(id));
        m_statusLabel->setText(m_sip->isRegistered() ? "Registered" : "Not registered");
    });

    m_accountLabel = new QLabel("");
    m_statusLabel = new QLabel("Not connected");
    statusBar()->addWidget(m_accountLabel);
    statusBar()->addWidget(new QWidget(), 1);
    statusBar()->addWidget(m_statusLabel);
    statusBar()->setContentsMargins(12,0,0,0);
}

void MainWindow::setupMenu() {
    auto *file = menuBar()->addMenu("&File");
    auto *help = menuBar()->addMenu("&Help");

    auto *acctAction = file->addAction("&Account Settings…");
    acctAction->setShortcut(QKeySequence("Ctrl+,"));
    connect(acctAction, &QAction::triggered, this, &MainWindow::showAccountList);

    auto *ringtoneAction = file->addAction("&Ringtone…");
    connect(ringtoneAction, &QAction::triggered, this, [this]() {
        RingtoneDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            loadRingtone();
        }
    });

    auto *monoTrayAction = file->addAction("&Monochrome Tray Icon");
    monoTrayAction->setCheckable(true);
    monoTrayAction->setChecked(QSettings().value("tray/monochrome", false).toBool());
    connect(monoTrayAction, &QAction::toggled, this, [this](bool checked) {
        QSettings().setValue("tray/monochrome", checked);
        applyTrayIcon();
    });

    auto *verboseLogAction = file->addAction("&Verbose SIP Logging");
    verboseLogAction->setCheckable(true);
    verboseLogAction->setChecked(QSettings().value("debug/verboseSipLogging", false).toBool());
    connect(verboseLogAction, &QAction::toggled, this, [this](bool checked) {
        QSettings().setValue("debug/verboseSipLogging", checked);
        QMessageBox::information(this, "Verbose SIP Logging",
            "Restart sip:3 for the logging change to take effect.");
    });

    file->addSeparator();

    auto *quit = file->addAction("&Quit");
    quit->setShortcut(QKeySequence::Quit);
    connect(quit, &QAction::triggered, this, []() {
        QApplication::quit();
    });
    
    auto *checkUpdatesAction = help->addAction("Check for &Updates…");
    connect(checkUpdatesAction, &QAction::triggered, this, [this]() {
        m_manualUpdateCheck = true;
        m_updateChecker->check();
    });

    auto *autoUpdateAction = help->addAction("Check for Updates on &Startup");
    autoUpdateAction->setCheckable(true);
    autoUpdateAction->setChecked(QSettings().value("updates/checkOnStartup", true).toBool());
    connect(autoUpdateAction, &QAction::toggled, this, [](bool checked) {
        QSettings().setValue("updates/checkOnStartup", checked);
    });

    help->addSeparator();

    auto *aboutAction = help->addAction("&About sip:3");
    connect(aboutAction, &QAction::triggered, this, [this]() {
        auto *dlg = new QDialog(this);
        dlg->setWindowTitle("About sip:3");
        dlg->setFixedSize(380, 280);

        auto *layout = new QVBoxLayout(dlg);
        layout->setAlignment(Qt::AlignCenter);

        auto *icon = new QLabel(dlg);
        icon->setPixmap(QIcon(":/icons/sipcolon3-full.png").pixmap(64, 64));
        icon->setAlignment(Qt::AlignCenter);
        layout->addWidget(icon);

        auto *text = new QLabel(
            "<center>"
            "<h2>sip:3</h2>"
            "<p>a SIP (:3) client</p>"
            "<p>Version " APP_VERSION "</p>"
            "<p>Made by <a href='https://mystically.dev'>Mystically</a></p>"
            "<p>App icon by <a href='https://toastito.co.uk'>Toastito</a></p>"
            "<p>Source: <a href='https://github.com/mystically11/sipcolon3'>GitHub</a></p>"
            "<p>License: GPL-3.0</p>"
            "<p>♡</p>"
            "</center>"
        , dlg);
        text->setTextFormat(Qt::RichText);
        text->setOpenExternalLinks(true);
        text->setAlignment(Qt::AlignCenter);
        layout->addWidget(text);

        dlg->exec();
        dlg->deleteLater();
    });
}

void MainWindow::setupTray() {
    m_tray = new QSystemTrayIcon(this);
    applyTrayIcon();
    m_tray->setToolTip("sip:3");

    auto *trayMenu = new QMenu(this);

    auto *toggleAction = trayMenu->addAction("Hide", this, [this]() {
        if (isVisible()) {
            hide();
        } else {
            show();
            raise();
            activateWindow();
        }
    });

    connect(trayMenu, &QMenu::aboutToShow, this, [this, toggleAction]() {
        toggleAction->setText(isVisible() ? "Hide" : "Show");
    });
    
    trayMenu->addSeparator();
    trayMenu->addAction("Quit", this, []() {
        QApplication::quit();
    });

    m_tray->setContextMenu(trayMenu);
    m_tray->show();

    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) {
            if (isVisible()) {
                hide();
            } else {
                show();
                raise();
                activateWindow();
            }
        }
    });

    m_ringtone = new QSoundEffect(this);
    m_ringtone->setLoopCount(QSoundEffect::Infinite);
    m_ringtone->setVolume(0.8);
    loadRingtone();
}

void MainWindow::showBaseView() {
    if (m_inCall)
        m_stack->setCurrentWidget(m_callWidget);
    else
        m_stack->setCurrentWidget(m_dialPad);
}

void MainWindow::closeOverlays() {
    m_historyBtn->setChecked(false);
    showBaseView();
}

void MainWindow::updateCallBanner() {
    m_callBanner->setVisible(m_inCall && m_stack->currentWidget() != m_callWidget);
}

void MainWindow::applyTrayIcon() {
    bool mono = QSettings().value("tray/monochrome", false).toBool();
    QImage src(mono ? ":/icons/sipcolon3-512-monochrome.png" : ":/icons/sipcolon3.png");

    const int side = qRound(qMax(src.width(), src.height()) / 0.8);
    QImage canvas(side, side, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);

    QPainter p(&canvas);
    p.drawImage((side - src.width()) / 2, (side - src.height()) / 2, src);
    p.end();

    m_tray->setIcon(QIcon(QPixmap::fromImage(canvas)));
}

void MainWindow::loadRingtone() {
    QSettings s;
    QString path = s.value("ringtone/path").toString();

    if (path.isEmpty() || !QFile::exists(path)) {
        m_ringtone->setSource(QUrl("qrc:/sounds/ringtone.wav"));
    } else {
        m_ringtone->setSource(QUrl::fromLocalFile(path));
    }
}

void MainWindow::showAccountList() {
    AccountListDialog dlg(m_sip, this);

    connect(&dlg, &AccountListDialog::accountAdded,
            this, [this](const AccountInfo &info, const QString &password) {
        m_sip->addAccount(info, password);
        refreshAccountCombo();
    });

    connect(&dlg, &AccountListDialog::accountRemoved,
            this, [this](const QString &id) {
        m_sip->removeAccount(id);
        refreshAccountCombo();
        m_historyWidget->setAccountId(m_sip->activeAccountId());
    });

    dlg.loadAccounts();
    dlg.exec();
}

void MainWindow::autoRegister() {
    QSettings s;
    int count = s.beginReadArray("accounts");

    QList<AccountInfo> accounts;
    for (int i = 0; i < count; ++i) {
        s.setArrayIndex(i);
        AccountInfo info;
        info.id = s.value("id").toString();
        info.username = s.value("username").toString();
        info.domain = s.value("domain").toString();
        info.transport = s.value("transport", "UDP").toString();
        info.displayName = s.value("displayName").toString();
        accounts.append(info);
    }
    s.endArray();

    QString lastActive = s.value("activeAccount").toString();
    for (const auto &info : accounts) {
        auto *readJob = new QKeychain::ReadPasswordJob("sipcolon3", this);
        readJob->setKey("password/" + info.id);
        connect(readJob, &QKeychain::ReadPasswordJob::finished, this, [=]() {
            m_sip->addAccount(info, readJob->textData());
            if (!lastActive.isEmpty())
                m_sip->setActiveAccount(lastActive);
            refreshAccountCombo();
            readJob->deleteLater();
        });
        readJob->start();
    }
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (m_tray->isVisible()) {
        hide();
        event->ignore();
    } else {
        event->accept();
    }
}

// ===== STATES =====

void MainWindow::onRegistrationState(const QString &accountId, bool registered, int code, const QString &reason) {
    refreshAccountCombo();
    if (accountId == m_sip->activeAccountId()) {
        m_accountLabel->setText(m_sip->accountLabel(accountId));
        if (registered) {
            m_statusLabel->setText("Registered");
            m_statusLabel->setToolTip(QString());
            m_accountWarning->hide();
        } else if (code >= 400) {
            auto e = SipErrors::registrationFailure(code, reason);
            m_statusLabel->setText(e.title);
            m_statusLabel->setToolTip(e.detail());
            m_accountWarning->setToolTip(e.title + "\n" + e.detail());
            m_accountWarning->show();
        } else {
            m_statusLabel->setText("Registering…");
            m_statusLabel->setToolTip(QString());
            m_accountWarning->hide();
        }
    }
}

void MainWindow::onCallState(int state, const QString &stateText) {
    m_callWidget->setStateText(stateText);

    switch (state) {
    case PJSIP_INV_STATE_CALLING:
        m_activeCall = CallRecord();
        m_activeCall.remoteUri = m_dialPad->currentNumber();
        m_activeCall.direction = "outgoing";
        m_activeCall.accountId = m_sip->activeAccountId();
        m_activeCall.timestamp = QDateTime::currentDateTime();
        m_callWidget->setCallerInfo("", m_dialPad->currentNumber());
        m_callWidget->showIncomingControls(false);
        m_callWidget->resetMuteHold();
        m_callWidget->setStateText("Calling…");
        m_inCall = true;
        closeOverlays();
        break;
    case PJSIP_INV_STATE_EARLY:
        m_callWidget->setStateText(m_activeCall.direction == "incoming" ? "Incoming call" : "Early media");
        break;

    case PJSIP_INV_STATE_CONNECTING:
        m_callWidget->setStateText("Connecting…");
        break;

    case PJSIP_INV_STATE_CONFIRMED:
        m_activeCall.result = "answered";
        if (m_incomingNotification) {
            m_incomingNotification->close();
            m_incomingNotification = nullptr;
        }
        m_ringtone->stop();
        m_callWidget->setStateText("Connected");
        m_callWidget->showIncomingControls(false);
        m_callWidget->startDurationTimer();
        break;

    case PJSIP_INV_STATE_DISCONNECTED:
        if (m_activeCall.result.isEmpty()) {
            m_activeCall.result = (m_activeCall.direction == "incoming") ? "missed" : "cancelled";
        }
        if (m_activeCall.result == "answered") {
            m_activeCall.durationSecs = m_callWidget->elapsed();
        }
        m_callHistory->addRecord(m_activeCall);
        m_activeCall = CallRecord();
        if (m_incomingNotification) {
            m_incomingNotification->close();
            m_incomingNotification = nullptr;
        }
        m_ringtone->stop();
        m_callWidget->stopDurationTimer();
        m_inCall = false;
        updateCallBanner();
        if (m_calledFromHistory || m_historyBtn->isChecked()) {
            m_calledFromHistory = false;
            m_historyWidget->setAccountId(m_sip->activeAccountId());
            m_historyBtn->setChecked(true);
            m_stack->setCurrentWidget(m_historyWidget);
        } else {
            showBaseView();
        }
        break;

    default:
        break;
    }
}

void MainWindow::onCallFailed(const QString &title, const QString &detail) {
    m_activeCall.result = "failed";
    m_errorBanner->showMessage(title, detail);
}

void MainWindow::onIncomingCall(const QString &accountId, const QString &uri, const QString &name) {
    m_activeCall = CallRecord();
    m_activeCall.remoteUri = uri;
    m_activeCall.remoteName = name;
    m_activeCall.direction = "incoming";
    m_activeCall.accountId = accountId;
    m_activeCall.timestamp = QDateTime::currentDateTime();
    m_callWidget->setCallerInfo(name, uri);
    m_callWidget->setStateText("Incoming call");
    m_callWidget->showIncomingControls(true);
    m_callWidget->resetMuteHold();
    m_inCall = true;
    closeOverlays();

    show();
    raise();
    activateWindow();

    m_incomingNotification = new KNotification("incomingCall");
    m_incomingNotification->setTitle("Incoming Call");
    m_incomingNotification->setText(name.isEmpty() ? uri : name);
    m_incomingNotification->setUrgency(KNotification::CriticalUrgency);

    auto *acceptAction = m_incomingNotification->addAction("Accept");
    connect(acceptAction, &KNotificationAction::activated, this, [this]() {
        m_sip->acceptCall();
        show();
        raise();
        activateWindow();
    });

    auto *declineAction = m_incomingNotification->addAction("Decline");
    connect(declineAction, &KNotificationAction::activated, this, [this]() {
        m_sip->hangupCall();
    });

    m_incomingNotification->sendEvent();
    m_ringtone->play();
}

void MainWindow::onCallRequested(const QString &number) {
    if (!m_sip->isRegistered()) {
        QMessageBox::information(this, "Not registered",
            "Set up your SIP account first (File > Account Settings).");
        return;
    }
    if (m_sip->isInCall()) return;
    m_calledFromHistory = m_historyBtn->isChecked();
    m_sip->makeCall(number);
}

// ===== MISC =====

void MainWindow::refreshAccountCombo() {
    QSignalBlocker blocker(m_accountCombo);
    m_accountCombo->clear();
    for (const auto &id : m_sip->accountIds()) {
        QIcon icon = m_sip->isRegistered(id)
            ? QIcon::fromTheme("dialog-ok")
            : QIcon::fromTheme("dialog-warning");
        m_accountCombo->addItem(icon, m_sip->accountLabel(id), id);
        m_accountCombo->setItemData(m_accountCombo->count() - 1, id, Qt::ToolTipRole);
    }
    m_accountCombo->setCurrentIndex(m_accountCombo->findData(m_sip->activeAccountId()));
}

void MainWindow::setupUpdateChecker() {
    connect(m_updateChecker, &UpdateChecker::updateAvailable, this,
            [this](const QString &version, const QUrl &url) {
        const bool manual = std::exchange(m_manualUpdateCheck, false);
        if (manual) {
            auto answer = QMessageBox::question(this, "Update Available",
                QString("sip:3 %1 is available (you have %2).\n\nOpen the download page?")
                    .arg(version, QApplication::applicationVersion()));
            if (answer == QMessageBox::Yes) QDesktopServices::openUrl(url);
            return;
        }

        QSettings s;
        if (s.value("updates/notifiedVersion").toString() == version) return;
        s.setValue("updates/notifiedVersion", version);
        notifyUpdateAvailable(version, url);
    });

    connect(m_updateChecker, &UpdateChecker::upToDate, this, [this]() {
        if (!std::exchange(m_manualUpdateCheck, false)) return;
        QMessageBox::information(this, "No Updates",
            QString("You're running the latest version of sip:3 (%1).")
                .arg(QApplication::applicationVersion()));
    });

    connect(m_updateChecker, &UpdateChecker::checkFailed, this, [this](const QString &reason) {
        if (!std::exchange(m_manualUpdateCheck, false)) return;
        QMessageBox::warning(this, "Update Check Failed",
            QString("Couldn't check for updates:\n%1").arg(reason));
    });

    if (QSettings().value("updates/checkOnStartup", true).toBool()) {
        QTimer::singleShot(5000, m_updateChecker, &UpdateChecker::check);
    }
}

void MainWindow::notifyUpdateAvailable(const QString &version, const QUrl &url) {
    auto *notification = new KNotification("updateAvailable");
    notification->setTitle("Update Available");
    notification->setText(QString("sip:3 %1 is available.").arg(version));

    auto *downloadAction = notification->addAction("Download");
    connect(downloadAction, &KNotificationAction::activated, this, [url]() {
        QDesktopServices::openUrl(url);
    });

    notification->sendEvent();
}
