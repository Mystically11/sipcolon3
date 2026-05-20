#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QLabel>

class SipManager;
class DialPad;
class CallWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void showAccountDialog();
    void onRegistrationState(bool registered, int code, const QString &reason);
    void onCallState(int state, const QString &stateText);
    void onIncomingCall(const QString &uri, const QString &name);
    void onCallRequested(const QString &number);

private:
    void setupUi();
    void setupMenu();
    void autoRegister();

    SipManager *m_sip;

    QStackedWidget *m_stack;
    DialPad *m_dialPad;
    CallWidget *m_callWidget;
    
    QLabel *m_accountLabel;
    QLabel *m_statusLabel;
};
