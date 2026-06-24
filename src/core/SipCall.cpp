#include "SipCall.h"
#include "SipManager.h"

#include <QDebug>

SipCall::SipCall(pj::Account &acc, SipManager *mgr, int callId)
    : pj::Call(acc, callId)
    , m_mgr(mgr)
{
}

SipCall::~SipCall() {
    // clean up pointer after call disconnect
    if (m_mgr->m_currentCall == this) {
        m_mgr->m_currentCall = nullptr;
    }
}

void SipCall::onCallState(pj::OnCallStateParam &prm) {
    PJ_UNUSED_ARG(prm);

    try {
        pj::CallInfo ci = getInfo();

        if (ci.state == PJSIP_INV_STATE_DISCONNECTED && m_mgr->m_currentCall != this) {
            delete this;
            return;
        }

        int state = ci.state;
        QString stateText = QString::fromStdString(ci.stateText);

        qDebug() << "[SipCall] State:" << state << stateText
         << "lastStatusCode:" << ci.lastStatusCode;

        emit m_mgr->callState(state, stateText);

        if (ci.state == PJSIP_INV_STATE_DISCONNECTED) {
            delete this;
        }
    } catch (...) {}
}

void SipCall::onCallMediaState(pj::OnCallMediaStateParam &prm) {
    PJ_UNUSED_ARG(prm);

    try {
        pj::CallInfo ci = getInfo();

        for (unsigned i = 0; i < ci.media.size(); i++) {
            if (ci.media[i].type != PJMEDIA_TYPE_AUDIO) continue;
            if (ci.media[i].status != PJSUA_CALL_MEDIA_ACTIVE) continue;

            auto *aud = static_cast<pj::AudioMedia *>(getMedia(i));
            if (!aud) continue;

            auto &mgr = pj::Endpoint::instance().audDevManager();

            // route capture (mic)
            auto &capture = mgr.getCaptureDevMedia();
            capture.startTransmit(*aud);

            // route audio (playback)
            auto &playback = mgr.getPlaybackDevMedia();
            aud->startTransmit(playback);

            qDebug() << "[SipCall] Audio media connected";
        }
    } catch (pj::Error &err) {
        qWarning() << "[SipCall] Media setup failed:" << QString::fromStdString(err.info());
    }
}
