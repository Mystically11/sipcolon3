#pragma once

#include <QObject>
#include <QString>
#include <memory>

#include <pjsua2.hpp>

class SipAccount;
class SipCall;

/**
 * SipManager owns the pjsip endpoint and bridges its thread models to qt
 *
 * pjsip runs its own worker thread (singular thread for now), callbacks fire on it
 * Qt::QueuedConnection is used on all signal and slot connections so ui updates can happen on the main thread
 */
class SipManager : public QObject {
    Q_OBJECT

public:
    explicit SipManager(QObject *parent = nullptr);
    ~SipManager() override;

    // acc management
    void registerAccount(const QString &username,
                         const QString &password,
                         const QString &domain,
                         const QString &transport = "udp");
    void unregisterAccount();
    bool isRegistered() const;

    // call management
    void makeCall(const QString &uri);
    void acceptCall();
    void hangupCall();
    void toggleMute();
    void toggleHold();
    void sendDtmf(const QString &digits);

    bool isInCall() const;

    SipAccount *account() const { return m_account.get(); }

signals:
    // emitted from PJSIP thread, use Qt::QueuedConnection
    void registrationState(bool registered, int code, const QString &reason);
    void callState(int state, const QString &stateText);
    void incomingCall(const QString &callerUri, const QString &callerName);

private:
    pj::Endpoint m_endpoint;
    std::unique_ptr<SipAccount> m_account;
    SipCall *m_currentCall = nullptr;

    friend class SipAccount;
    friend class SipCall;

    void setCurrentCall(SipCall *call);
};
