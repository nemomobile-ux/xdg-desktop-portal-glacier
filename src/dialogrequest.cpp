// SPDX-License-Identifier: BSD-3-Clause

#include "dialogrequest.h"
#include "desktopentries.h"

#include <QFileInfo>
#include <QStandardPaths>
#include <QUrl>

// File chooser options with a path give it as a null-terminated byte array (ay)
static QString pathOption(const QVariant& value)
{
    QByteArray bytes = value.toByteArray();
    while (bytes.endsWith('\0')) {
        bytes.chop(1);
    }
    return QFile::decodeName(bytes);
}

DialogRequest::DialogRequest(const QString& kind, const QString& appId, const QString& title,
    const QVariantMap& options, QObject* parent)
    : QObject(parent)
    , m_kind(kind)
    , m_appId(appId)
    , m_title(title)
    , m_options(options)
{
    m_filters = demarshall<FileFilterList>(options.value(QStringLiteral("filters")));
    if (options.contains(QStringLiteral("current_filter"))) {
        FileFilter current = demarshall<FileFilter>(options.value(QStringLiteral("current_filter")));
        m_currentFilter = m_filters.indexOf(current);
        if (m_currentFilter < 0) {
            // A filter that is not in the list is shown as the only one
            m_filters.prepend(current);
            m_currentFilter = 0;
        }
    } else if (!m_filters.isEmpty()) {
        m_currentFilter = 0;
    }

    m_folder = pathOption(options.value(QStringLiteral("current_folder")));
    m_currentName = options.value(QStringLiteral("current_name")).toString();
    QString currentFile = pathOption(options.value(QStringLiteral("current_file")));
    if (!currentFile.isEmpty()) {
        QFileInfo info(currentFile);
        m_folder = info.absolutePath();
        m_currentName = info.fileName();
    }
    if (m_folder.isEmpty() || !QFileInfo(m_folder).isDir()) {
        m_folder = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    }

    const QList<QByteArray> fileNames = demarshall<QList<QByteArray>>(options.value(QStringLiteral("files")));
    for (const QByteArray& fileName : fileNames) {
        m_files.append(pathOption(fileName));
    }
}

QString DialogRequest::kind() const
{
    return m_kind;
}

QString DialogRequest::appId() const
{
    return m_appId;
}

QString DialogRequest::title() const
{
    return m_title;
}

QString DialogRequest::acceptLabel() const
{
    // Mnemonic underlines are allowed in the label; the touch UI has no keyboard shortcuts
    QString label = m_options.value(QStringLiteral("accept_label")).toString();
    return label.remove(QLatin1Char('_'));
}

QVariantList DialogRequest::apps() const
{
    return m_apps;
}

QString DialogRequest::lastChoice() const
{
    return m_options.value(QStringLiteral("last_choice")).toString();
}

QString DialogRequest::subject() const
{
    QString filename = m_options.value(QStringLiteral("filename")).toString();
    if (!filename.isEmpty()) {
        return filename;
    }
    return m_options.value(QStringLiteral("uri")).toString();
}

QString DialogRequest::folder() const
{
    return m_folder;
}

QString DialogRequest::homeFolder() const
{
    return QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
}

QString DialogRequest::currentName() const
{
    return m_currentName;
}

bool DialogRequest::multiple() const
{
    return m_options.value(QStringLiteral("multiple")).toBool();
}

bool DialogRequest::directory() const
{
    return m_kind == QLatin1String("savefiles") || m_options.value(QStringLiteral("directory")).toBool();
}

QStringList DialogRequest::filterNames() const
{
    QStringList names;
    for (const FileFilter& filter : m_filters) {
        names.append(filter.name);
    }
    return names;
}

int DialogRequest::currentFilter() const
{
    return m_currentFilter;
}

QStringList DialogRequest::files() const
{
    return m_files;
}

bool DialogRequest::isFinished() const
{
    return m_finished;
}

void DialogRequest::setChoices(const QStringList& choices)
{
    m_apps.clear();
    for (const QString& id : choices) {
        m_apps.append(DesktopEntries::appInfo(id));
    }
    emit appsChanged();
}

QStringList DialogRequest::filterPatterns(int index) const
{
    if (index < 0 || index >= m_filters.size()) {
        return QStringList();
    }
    return m_filters.at(index).globPatterns();
}

bool DialogRequest::fileExists(const QString& path) const
{
    return QFileInfo::exists(path);
}

QUrl DialogRequest::urlForPath(const QString& path) const
{
    return QUrl::fromLocalFile(path);
}

QString DialogRequest::pathForUrl(const QUrl& url) const
{
    return url.toLocalFile();
}

void DialogRequest::acceptApp(const QString& id)
{
    QVariantMap results;
    results.insert(QStringLiteral("choice"), id);
    // The token of the caller is passed on: Qt has no public API to ask the compositor for a new one
    QString token = m_options.value(QStringLiteral("activation_token")).toString();
    if (!token.isEmpty()) {
        results.insert(QStringLiteral("activation_token"), token);
    }
    finish(Accepted, results);
}

void DialogRequest::acceptFiles(const QStringList& paths, int filterIndex)
{
    QStringList uris;
    if (m_kind == QLatin1String("savefiles")) {
        QDir folder(paths.value(0));
        for (const QString& name : std::as_const(m_files)) {
            QString unique = uniqueFileName(folder, name);
            uris.append(QUrl::fromLocalFile(folder.absoluteFilePath(unique)).toString(QUrl::FullyEncoded));
        }
    } else {
        for (const QString& path : paths) {
            uris.append(QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded));
        }
    }

    QVariantMap results;
    results.insert(QStringLiteral("uris"), uris);
    if (filterIndex >= 0 && filterIndex < m_filters.size() && m_kind != QLatin1String("savefiles")) {
        results.insert(QStringLiteral("current_filter"), QVariant::fromValue(m_filters.at(filterIndex)));
    }
    finish(Accepted, results);
}

void DialogRequest::cancel()
{
    finish(Cancelled, QVariantMap());
}

void DialogRequest::close()
{
    finish(Ended, QVariantMap());
}

QString DialogRequest::uniqueFileName(const QDir& folder, const QString& name)
{
    if (!folder.exists(name)) {
        return name;
    }
    QFileInfo info(name);
    QString base = info.completeBaseName();
    QString suffix = info.suffix().isEmpty() ? QString() : QLatin1Char('.') + info.suffix();
    if (base.isEmpty()) {
        // A hidden file like ".config": the whole name is the base
        base = name;
        suffix.clear();
    }
    for (int number = 2;; number++) {
        QString candidate = QStringLiteral("%1 (%2)%3").arg(base).arg(number).arg(suffix);
        if (!folder.exists(candidate)) {
            return candidate;
        }
    }
}

void DialogRequest::finish(uint response, const QVariantMap& results)
{
    if (m_finished) {
        return;
    }
    m_finished = true;
    emit finished(response, results);
}
