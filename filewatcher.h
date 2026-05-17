#ifndef FILEWATCHER_H
#define FILEWATCHER_H

#include <QObject>
#include <QTimer>
#include <QFileSystemWatcher>
#include <QDateTime>
#include <QMap>
#include <QVariantList>
#include <QDebug>

class FileWatcher : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int interval READ interval WRITE setInterval NOTIFY intervalChanged)
    Q_PROPERTY(bool isWatching READ isWatching NOTIFY isWatchingChanged)

public:
    explicit FileWatcher(QObject *parent = nullptr);
    ~FileWatcher();

    int interval() const { return m_interval; }
    bool isWatching() const { return m_isWatching; }

    void setInterval(int interval);

public slots:
    void startWatching(const QString &path, const QString &mask);
    void stopWatching();
    void addRecentFile(const QString &filePath, bool processed);
    void setProcessingInProgress(bool inProgress) { m_processingInProgress = inProgress; }
    void markFileProcessed(const QString &filePath) {
        m_processedFiles[filePath] = QDateTime::currentDateTime();
        qDebug() << "Marked as processed:" << filePath;
    }
    void setReprocessAll(bool reprocess);
    void clearProcessedFiles();

signals:
    void intervalChanged();
    void isWatchingChanged();
    void newFileDetected(const QString &filePath);
    void recentFilesUpdated(const QVariantList &files);

private slots:
    void checkFiles();

private:
    QTimer *m_timer;
    QFileSystemWatcher *m_watcher;
    QMap<QString, QDateTime> m_processedFiles;
    QString m_watchPath;
    QString m_fileMask;
    int m_interval;
    bool m_isWatching;
    bool m_processingInProgress;
    bool m_reprocessAll;
    QVariantList m_recentFiles;

    void updateRecentFilesList();
};

#endif
