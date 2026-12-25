// SPDX-License-Identifier: BSD-3-Clause

#include "portaltypes.h"

#include <QDBusMetaType>
#include <QMimeDatabase>

bool FileFilter::operator==(const FileFilter& other) const
{
    if (name != other.name || rules.size() != other.rules.size()) {
        return false;
    }
    for (int i = 0; i < rules.size(); i++) {
        if (rules.at(i).type != other.rules.at(i).type || rules.at(i).pattern != other.rules.at(i).pattern) {
            return false;
        }
    }
    return true;
}

QStringList FileFilter::globPatterns() const
{
    QStringList patterns;
    QMimeDatabase mimeDatabase;
    for (const FilterRule& rule : rules) {
        if (rule.type == 0) {
            patterns.append(rule.pattern);
        } else if (rule.pattern.endsWith(QLatin1String("/*"))) {
            // A whole media type such as "image/*", as GTK and Qt apps send it
            QString prefix = rule.pattern.chopped(1);
            const QList<QMimeType> allTypes = mimeDatabase.allMimeTypes();
            for (const QMimeType& mimeType : allTypes) {
                if (mimeType.name().startsWith(prefix)) {
                    patterns.append(mimeType.globPatterns());
                }
            }
        } else {
            QMimeType mimeType = mimeDatabase.mimeTypeForName(rule.pattern);
            if (mimeType.isValid()) {
                patterns.append(mimeType.globPatterns());
            }
        }
    }
    patterns.removeDuplicates();
    return patterns;
}

QDBusArgument& operator<<(QDBusArgument& argument, const FilterRule& rule)
{
    argument.beginStructure();
    argument << rule.type << rule.pattern;
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, FilterRule& rule)
{
    argument.beginStructure();
    argument >> rule.type >> rule.pattern;
    argument.endStructure();
    return argument;
}

QDBusArgument& operator<<(QDBusArgument& argument, const FileFilter& filter)
{
    argument.beginStructure();
    argument << filter.name << filter.rules;
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, FileFilter& filter)
{
    argument.beginStructure();
    argument >> filter.name >> filter.rules;
    argument.endStructure();
    return argument;
}

QDBusArgument& operator<<(QDBusArgument& argument, const AccentColor& color)
{
    argument.beginStructure();
    argument << color.red << color.green << color.blue;
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, AccentColor& color)
{
    argument.beginStructure();
    argument >> color.red >> color.green >> color.blue;
    argument.endStructure();
    return argument;
}

void registerPortalTypes()
{
    qDBusRegisterMetaType<FilterRule>();
    qDBusRegisterMetaType<QList<FilterRule>>();
    qDBusRegisterMetaType<FileFilter>();
    qDBusRegisterMetaType<FileFilterList>();
    qDBusRegisterMetaType<QList<QByteArray>>();
    qDBusRegisterMetaType<AccentColor>();
    qDBusRegisterMetaType<SettingsMap>();
}
