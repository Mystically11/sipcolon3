#include "MainWindow.h"
#include "AccountDialog.h"
#include "DialPad.h"
#include "CallWidget.h"
#include "../core/SipManager.h"

#include <qt6keychain/keychain.h>

#include <QMenuBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QSettings>

#include <pjsip/sip_types.h>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_sip = new SipManager(this);

    setupUi();
    setupMenu();

    // signal routing (use Qt::QueuedConnection thread safety something something booo)
    connect(m_sip, &SipManager::registrationState,
            this, &MainWindow::onRegistrationState, Qt::QueuedConnection);
    connect(m_sip, &SipManager::callState,
            this, &MainWindow::onCallState, Qt::QueuedConnection);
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

    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    m_dialPad = new DialPad(this);
    m_callWidget = new CallWidget(this);

    m_stack->addWidget(m_dialPad);
    m_stack->addWidget(m_callWidget);

    m_accountLabel = new QLabel("");
    m_statusLabel = new QLabel("Not connected");
    statusBar()->addWidget(m_accountLabel);
    statusBar()->addWidget(new QWidget(), 1);
    statusBar()->addWidget(m_statusLabel);
    statusBar()->setContentsMargins(12,0,0,0);
}

void MainWindow::setupMenu() {
    auto *file = menuBar()->addMenu("&File");

    auto *acctAction = file->addAction("&Account Settings...");
    acctAction->setShortcut(QKeySequence("Ctrl+,"));
    connect(acctAction, &QAction::triggered, this, &MainWindow::showAccountDialog);

    file->addSeparator();

    auto *quit = file->addAction("&Quit");
    quit->setShortcut(QKeySequence::Quit);
    connect(quit, &QAction::triggered, this, &QWidget::close);
}

void MainWindow::showAccountDialog() {
    AccountDialog dlg(this);
    dlg.loadFromSettings();

    if (dlg.exec() == QDialog::Accepted) {
        QSettings s;
        s.setValue("sip/username", dlg.username());

        auto *writeJob = new QKeychain::WritePasswordJob("sipcolon3", this);
        writeJob->setKey("sip/password");
        writeJob->setTextData(dlg.password());
        writeJob->start();
        s.setValue("sip/domain", dlg.domain());
        s.setValue("sip/transport", dlg.transport());

        m_sip->registerAccount(dlg.username(), dlg.password(),
                               dlg.domain(), dlg.transport());
    }
}

void MainWindow::autoRegister() {
    QSettings s;
    auto user = s.value("sip/username").toString();
    auto domain = s.value("sip/domain").toString();
    auto transport = s.value("sip/transport", "UDP").toString();

    if (user.isEmpty() || domain.isEmpty()) return;

    auto *readJob = new QKeychain::ReadPasswordJob("sipcolon3", this);
    readJob->setKey("sip/password");
    connect(readJob, &QKeychain::ReadPasswordJob::finished, this, [=]() {
        QString pass = readJob->textData();
        m_sip->registerAccount(user, pass, domain, transport);
        readJob->deleteLater();
    });
    readJob->start();
}

// ===== STATES =====

void MainWindow::onRegistrationState(bool registered, int code, const QString &reason) {
    if (registered) {
        QSettings s;
        m_accountLabel->setText(s.value("sip/username").toString());
        m_accountLabel->setToolTip(s.value("sip/username").toString() + "@" + s.value("sip/domain").toString());
        m_statusLabel->setText(QString("Registered (%1)").arg(code));
    } else if (code >= 400) {
        m_accountLabel->clear();
        m_statusLabel->setText(QString("Failed: %1 %2").arg(code).arg(reason));
    } else {
        m_accountLabel->clear();
        m_statusLabel->setText("Registering...");
    }
}

void MainWindow::onCallState(int state, const QString &stateText) {
    m_callWidget->setStateText(stateText);

    switch (state) {
    case PJSIP_INV_STATE_CALLING:
    case PJSIP_INV_STATE_EARLY:
        m_callWidget->setCallerInfo("", m_dialPad->currentNumber());
        m_callWidget->showIncomingControls(false);
        m_callWidget->resetMuteHold();
        m_stack->setCurrentIndex(1);
        break;

    case PJSIP_INV_STATE_CONNECTING:
        m_callWidget->setStateText("Connecting...");
        break;

    case PJSIP_INV_STATE_CONFIRMED:
        m_callWidget->setStateText("Connected");
        m_callWidget->showIncomingControls(false);
        m_callWidget->startDurationTimer();
        break;

    case PJSIP_INV_STATE_DISCONNECTED:
        m_callWidget->stopDurationTimer();
        m_stack->setCurrentIndex(0);
        break;

    default:
        break;
    }
}

void MainWindow::onIncomingCall(const QString &uri, const QString &name) {
    m_callWidget->setCallerInfo(name, uri);
    m_callWidget->setStateText("Incoming call...");
    m_callWidget->showIncomingControls(true);
    m_callWidget->resetMuteHold();
    m_stack->setCurrentIndex(1);

    raise();
    activateWindow();
}

void MainWindow::onCallRequested(const QString &number) {
    if (!m_sip->isRegistered()) {
        QMessageBox::information(this, "Not registered",
            "Set up your SIP account first (File > Account Settings).");
        return;
    }
    if (m_sip->isInCall()) return;
    m_sip->makeCall(number);
}
