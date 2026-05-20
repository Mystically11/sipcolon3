#pragma once

#include <pjsua2.hpp>

class SipManager;

/**
 * SipAccount subclasses pj::Account to receive registration and incoming call events, forwarding them as qt signals via SipManager.
 */
class SipAccount : public pj::Account {
public:
    explicit SipAccount(SipManager *mgr);
    ~SipAccount() override;

    void onRegState(pj::OnRegStateParam &prm) override;
    void onIncomingCall(pj::OnIncomingCallParam &prm) override;

private:
    SipManager *m_mgr;
};
