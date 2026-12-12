#pragma once

#include <QString>

#include <pjsua2.hpp>

struct FriendlyError {
    QString title;
    QString hint;
    QString technical;

    QString detail() const;
};

namespace SipErrors {

FriendlyError callFailure(int code, const QString &reason, int q850Cause = -1);
FriendlyError registrationFailure(int code, const QString &reason);
FriendlyError fromPjError(const pj::Error &err, const QString &fallbackTitle);

}
