#include "core/account_name.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QLatin1Char>

namespace lw::core {

QString accountName(const QString& name, const QString& home) {
    constexpr int kMarkLength = 12;

    const QByteArray mark =
        QCryptographicHash::hash(home.toUtf8(), QCryptographicHash::Sha256).toHex();
    return name + QLatin1Char('-') + QString::fromLatin1(mark.left(kMarkLength));
}

}  // namespace lw::core
