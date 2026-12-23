// SPDX-License-Identifier: BSD-3-Clause

#ifndef DIALOGREQUEST_H
#define DIALOGREQUEST_H

#include "portaltypes.h"

#include <QDir>
#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

// One call of a portal method that waits for the user: the dialog reads the properties and calls one of the
// accept functions or cancel(). finished() gives the response and the results of the D-Bus reply.
class DialogRequest : public QObject {
    Q_OBJECT
    // "app" (AppChooser), "open" (OpenFile), "save" (SaveFile) or "savefiles" (SaveFiles: the user picks a folder)
    Q_PROPERTY(QString kind READ kind CONSTANT)
    Q_PROPERTY(QString appId READ appId CONSTANT)
    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString acceptLabel READ acceptLabel CONSTANT)
    // AppChooser: maps with id, name and icon of the offered apps
    Q_PROPERTY(QVariantList apps READ apps NOTIFY appsChanged)
    Q_PROPERTY(QString lastChoice READ lastChoice CONSTANT)
    // AppChooser: the base name of the file or the URI to open
    Q_PROPERTY(QString subject READ subject CONSTANT)
    // FileChooser
    Q_PROPERTY(QString folder READ folder CONSTANT)
    Q_PROPERTY(QString homeFolder READ homeFolder CONSTANT)
    Q_PROPERTY(QString currentName READ currentName CONSTANT)
    Q_PROPERTY(bool multiple READ multiple CONSTANT)
    Q_PROPERTY(bool directory READ directory CONSTANT)
    Q_PROPERTY(QStringList filterNames READ filterNames CONSTANT)
    Q_PROPERTY(int currentFilter READ currentFilter CONSTANT)
    Q_PROPERTY(QStringList files READ files CONSTANT)

public:
    // Response codes of org.freedesktop.impl.portal.Request
    enum Response {
        Accepted = 0,
        Cancelled = 1,
        Ended = 2
    };

    DialogRequest(const QString& kind, const QString& appId, const QString& title, const QVariantMap& options,
        QObject* parent = nullptr);

    QString kind() const;
    QString appId() const;
    QString title() const;
    QString acceptLabel() const;
    QVariantList apps() const;
    QString lastChoice() const;
    QString subject() const;
    QString folder() const;
    QString homeFolder() const;
    QString currentName() const;
    bool multiple() const;
    bool directory() const;
    QStringList filterNames() const;
    int currentFilter() const;
    QStringList files() const;
    bool isFinished() const;

    // AppChooser: desktop file ids without ".desktop"
    void setChoices(const QStringList& choices);

    Q_INVOKABLE QStringList filterPatterns(int index) const;
    Q_INVOKABLE bool fileExists(const QString& path) const;
    Q_INVOKABLE QUrl urlForPath(const QString& path) const;
    Q_INVOKABLE QString pathForUrl(const QUrl& url) const;

    Q_INVOKABLE void acceptApp(const QString& id);
    // OpenFile: the chosen files or folders; SaveFile: the one file; SaveFiles: the one folder
    Q_INVOKABLE void acceptFiles(const QStringList& paths, int filterIndex);
    Q_INVOKABLE void cancel();
    // Request.Close from xdg-desktop-portal
    void close();

    // A name for a new file in the folder: the name itself, or "name (2).ext" and so on when it exists
    static QString uniqueFileName(const QDir& folder, const QString& name);

signals:
    void appsChanged();
    void finished(uint response, const QVariantMap& results);

private:
    void finish(uint response, const QVariantMap& results);

    QString m_kind;
    QString m_appId;
    QString m_title;
    QVariantMap m_options;
    QVariantList m_apps;
    QString m_folder;
    QString m_currentName;
    FileFilterList m_filters;
    int m_currentFilter = -1;
    QStringList m_files;
    bool m_finished = false;
};

#endif // DIALOGREQUEST_H
