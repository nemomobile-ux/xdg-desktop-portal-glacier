// SPDX-License-Identifier: BSD-3-Clause

#ifndef ICONPROVIDER_H
#define ICONPROVIDER_H

#include <QQuickImageProvider>

// image://appicon/NAME: the Icon= value of a desktop file, an icon theme name or an absolute path
class IconProvider : public QQuickImageProvider {
public:
    IconProvider();
    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) override;
};

#endif // ICONPROVIDER_H
