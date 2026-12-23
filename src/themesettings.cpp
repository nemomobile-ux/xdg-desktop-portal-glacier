// SPDX-License-Identifier: BSD-3-Clause

#include "themesettings.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

// The defaults of Theme::loadDefaultValue() in qtquickcontrols-nemo
static const char defaultBackgroundColor[] = "#000000";
static const char defaultAccentColor[] = "#0091e5";

ThemeSettings::ThemeSettings(QObject* parent)
    : QObject(parent)
    , m_backgroundColor(QString::fromLatin1(defaultBackgroundColor))
    , m_accentColor(QString::fromLatin1(defaultAccentColor))
{
}

QString ThemeSettings::themePath() const
{
    return m_themePath;
}

void ThemeSettings::setThemePath(const QString& path)
{
    m_themePath = path;

    QJsonObject theme;
    QFile file(path);
    if (!path.isEmpty() && file.open(QIODevice::ReadOnly)) {
        theme = QJsonDocument::fromJson(file.readAll()).object();
    }

    QColor background(theme.value(QStringLiteral("backgroundColor")).toString());
    QColor accent(theme.value(QStringLiteral("accentColor")).toString());
    if (!background.isValid()) {
        background = QColor(QString::fromLatin1(defaultBackgroundColor));
    }
    if (!accent.isValid()) {
        accent = QColor(QString::fromLatin1(defaultAccentColor));
    }

    uint oldScheme = colorScheme();
    bool accentChanged = accent != m_accentColor;
    m_backgroundColor = background;
    m_accentColor = accent;

    if (colorScheme() != oldScheme) {
        emit colorSchemeChanged();
    }
    if (accentChanged) {
        emit accentColorChanged();
    }
}

uint ThemeSettings::colorScheme() const
{
    return m_backgroundColor.lightnessF() < 0.5 ? PreferDark : PreferLight;
}

AccentColor ThemeSettings::accentColor() const
{
    AccentColor color;
    color.red = m_accentColor.redF();
    color.green = m_accentColor.greenF();
    color.blue = m_accentColor.blueF();
    return color;
}
