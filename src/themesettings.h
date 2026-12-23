// SPDX-License-Identifier: BSD-3-Clause

#ifndef THEMESETTINGS_H
#define THEMESETTINGS_H

#include "portaltypes.h"

#include <QColor>
#include <QObject>

// Appearance values of the Glacier theme: a JSON file (dconf /nemo/apps/libglacier/themePath) read as
// Nemo.Controls Theme reads it, with the same default colors when there is no file
class ThemeSettings : public QObject {
    Q_OBJECT

public:
    // org.freedesktop.appearance color-scheme values
    enum ColorScheme {
        NoPreference = 0,
        PreferDark = 1,
        PreferLight = 2
    };

    explicit ThemeSettings(QObject* parent = nullptr);

    QString themePath() const;
    void setThemePath(const QString& path);

    uint colorScheme() const;
    AccentColor accentColor() const;

signals:
    void colorSchemeChanged();
    void accentColorChanged();

private:
    QString m_themePath;
    QColor m_backgroundColor;
    QColor m_accentColor;
};

#endif // THEMESETTINGS_H
