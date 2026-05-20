#include "SipManager.h"
#include "SipAccount.h"
#include "SipCall.h"

#include <QDebug>

SipManager::SipManager(QObject *parent)
    : QObject(parent)
{
    try {
        m_endpoint.libCreate();

        pj::EpConfig epCfg;

        // initiate worker thread
        epCfg.uaConfig.threadCnt = 1;
        epCfg.uaConfig.mainThreadOnly = false;

        // log config (use 3 normally, 5 if shit goes wrong for debugging)
        epCfg.logConfig.level = 5;
        epCfg.logConfig.consoleLevel = 5;

        m_endpoint.libInit(epCfg);

        m_endpoint.libStart();
        qDebug() << "[SipManager] PJSIP started";

    } catch (pj::Error &err) {
        qCritical() << "[SipManager] Init failed:" << QString::fromStdString(err.info());
    }
}

SipManager::~SipManager() {
    // unregister and shutdown
    m_account.reset();
    try {
        m_endpoint.libDestroy();
    } catch (...) {}
}

// ===== ACCOUNT STUFF =====

void SipManager::registerAccount(const QString &username,
                                  const QString &password,
                                  const QString &domain,
                                  const QString &transport)
{
    // remove existing account
    unregisterAccount();

    pj::TransportConfig tCfg;
    tCfg.port = 0;

    // create transport tunnel
    if (transport.toLower() == "tls") {
        m_endpoint.transportCreate(PJSIP_TRANSPORT_TLS, tCfg);
    } else if (transport.toLower() == "tcp") {
        m_endpoint.transportCreate(PJSIP_TRANSPORT_TCP, tCfg);
    } else {
        m_endpoint.transportCreate(PJSIP_TRANSPORT_UDP, tCfg);
    }

    // create account
    try {
        pj::AccountConfig acfg;
        acfg.idUri = QString("sip:%1@%2").arg(username, domain).toStdString();
        acfg.regConfig.registrarUri =
            QString("sip:%1;transport=%2").arg(domain, transport.toLower()).toStdString();

        pj::AuthCredInfo cred("digest", "*",
                              username.toStdString(), 0,
                              password.toStdString());
        acfg.sipConfig.authCreds.push_back(cred);

        // use stun for nat
        acfg.natConfig.sipStunUse = PJSUA_STUN_USE_DEFAULT;
        acfg.natConfig.mediaStunUse = PJSUA_STUN_USE_DEFAULT;

        m_account = std::make_unique<SipAccount>(this);
        m_account->create(acfg);

        qDebug() << "[SipManager] Account created for" << username << "@" << domain;

    } catch (pj::Error &err) {
        qWarning() << "[SipManager] Account creation failed:" << QString::fromStdString(err.info());
        emit registrationState(false, err.status, QString::fromStdString(err.info()));
    }
}

void SipManager::unregisterAccount() {
    if (m_currentCall) {
        hangupCall();
    }
    if (m_account) {
        m_account->shutdown();
        m_account.reset();
    }
}

bool SipManager::isRegistered() const {
    if (!m_account || !m_account->isValid()) return false;
    try {
        auto info = m_account->getInfo();
        return info.regIsActive;
    } catch (...) {
        return false;
    }
}

// ===== CALL STUFF =====

void SipManager::makeCall(const QString &uri) {
    if (!m_account || m_currentCall) return;

    try {
        auto *call = new SipCall(*m_account, this);
        pj::CallOpParam prm(true);
        prm.opt.audioCount = 1;
        prm.opt.videoCount = 0;
        prm.opt.textCount = 0;

        // build sip uri
        QString sipUri = uri;
        if (!sipUri.startsWith("sip:")) {
            auto info = m_account->getInfo();
            auto accountUri = QString::fromStdString(info.uri);
            auto atIdx = accountUri.indexOf('@');
            auto domain = accountUri.mid(atIdx + 1).remove('>');
            sipUri = QString("sip:%1@%2").arg(uri, domain);
        }

        call->makeCall(sipUri.toStdString(), prm);
        setCurrentCall(call);

    } catch (pj::Error &err) {
        qWarning() << "[SipManager] makeCall failed:" << QString::fromStdString(err.info());
    }
}

void SipManager::acceptCall() {
    if (!m_currentCall) return;
    try {
        pj::CallOpParam prm;
        prm.statusCode = PJSIP_SC_OK;
        m_currentCall->answer(prm);
    } catch (pj::Error &err) {
        qWarning() << "[SipManager] acceptCall failed:" << QString::fromStdString(err.info());
    }
}

void SipManager::hangupCall() {
    if (!m_currentCall) return;
    try {
        pj::CallOpParam prm;
        prm.statusCode = PJSIP_SC_DECLINE;
        m_currentCall->hangup(prm);
    } catch (pj::Error &err) {
        qWarning() << "[SipManager] hangupCall failed:" << QString::fromStdString(err.info());
    }
}

void SipManager::toggleMute() {
    if (!m_currentCall) return;
    try {
        auto ci = m_currentCall->getInfo();
        for (unsigned i = 0; i < ci.media.size(); i++) {
            if (ci.media[i].type == PJMEDIA_TYPE_AUDIO && ci.media[i].status == PJSUA_CALL_MEDIA_ACTIVE) {
                auto *aud = static_cast<pj::AudioMedia *>(m_currentCall->getMedia(i));
                if (!aud) continue;

                // get audio capture
                auto &mgr = pj::Endpoint::instance().audDevManager();
                auto &capture = mgr.getCaptureDevMedia();

                // mute switch
                if (m_currentCall->isMuted()) {
                    capture.startTransmit(*aud);
                    m_currentCall->setMuted(false);
                } else {
                    capture.stopTransmit(*aud);
                    m_currentCall->setMuted(true);
                }
            }
        }
    } catch (pj::Error &err) {
        qWarning() << "[SipManager] toggleMute failed:" << QString::fromStdString(err.info());
    }
}

void SipManager::toggleHold() {
    if (!m_currentCall) return;
    try {
        auto ci = m_currentCall->getInfo();
        pj::CallOpParam prm(true);
        if (ci.state == PJSIP_INV_STATE_CONFIRMED) {
            if (m_currentCall->isOnHold()) {
                m_currentCall->reinvite(prm);
                m_currentCall->setOnHold(false);
            } else {
                m_currentCall->setHold(prm);
                m_currentCall->setOnHold(true);
            }
        }
    } catch (pj::Error &err) {
        qWarning() << "[SipManager] toggleHold failed:" << QString::fromStdString(err.info());
    }
}

void SipManager::sendDtmf(const QString &digits) {
    if (!m_currentCall) return;
    try {
        m_currentCall->dialDtmf(digits.toStdString());
    } catch (pj::Error &err) {
        qWarning() << "[SipManager] sendDtmf failed:" << QString::fromStdString(err.info());
    }
}

bool SipManager::isInCall() const {
    return m_currentCall != nullptr;
}

void SipManager::setCurrentCall(SipCall *call) {
    m_currentCall = call;
}
