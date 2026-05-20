#include "SipAccount.h"
#include "SipManager.h"
#include "SipCall.h"

#include <QDebug>

SipAccount::SipAccount(SipManager *mgr)
    : pj::Account()
    , m_mgr(mgr)
{
}

// i don't know what this is supposed to do but it refuses to build without it
SipAccount::~SipAccount() {}

void SipAccount::onRegState(pj::OnRegStateParam &prm) {
    pj::AccountInfo info = getInfo();
    bool registered = info.regIsActive;
    int code = prm.code;
    QString reason = QString::fromStdString(prm.reason);

    qDebug() << "[SipAccount] Registration:" << (registered ? "OK" : "Failed")
             << "code=" << code << reason;

    // registrationState fires on the PJSIP worker thread
    // Qt::QueuedConnection on the receiving end makes sure it's processed on the main thread
    emit m_mgr->registrationState(registered, code, reason);
}

void SipAccount::onIncomingCall(pj::OnIncomingCallParam &prm) {
    auto *call = new SipCall(*this, m_mgr, prm.callId);

    pj::CallInfo ci = call->getInfo();
    QString remoteUri = QString::fromStdString(ci.remoteUri);
    QString displayName;
    if (ci.remoteUri.find('"') != std::string::npos) {
        auto start = ci.remoteUri.find('"') + 1;
        auto end = ci.remoteUri.find('"', start);
        if (end != std::string::npos)
            displayName = QString::fromStdString(ci.remoteUri.substr(start, end - start));
    }

    m_mgr->setCurrentCall(call);

    qDebug() << "[SipAccount] Incoming call from" << remoteUri;
    emit m_mgr->incomingCall(remoteUri, displayName);
}
