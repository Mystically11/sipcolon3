#pragma once

#include <QString>
#include <pjsua2.hpp>

class SipManager;

/**
 * SipAccount subclasses pj::Account to receive registration and incoming call events, forwarding them as qt signals via SipManager.
 */
class SipAccount : public pj::Account {
public:
    explicit SipAccount(SipManager *mgr, const QString &accountId, const QString &transport);
    ~SipAccount() override;

    void onRegState(pj::OnRegStateParam &prm) override;
    void onIncomingCall(pj::OnIncomingCallParam &prm) override;

    QString accountId() const { return m_accountId; }
    QString transport() const { return m_transport; }

private:
    SipManager *m_mgr;
    QString m_accountId;
    QString m_transport;
};
