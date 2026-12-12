#include "SipErrors.h"

QString FriendlyError::detail() const {
    if (hint.isEmpty()) return technical;
    if (technical.isEmpty()) return hint;
    return hint + "\n" + technical;
}

static QString sipTechnical(int code, const QString &reason) {
    QString text = QString("SIP %1").arg(code);
    if (!reason.isEmpty()) text += " " + reason;
    return text;
}

namespace SipErrors {

FriendlyError callFailure(int code, const QString &reason, int q850Cause) {
    FriendlyError e;
    e.technical = sipTechnical(code, reason);
    if (q850Cause >= 0) e.technical += QString(" - Q.850 cause %1").arg(q850Cause);

    switch (code) {
    case 401:
    case 407:
        e.title = "Not authorized";
        e.hint = "The call was rejected by your provider. Please check your account credentials.";
        break;
    case 402:
        e.title = "Payment required";
        e.hint = "You don't have enough credit to make this call.";
        break;
    case 403:
        e.title = "Call not allowed";
        e.hint = "Your provider doesn't allow calls to this number.";
        break;
    case 404:
    case 604:
        e.title = "Number not found";
        e.hint = "Check the number and try again.";
        break;
    case 408:
        e.title = "No response";
        e.hint = "The other party didn't respond in time. Please check your connection and try again.";
        break;
    case 410:
        e.title = "Number no longer in use";
        e.hint = "This number has been disconnected or changed.";
        break;
    case 480:
        e.title = "Unavailable";
        e.hint = "The person you're calling isn't available right now.";
        break;
    case 484:
        e.title = "Incomplete number";
        break;
    case 486:
    case 600:
        e.title = "Busy";
        break;
    case 488:
    case 606:
        e.title = "Call couldn't be set up";
        e.hint = "The other party doesn't support these audio formats.";
        break;
    case 603:
        e.title = "Call declined";
        break;
    case 500:
    case 502:
    case 503:
    case 504:
        e.title = "Couldn't reach the provider";
        e.hint = "Check that you're online. If you are, your provider may be having problems.";
        break;
    default:
        break;
    }

    if (!e.title.isEmpty()) return e;

    switch (q850Cause) {
    case 1:
        e.title = "Number not found";
        e.hint = "Check the number and try again.";
        break;
    case 17:
        e.title = "Busy";
        break;
    case 18:
    case 19:
        e.title = "No answer";
        break;
    case 21:
        e.title = "Call declined";
        break;
    case 34:
    case 38:
    case 41:
    case 42:
        e.title = "Network unavailable";
        e.hint = "The call couldn't be completed. Please check your connection and try again.";
        break;
    default:
        e.title = "Call failed";
        e.hint = code >= 500 ? "Your provider couldn't complete the call." : QString();
        break;
    }
    return e;
}

FriendlyError registrationFailure(int code, const QString &reason) {
    FriendlyError e;
    e.technical = sipTechnical(code, reason);

    switch (code) {
    case 401:
    case 403:
    case 407:
        e.title = "Wrong username or password";
        e.hint = "The server rejected your login. Please check your account settings.";
        break;
    case 404:
        e.title = "Account not found";
        e.hint = "This account does not exist. Please check your account settings.";
        break;
    case 408:
        e.title = "Server not responding";
        e.hint = "Please make sure you're online and that the account settings are correct.";
        break;
    case 502:
    case 503:
    case 504:
        e.title = "Can't reach the server";
        e.hint = "Please make sure you're online and that the account settings are correct.";
        break;
    default:
        e.title = "Couldn't sign in";
        break;
    }
    return e;
}

FriendlyError fromPjError(const pj::Error &err, const QString &fallbackTitle) {
    FriendlyError e;
    e.technical = QString::fromStdString(err.reason);

    switch (err.status) {
    case PJSIP_EINVALIDURI:
    case PJSIP_EINVALIDREQURI:
    case PJSIP_EINVALIDSCHEME:
        e.title = "Invalid number or address";
        break;
    case PJ_ETOOMANY:
        e.title = "Too many calls";
        break;
    case PJSIP_EUNSUPTRANSPORT:
    case PJSIP_ETPNOTSUITABLE:
        e.title = "Transport not available";
        e.hint = "The account's transport method could not be used. Please check your account settings.";
        break;
    case PJ_ERESOLVE:
        e.title = "Server not found";
        break;
    default:
        e.title = fallbackTitle;
        break;
    }
    return e;
}

}
