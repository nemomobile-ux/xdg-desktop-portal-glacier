// SPDX-License-Identifier: BSD-3-Clause

#include "iconprovider.h"

#include <QIcon>
#include <QUrl>

IconProvider::IconProvider()
    : QQuickImageProvider(QQuickImageProvider::Pixmap)
{
}

QPixmap IconProvider::requestPixmap(const QString& id, QSize* size, const QSize& requestedSize)
{
    QSize wanted = requestedSize.isValid() ? requestedSize : QSize(128, 128);
    QString name = QUrl::fromPercentEncoding(id.toUtf8());

    QPixmap pixmap;
    if (name.startsWith(QLatin1Char('/'))) {
        pixmap = QPixmap(name);
        if (!pixmap.isNull()) {
            pixmap = pixmap.scaled(wanted, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    } else {
        QIcon icon = QIcon::fromTheme(name, QIcon::fromTheme(QStringLiteral("application-x-executable")));
        pixmap = icon.pixmap(wanted);
    }

    if (size) {
        *size = pixmap.size();
    }
    return pixmap;
}
