// Where a folder really is once its links are followed, for rules about
// which folders may be shared or written to.
#pragma once

#include <QString>
#include <QStringList>

namespace gw {

// The path with every link in it followed, even when its end does not exist
// yet: the deepest part that exists is resolved and the rest added back.
// Empty when a link in it cannot be followed.
QString realPath(const QString &path);
// The home folder, then its real path when a link leads there.
QStringList homeFolders();

} // namespace gw
