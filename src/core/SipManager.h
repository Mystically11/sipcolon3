#pragma once

#include "AccountInfo.h"

#include <QObject>
#include <QString>
#include <QMap>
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
    void addAccount(const AccountInfo &info, const QString &password);
    void removeAccount(const QString &id);
    void setActiveAccount(const QString &id);
    QString activeAccountId() const { return m_activeAccountId; }
    QStringList accountIds() const { return m_accounts.keys(); }
    QString accountLabel(const QString &id) const { return m_accountLabels.value(id, id); }
    bool isRegistered(const QString &id) const;
    bool isRegistered() const;

    // call management
    void makeCall(const QString &uri);
    void acceptCall();
    void hangupCall();
    void toggleMute();
    void toggleHold();
    void sendDtmf(const QString &digits);

    bool isInCall() const;

signals:
    // emitted from PJSIP thread, use Qt::QueuedConnection
    void registrationState(const QString &accountId, bool registered, int code, const QString &reason);
    void callState(int state, const QString &stateText);
    void callFailed(const QString &title, const QString &detail);
    void incomingCall(const QString &accountId, const QString &callerUri, const QString &callerName);

private:
    pj::Endpoint m_endpoint;
    QMap<QString, SipAccount*> m_accounts;
    QMap<QString, QString> m_accountLabels;
    QMap<pjsip_transport_type_e, pj::TransportId> m_transports;
    QString m_activeAccountId;
    SipCall *m_currentCall = nullptr;

    friend class SipAccount;
    friend class SipCall;

    void setCurrentCall(SipCall *call);
    void ensureTransport(const QString &transport);
};
