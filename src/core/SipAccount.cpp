#include "SipAccount.h"
#include "SipManager.h"
#include "SipCall.h"

#include <QDebug>

SipAccount::SipAccount(SipManager *mgr, const QString &accountId, const QString &transport)
    : pj::Account()
    , m_mgr(mgr)
    , m_accountId(accountId)
    , m_transport(transport)
{
}


// i don't know what this is supposed to do but it refuses to build without it
SipAccount::~SipAccount() {}

void SipAccount::onRegState(pj::OnRegStateParam &prm) {
    pj::AccountInfo info = getInfo();
    bool registered = info.regIsActive;
    int code = prm.code;
    QString reason = QString::fromStdString(prm.reason);

    emit m_mgr->registrationState(m_accountId, registered, code, reason);
}

void SipAccount::onIncomingCall(pj::OnIncomingCallParam &prm) {
    auto *call = new SipCall(*this, m_mgr, prm.callId);

    if (m_mgr->isInCall()) {
        pj::CallOpParam busy;
        busy.statusCode = PJSIP_SC_BUSY_HERE;
        call->hangup(busy);
        return;
    }

    pj::CallInfo ci = call->getInfo();
    QString remoteUri = QString::fromStdString(ci.remoteUri);
    QString displayName;
    if (ci.remoteUri.find('"') != std::string::npos) {
        auto start = ci.remoteUri.find('"') + 1;
        auto end = ci.remoteUri.find('"', start);
        if (end != std::string::npos)
            displayName = QString::fromStdString(ci.remoteUri.substr(start, end - start));
    }

    int lt = remoteUri.indexOf('<');
    int gt = remoteUri.indexOf('>');
    if (lt != -1 && gt > lt)
        remoteUri = remoteUri.mid(lt + 1, gt - lt - 1);

    m_mgr->setCurrentCall(call);

    try {
        pj::CallOpParam ringing;
        ringing.statusCode = PJSIP_SC_RINGING;
        call->answer(ringing);
    } catch (pj::Error &err) {
        qWarning() << "[SipAccount] Failed to send 180 Ringing:" << QString::fromStdString(err.info());
    }

    qDebug() << "[SipAccount] Incoming call from" << remoteUri;
    emit m_mgr->incomingCall(m_accountId, remoteUri, displayName);
}
