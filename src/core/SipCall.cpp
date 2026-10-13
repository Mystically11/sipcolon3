#include "SipCall.h"
#include "SipManager.h"

#include <QDebug>
#include <QRegularExpression>

static int q850Cause(const QString &msg) {
    static const QRegularExpression re("^Reason:\\s*Q\\.850\\s*;\\s*cause=(\\d+)",
        QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
    auto m = re.match(msg);
    return m.hasMatch() ? m.captured(1).toInt() : -1;
}

static QString failureTitle(int code, int cause) {
    QString text;
    switch (code) {
    case 404: text = "Unknown number"; break;
    case 408: text = "No response"; break;
    case 484: text = "Incomplete number"; break;
    case 503: text = "Unreachable"; break;
    case 603:
    case 480: text = "Unavailable"; break;
    case 486:
    case 600: text = "Busy"; break;
    default: break;
    }

    if (text.isEmpty() && cause == 34) {
        text = "Unreachable (check if you're online?)";
    } else if (text.isEmpty()) {
        text = "Call failed";
    }
    return text;
}

static QString failureDetail(int code, const QString &reason, int cause) {
    QString detail = QString("%1 %2").arg(code).arg(reason);
    if (cause >= 0) detail += QString(" · Q.850 cause %1").arg(cause);
    return detail;
}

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

        if (ci.state == PJSIP_INV_STATE_DISCONNECTED && ci.role == PJSIP_ROLE_UAC
            && ci.lastStatusCode >= 300 && ci.lastStatusCode != PJSIP_SC_REQUEST_TERMINATED) {
            int cause = -1;
            if (prm.e.type == PJSIP_EVENT_TSX_STATE && prm.e.body.tsxState.type == PJSIP_EVENT_RX_MSG) {
                cause = q850Cause(QString::fromStdString(prm.e.body.tsxState.src.rdata.wholeMsg));
            }
            emit m_mgr->callFailed(failureTitle(ci.lastStatusCode, cause),
                failureDetail(ci.lastStatusCode, QString::fromStdString(ci.lastReason), cause));
        }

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
