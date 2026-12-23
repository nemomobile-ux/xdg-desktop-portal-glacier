// SPDX-License-Identifier: BSD-3-Clause

#include "desktopentries.h"

#include <QFile>
#include <QLocale>
#include <QStandardPaths>
#include <QTextStream>

QVariantMap DesktopEntries::appInfo(const QString& id)
{
    QVariantMap info;
    info.insert(QStringLiteral("id"), id);
    info.insert(QStringLiteral("name"), id);
    info.insert(QStringLiteral("icon"), QString());

    QString path = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, id + QStringLiteral(".desktop"));
    QFile file(path);
    if (path.isEmpty() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return info;
    }

    // Name[cs_CZ] is better than Name[cs], which is better than Name
    QString locale = QLocale().name();
    QString language = locale.section(QLatin1Char('_'), 0, 0);
    QString name;
    QString languageName;
    QString localeName;

    bool inMainGroup = false;
    QTextStream stream(&file);
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            inMainGroup = line == QLatin1String("[Desktop Entry]");
            continue;
        }
        if (!inMainGroup) {
            continue;
        }
        int equals = line.indexOf(QLatin1Char('='));
        if (equals < 0) {
            continue;
        }
        QString key = line.left(equals).trimmed();
        QString value = line.mid(equals + 1).trimmed();
        if (key == QLatin1String("Name")) {
            name = value;
        } else if (key == QStringLiteral("Name[%1]").arg(locale)) {
            localeName = value;
        } else if (key == QStringLiteral("Name[%1]").arg(language)) {
            languageName = value;
        } else if (key == QLatin1String("Icon")) {
            info.insert(QStringLiteral("icon"), value);
        }
    }

    if (!localeName.isEmpty()) {
        info.insert(QStringLiteral("name"), localeName);
    } else if (!languageName.isEmpty()) {
        info.insert(QStringLiteral("name"), languageName);
    } else if (!name.isEmpty()) {
        info.insert(QStringLiteral("name"), name);
    }
    return info;
}
