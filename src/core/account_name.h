#pragma once

#include <QDir>
#include <QString>

namespace lw::core {

// The name with a mark of whose account this is after it.
//
// For what two copies find each other by. Such a name is the whole computer's,
// not the account's: without the mark the application, left running in one
// account, would be taken for a copy running in the next one along, and would
// not start there at all.
//
// The mark is the same every time in one account and says nothing readable
// about it, since every other account can see the name.
[[nodiscard]] QString accountName(const QString& name, const QString& home = QDir::homePath());

}  // namespace lw::core
