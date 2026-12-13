#include "SipManager.h"
#include "SipAccount.h"
#include "SipCall.h"
#include "SipErrors.h"

#include <QDebug>
#include <QSettings>

static QString transportParam(const QString &transport) {
    QString t = transport.toLower();
    if (t.isEmpty() || t == "udp") return QString();
    return ";transport=" + t;
}

SipManager::SipManager(QObject *parent)
    : QObject(parent)
{
    try {
        m_endpoint.libCreate();

        pj::EpConfig epCfg;

        epCfg.uaConfig.threadCnt = 1;
        epCfg.uaConfig.mainThreadOnly = false;

        bool verbose = QSettings().value("debug/verboseSipLogging", false).toBool();
        if (qEnvironmentVariableIsSet("SIPCOLON3_VERBOSE_SIP"))
            verbose = qEnvironmentVariableIntValue("SIPCOLON3_VERBOSE_SIP") != 0;
        const unsigned logLevel = verbose ? 5 : 3;
        epCfg.logConfig.level = logLevel;
        epCfg.logConfig.consoleLevel = logLevel;

        m_endpoint.libInit(epCfg);

        pjsip_cfg()->endpt.disable_tcp_switch = PJ_TRUE;

        m_endpoint.libStart();
        qDebug() << "[SipManager] PJSIP started";

        for (const char *codec : {"speex", "iLBC", "GSM"}) {
            try {
                m_endpoint.codecSetPriority(codec, 0);
            } catch (pj::Error &) {}
        }

    } catch (pj::Error &err) {
        qCritical() << "[SipManager] Init failed:" << QString::fromStdString(err.info());
    }
}

SipManager::~SipManager() {
    // unregister and shutdown
    try {
        m_endpoint.libDestroy();
    } catch (...) {}
    qDeleteAll(m_accounts);
    m_accounts.clear();
}

// ===== ACCOUNT STUFF =====

void SipManager::ensureTransport(const QString &transport) {
    QString t = transport.toLower();
    pjsip_transport_type_e type = PJSIP_TRANSPORT_UDP;
    if (t == "tls") type = PJSIP_TRANSPORT_TLS;
    else if (t == "tcp") type = PJSIP_TRANSPORT_TCP;

    if (m_transports.contains(type)) return;

    pj::TransportConfig tCfg;
    tCfg.port = 0;
    m_transports.insert(type, m_endpoint.transportCreate(type, tCfg));
}

void SipManager::addAccount(const AccountInfo &info, const QString &password) {
    // if already exists, remove the old one
    removeAccount(info.id);

    try {
        ensureTransport(info.transport);

        pj::AccountConfig acfg;
        QString idUri = QString("sip:%1@%2").arg(info.username, info.domain);
        if (!info.displayName.isEmpty()) {
            QString name = info.displayName;
            name.replace("\\", "\\\\").replace("\"", "\\\"");
            idUri = QString("\"%1\" <%2>").arg(name, idUri);
        }
        acfg.idUri = idUri.toStdString();
        acfg.regConfig.registrarUri =
            (QString("sip:%1").arg(info.domain) + transportParam(info.transport)).toStdString();

        pj::AuthCredInfo cred("digest", "*",
                              info.username.toStdString(), 0,
                              password.toStdString());
        acfg.sipConfig.authCreds.push_back(cred);

        acfg.natConfig.sipStunUse = PJSUA_STUN_USE_DEFAULT;
        acfg.natConfig.mediaStunUse = PJSUA_STUN_USE_DEFAULT;

        auto *account = new SipAccount(this, info.id, info.transport.toLower());
        account->create(acfg);
        m_accounts.insert(info.id, account);
        m_accountLabels.insert(info.id, info.label());

        // first account becomes active by default
        if (m_activeAccountId.isEmpty()) {
            m_activeAccountId = info.id;
        }

        qDebug() << "[SipManager] Account added:" << info.id;

    } catch (pj::Error &err) {
        qWarning() << "[SipManager] Account creation failed:" << QString::fromStdString(err.info());
        emit registrationState(info.id, false, err.status, QString::fromStdString(err.info()));
    }
}

void SipManager::removeAccount(const QString &id) {
    if (!m_accounts.contains(id)) return;

    auto *acc = m_accounts.take(id);
    m_accountLabels.remove(id);
    acc->shutdown();
    delete acc;

    if (m_activeAccountId == id) {
        m_activeAccountId = m_accounts.isEmpty() ? QString() : m_accounts.firstKey();
    }
}

void SipManager::setActiveAccount(const QString &id) {
    if (m_accounts.contains(id)) {
        m_activeAccountId = id;
    }
}

bool SipManager::isRegistered(const QString &id) const {
    auto *acc = m_accounts.value(id, nullptr);
    if (!acc || !acc->isValid()) return false;
    try {
        return acc->getInfo().regIsActive;
    } catch (...) {
        return false;
    }
}

bool SipManager::isRegistered() const {
    return isRegistered(m_activeAccountId);
}

// ===== CALL STUFF =====

void SipManager::makeCall(const QString &uri) {
    auto *acc = m_accounts.value(m_activeAccountId, nullptr);
    if (!acc) {
        emit callFailed("No account selected", QString());
        return;
    }
    if (m_currentCall) return;

    try {
        auto *call = new SipCall(*acc, this);
        pj::CallOpParam prm(true);
        prm.opt.audioCount = 1;
        prm.opt.videoCount = 0;
        prm.opt.textCount = 0;

        QString sipUri = uri;
        if (!sipUri.startsWith("sip:")) {
            auto info = acc->getInfo();
            auto accountUri = QString::fromStdString(info.uri);
            auto atIdx = accountUri.indexOf('@');
            auto domain = accountUri.mid(atIdx + 1).remove('>');
            sipUri = QString("sip:%1@%2").arg(uri, domain) + transportParam(acc->transport());
        }

        call->makeCall(sipUri.toStdString(), prm);
        setCurrentCall(call);

    } catch (pj::Error &err) {
        qWarning() << "[SipManager] makeCall failed:" << QString::fromStdString(err.info());
        auto e = SipErrors::fromPjError(err, "Couldn't start the call");
        emit callFailed(e.title, e.detail());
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
        m_currentCall->setLocalHangup();
        pj::CallOpParam prm;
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
                prm.opt.flag |= PJSUA_CALL_UNHOLD;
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
