#include "filewatcher.h"
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QDebug>
#include <QVariant>
#include <QVariantMap>
#include <QVariantList>

FileWatcher::FileWatcher(QObject *parent)
    : QObject(parent)
    , m_timer(new QTimer(this))
    , m_watcher(new QFileSystemWatcher(this))
    , m_interval(5000)
    , m_isWatching(false)
    , m_processingInProgress(false)
    , m_reprocessAll(false)
{
    connect(m_timer, &QTimer::timeout, this, &FileWatcher::checkFiles);
}

FileWatcher::~FileWatcher()
{
    qDebug() << "FileWatcher destructor called";
    if (m_timer) {
        m_timer->stop();
    }
    delete m_timer;
    delete m_watcher;
}

void FileWatcher::setInterval(int interval)
{
    if (m_interval != interval) {
        m_interval = interval;
        if (m_timer->isActive()) {
            m_timer->setInterval(interval);
        }
        emit intervalChanged();
        qDebug() << "Interval set to:" << interval;
    }
}

void FileWatcher::startWatching(const QString &path, const QString &mask)
{
    qDebug() << "FileWatcher::startWatching called - path:" << path << "mask:" << mask;
    m_watchPath = path;
    m_fileMask = mask;
    m_processedFiles.clear();

    if (m_timer->isActive()) {
        m_timer->stop();
    }

    m_timer->setInterval(m_interval);
    m_timer->start();
    m_isWatching = true;
    emit isWatchingChanged();
    qDebug() << "Timer started with interval:" << m_interval;

    checkFiles();
}

void FileWatcher::stopWatching()
{
    qDebug() << "FileWatcher::stopWatching called";
    m_timer->stop();
    m_isWatching = false;
    emit isWatchingChanged();
}

void FileWatcher::setReprocessAll(bool reprocess)
{
    m_reprocessAll = reprocess;
    qDebug() << "Reprocess all set to:" << reprocess;
}

void FileWatcher::clearProcessedFiles()
{
    m_processedFiles.clear();
    qDebug() << "Cleared processed files list";
}

void FileWatcher::checkFiles()
{
    if (m_processingInProgress) {
        qDebug() << "Processing in progress, skipping check";
        return;
    }

    qDebug() << "FileWatcher::checkFiles called";
    QDir dir(m_watchPath);
    if (!dir.exists()) {
        qDebug() << "Directory does not exist:" << m_watchPath;
        return;
    }

    QStringList filters;
    if (m_fileMask.contains('*') || m_fileMask.contains('?')) {
        filters << m_fileMask;
    } else {
        filters << m_fileMask;
    }

    QFileInfoList files = dir.entryInfoList(filters, QDir::Files);
    QDateTime now = QDateTime::currentDateTime();

    for (const QFileInfo &file : files) {
        QString filePath = file.absoluteFilePath();

        bool shouldProcess = false;

        if (m_reprocessAll) {
            shouldProcess = true;
            qDebug() << "Reprocessing file:" << filePath;
        } else if (!m_processedFiles.contains(filePath)) {
            shouldProcess = true;
            qDebug() << "New file detected:" << filePath;
        } else {
            QDateTime lastModified = file.lastModified();
            QDateTime lastProcessed = m_processedFiles[filePath];

            if (lastModified > lastProcessed) {
                shouldProcess = true;
                qDebug() << "File changed, reprocessing:" << filePath;
                qDebug() << "  Last modified:" << lastModified;
                qDebug() << "  Last processed:" << lastProcessed;
            }
        }

        if (shouldProcess) {
            m_processedFiles[filePath] = now;
            addRecentFile(filePath, false);
            emit newFileDetected(filePath);

            if (m_reprocessAll) {
                m_reprocessAll = false;
                break;
            }
        }
    }
}

void FileWatcher::addRecentFile(const QString &filePath, bool processed)
{
    QVariantMap fileInfo;
    fileInfo.insert("path", filePath);
    fileInfo.insert("timestamp", QDateTime::currentDateTime());
    fileInfo.insert("processed", processed);
    fileInfo.insert("timeAgo", "Just now");

    for (int i = 0; i < m_recentFiles.size(); ++i) {
        QVariantMap existing = m_recentFiles[i].toMap();
        if (existing.value("path").toString() == filePath) {
            m_recentFiles.removeAt(i);
            break;
        }
    }

    m_recentFiles.prepend(fileInfo);

    while (m_recentFiles.size() > 50) {
        m_recentFiles.removeLast();
    }

    updateRecentFilesList();
}

void FileWatcher::updateRecentFilesList()
{
    QDateTime now = QDateTime::currentDateTime();
    QVariantList updatedList;

    for (int i = 0; i < m_recentFiles.size(); ++i) {
        QVariantMap fileInfo = m_recentFiles[i].toMap();
        QDateTime timestamp = fileInfo.value("timestamp").toDateTime();
        qint64 secondsDiff = timestamp.secsTo(now);

        QString timeAgo;
        if (secondsDiff < 60) {
            timeAgo = QString("%1 seconds ago").arg(secondsDiff);
        } else if (secondsDiff < 3600) {
            timeAgo = QString("%1 minutes ago").arg(secondsDiff / 60);
        } else if (secondsDiff < 86400) {
            timeAgo = QString("%1 hours ago").arg(secondsDiff / 3600);
        } else {
            timeAgo = QString("%1 days ago").arg(secondsDiff / 86400);
        }

        fileInfo.insert("timeAgo", timeAgo);
        updatedList.append(fileInfo);
    }

    m_recentFiles = updatedList;
    emit recentFilesUpdated(m_recentFiles);
}
