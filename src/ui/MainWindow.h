#pragma once

#include <KNotification>
#include <QComboBox>
#include <QMainWindow>
#include <QSoundEffect>
#include <QStackedWidget>
#include <QSystemTrayIcon>
#include <QLabel>

class SipManager;
class DialPad;
class CallWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void showAccountList();
    void onRegistrationState(const QString &accountId, bool registered, int code, const QString &reason);
    void onCallState(int state, const QString &stateText);
    void onIncomingCall(const QString &uri, const QString &name);
    void onCallRequested(const QString &number);
    void refreshAccountCombo();

private:
    void setupUi();
    void setupMenu();
    void setupTray();
    void autoRegister();
    void loadRingtone();

    SipManager *m_sip;

    QSystemTrayIcon *m_tray;
    KNotification *m_incomingNotification = nullptr;
    QSoundEffect *m_ringtone;

    QStackedWidget *m_stack;
    DialPad *m_dialPad;
    CallWidget *m_callWidget;
    
    QLabel *m_accountLabel;
    QLabel *m_statusLabel;
    QComboBox *m_accountCombo;
    QLabel *m_accountWarning;

protected:
    void closeEvent(QCloseEvent *event) override;
};
