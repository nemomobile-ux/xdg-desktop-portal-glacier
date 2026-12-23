// SPDX-License-Identifier: BSD-3-Clause

#ifndef PORTALTYPES_H
#define PORTALTYPES_H

#include <QDBusArgument>
#include <QList>
#include <QMetaType>
#include <QString>
#include <QStringList>

// One pattern of a file filter, D-Bus (us): type 0 is a glob pattern, type 1 a MIME type
struct FilterRule {
    uint type = 0;
    QString pattern;
};

// A named file filter, D-Bus (sa(us)), see org.freedesktop.portal.FileChooser.OpenFile
struct FileFilter {
    QString name;
    QList<FilterRule> rules;

    bool operator==(const FileFilter& other) const;
    // Glob patterns of all rules, MIME types turned into their globs
    QStringList globPatterns() const;
};

typedef QList<FileFilter> FileFilterList;

// org.freedesktop.appearance accent-color, D-Bus (ddd), sRGB in the range [0, 1]
struct AccentColor {
    double red = -1;
    double green = -1;
    double blue = -1;
};

typedef QMap<QString, QVariantMap> SettingsMap;

QDBusArgument& operator<<(QDBusArgument& argument, const FilterRule& rule);
const QDBusArgument& operator>>(const QDBusArgument& argument, FilterRule& rule);
QDBusArgument& operator<<(QDBusArgument& argument, const FileFilter& filter);
const QDBusArgument& operator>>(const QDBusArgument& argument, FileFilter& filter);
QDBusArgument& operator<<(QDBusArgument& argument, const AccentColor& color);
const QDBusArgument& operator>>(const QDBusArgument& argument, AccentColor& color);

Q_DECLARE_METATYPE(FilterRule)
Q_DECLARE_METATYPE(FileFilter)
Q_DECLARE_METATYPE(AccentColor)

void registerPortalTypes();

// Value of an option that arrived over D-Bus as a structure (QDBusArgument) or as the type itself
template <typename T>
T demarshall(const QVariant& value)
{
    if (value.canConvert<QDBusArgument>()) {
        return qdbus_cast<T>(value.value<QDBusArgument>());
    }
    return value.value<T>();
}

#endif // PORTALTYPES_H
