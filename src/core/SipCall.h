#pragma once

#include <pjsua2.hpp>

class SipManager;

/**
 * SipCall subclasses pj::Call for call state and media callbacks.
 * audio routing is set up automatically in onCallMediaState
 */
class SipCall : public pj::Call {
public:
    SipCall(pj::Account &acc, SipManager *mgr, int callId = PJSUA_INVALID_ID);
    ~SipCall() override;

    void onCallState(pj::OnCallStateParam &prm) override;
    void onCallMediaState(pj::OnCallMediaStateParam &prm) override;

    bool isMuted() const { return m_muted; }
    void setMuted(bool m) { m_muted = m; }

    bool isOnHold() const { return m_onHold; }
    void setOnHold(bool h) { m_onHold = h; }

    bool isLocalHangup() const { return m_localHangup; }
    void setLocalHangup() { m_localHangup = true; }

private:
    SipManager *m_mgr;
    bool m_muted = false;
    bool m_onHold = false;
    bool m_localHangup = false;
};
