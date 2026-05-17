#ifndef FILEPROCESSOR_H
#define FILEPROCESSOR_H

#include <QObject>
#include <QFile>
#include <QTimer>
#include <QMutex>
#include <QThread>
#include <QDebug>
#include <atomic>

class FileWorker : public QObject
{
    Q_OBJECT
public:
    explicit FileWorker(QObject *parent = nullptr);

    void setInputPath(const QString &path) { m_inputPath = path; }
    void setOutputPath(const QString &path) { m_outputPath = path; }
    void setFileMask(const QString &mask) { m_fileMask = mask; }
    void setXorKey(const QString &key) { m_xorKey = key; }
    void setDeleteSource(bool deleteSource) { m_deleteSource = deleteSource; }
    void setOverwriteOutput(bool overwrite) { m_overwriteOutput = overwrite; }

public slots:
    void startProcessing();
    void stopProcessing();
    void pauseProcessing();
    void resumeProcessing();

signals:
    void progressChanged(qreal progress);
    void currentFileChanged(const QString &fileName);
    void statusMessage(const QString &message);
    void fileProcessed(const QString &inputFile, const QString &outputFile, bool success);
    void processingFinished();

private:
    void processFile(const QString &inputFilePath);
    QString generateOutputPath(const QString &inputFilePath);
    bool validateXorKey(const QString &key, QByteArray &outBytes);

    QString m_inputPath;
    QString m_outputPath;
    QString m_fileMask;
    QString m_xorKey;
    bool m_deleteSource;
    bool m_overwriteOutput;

    QStringList m_filesToProcess;
    std::atomic<bool> m_isProcessing;
    std::atomic<bool> m_isPaused;
    std::atomic<bool> m_shouldStop;
};

class FileProcessor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString inputPath READ inputPath WRITE setInputPath NOTIFY inputPathChanged)
    Q_PROPERTY(QString outputPath READ outputPath WRITE setOutputPath NOTIFY outputPathChanged)
    Q_PROPERTY(QString fileMask READ fileMask WRITE setFileMask NOTIFY fileMaskChanged)
    Q_PROPERTY(QString xorKey READ xorKey WRITE setXorKey NOTIFY xorKeyChanged)
    Q_PROPERTY(bool deleteSource READ deleteSource WRITE setDeleteSource NOTIFY deleteSourceChanged)
    Q_PROPERTY(bool overwriteOutput READ overwriteOutput WRITE setOverwriteOutput NOTIFY overwriteOutputChanged)
    Q_PROPERTY(QString currentFile READ currentFile NOTIFY currentFileChanged)
    Q_PROPERTY(qreal progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(bool isProcessing READ isProcessing NOTIFY isProcessingChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY isPausedChanged)

public:
    explicit FileProcessor(QObject *parent = nullptr);
    ~FileProcessor();

    QString inputPath() const { return m_inputPath; }
    QString outputPath() const { return m_outputPath; }
    QString fileMask() const { return m_fileMask; }
    QString xorKey() const { return m_xorKey; }
    bool deleteSource() const { return m_deleteSource; }
    bool overwriteOutput() const { return m_overwriteOutput; }
    QString currentFile() const { return m_currentFile; }
    qreal progress() const { return m_progress; }
    bool isProcessing() const { return m_isProcessing; }
    bool isPaused() const { return m_isPaused; }

    void setInputPath(const QString &path);
    void setOutputPath(const QString &path);
    void setFileMask(const QString &mask);
    void setXorKey(const QString &key);
    void setDeleteSource(bool deleteSource);
    void setOverwriteOutput(bool overwrite);

public slots:
    void startProcessing();
    void pauseProcessing();
    void resumeProcessing();
    void stopProcessing();
    void processSingleFile(const QString &filePath);

signals:
    void inputPathChanged();
    void outputPathChanged();
    void fileMaskChanged();
    void xorKeyChanged();
    void deleteSourceChanged();
    void overwriteOutputChanged();
    void currentFileChanged();
    void progressChanged();
    void isProcessingChanged();
    void isPausedChanged();
    void fileProcessed(const QString &inputFile, const QString &outputFile, bool success);
    void processingFinished();
    void statusMessage(const QString &message);

private slots:
    void onProgressChanged(qreal progress);
    void onCurrentFileChanged(const QString &fileName);
    void onStatusMessage(const QString &message);
    void onFileProcessed(const QString &inputFile, const QString &outputFile, bool success);
    void onProcessingFinished();

private:
    QString m_inputPath;
    QString m_outputPath;
    QString m_fileMask;
    QString m_xorKey;
    bool m_deleteSource;
    bool m_overwriteOutput;

    QString m_currentFile;
    qreal m_progress;
    bool m_isProcessing;
    bool m_isPaused;

    QThread m_workerThread;
    FileWorker *m_worker;
};

#endif
