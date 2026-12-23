// SPDX-License-Identifier: BSD-3-Clause

#ifndef DESKTOPENTRIES_H
#define DESKTOPENTRIES_H

#include <QString>
#include <QVariantMap>

namespace DesktopEntries {
// id, name and icon of the desktop file "id.desktop" in the applications folders of XDG_DATA_DIRS;
// the id as the name when there is no such file
QVariantMap appInfo(const QString& id);
}

#endif // DESKTOPENTRIES_H
