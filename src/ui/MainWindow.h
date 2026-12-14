#pragma once

#include "../core/CallHistory.h"

#include <KNotification>
#include <QComboBox>
#include <QMainWindow>
#include <QSoundEffect>
#include <QStackedWidget>
#include <QSystemTrayIcon>
#include <QLabel>
#include <QUrl>

class SipManager;
class UpdateChecker;
class DialPad;
class CallWidget;
class CallHistoryWidget;
class ErrorBanner;
class CallBanner;
class QPushButton;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void showAccountList();
    void onRegistrationState(const QString &accountId, bool registered, int code, const QString &reason);
    void onCallState(int state, const QString &stateText);
    void onCallFailed(const QString &title, const QString &detail);
    void onIncomingCall(const QString &accountId, const QString &uri, const QString &name);
    void onCallRequested(const QString &number);
    void refreshAccountCombo();

private:
    void setupUi();
    void setupMenu();
    void setupTray();
    void autoRegister();
    void loadRingtone();
    void applyTrayIcon();
    void showBaseView();
    void closeOverlays();
    void updateCallBanner();
    void setupUpdateChecker();
    void notifyUpdateAvailable(const QString &version, const QUrl &url);

    SipManager *m_sip;
    UpdateChecker *m_updateChecker;
    bool m_manualUpdateCheck = false;

    QSystemTrayIcon *m_tray;
    KNotification *m_incomingNotification = nullptr;
    QSoundEffect *m_ringtone;

    QStackedWidget *m_stack;
    DialPad *m_dialPad;
    CallWidget *m_callWidget;
    ErrorBanner *m_errorBanner;
    CallBanner *m_callBanner;
    
    QLabel *m_accountLabel;
    QLabel *m_statusLabel;
    QComboBox *m_accountCombo;
    QLabel *m_accountWarning;

    QPushButton *m_historyBtn;
    CallHistory *m_callHistory;
    CallHistoryWidget *m_historyWidget;
    CallRecord m_activeCall;
    bool m_calledFromHistory = false;
    bool m_inCall = false;

protected:
    void closeEvent(QCloseEvent *event) override;
};
