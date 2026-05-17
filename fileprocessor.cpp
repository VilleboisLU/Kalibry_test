#include "fileprocessor.h"
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QDebug>
#include <QUuid>
#include <QThread>
#include <QCoreApplication>

FileWorker::FileWorker(QObject *parent)
    : QObject(parent)
    , m_deleteSource(false)
    , m_overwriteOutput(false)
    , m_isProcessing(false)
    , m_isPaused(false)
    , m_shouldStop(false)
{
}

void FileWorker::startProcessing()
{
    qDebug() << "FileWorker::startProcessing called";
    if (m_isProcessing) return;

    QDir dir(m_inputPath);
    if (!dir.exists()) {
        emit statusMessage("Input directory does not exist!");
        return;
    }

    QStringList filters;
    if (m_fileMask.contains('*') || m_fileMask.contains('?')) {
        filters << m_fileMask;
    } else {
        filters << m_fileMask;
    }

    QFileInfoList files = dir.entryInfoList(filters, QDir::Files);

    if (files.isEmpty()) {
        emit statusMessage("No files found matching the mask!");
        return;
    }

    m_filesToProcess.clear();
    for (const QFileInfo &fileInfo : files) {
        m_filesToProcess.append(fileInfo.absoluteFilePath());
    }

    m_isProcessing = true;
    m_shouldStop = false;
    m_isPaused = false;

    for (const QString &filePath : m_filesToProcess) {
        if (m_shouldStop) break;

        while (m_isPaused && !m_shouldStop) {
            QThread::msleep(100);
            QCoreApplication::processEvents();
        }

        if (m_shouldStop) break;

        if (!m_shouldStop) {
            processFile(filePath);
        }
    }

    m_isProcessing = false;
    emit processingFinished();
    emit statusMessage("Processing completed!");
}

void FileWorker::stopProcessing()
{
    qDebug() << "FileWorker::stopProcessing called";
    if (m_isProcessing) {
        m_shouldStop = true;
        m_isPaused = false;
        emit statusMessage("Stopping processing...");
    }
}

void FileWorker::pauseProcessing()
{
    qDebug() << "FileWorker::pauseProcessing called, m_isProcessing:" << m_isProcessing << "m_isPaused:" << m_isPaused;
    if (m_isProcessing && !m_isPaused) {
        m_isPaused = true;
        emit statusMessage("Processing paused");
        qDebug() << "Paused set to true";
    }
}

void FileWorker::resumeProcessing()
{
    qDebug() << "FileWorker::resumeProcessing called, m_isProcessing:" << m_isProcessing << "m_isPaused:" << m_isPaused;
    if (m_isProcessing && m_isPaused) {
        m_isPaused = false;
        emit statusMessage("Processing resumed");
        qDebug() << "Paused set to false";
    }
}

void FileWorker::processFile(const QString &inputFilePath)
{
    qDebug() << "FileWorker::processFile started:" << inputFilePath;

    QByteArray xorKeyBytes;
    if (!validateXorKey(m_xorKey, xorKeyBytes)) {
        emit statusMessage("Invalid XOR key! Must be 16 hex characters (8 bytes)");
        return;
    }

    emit currentFileChanged(inputFilePath);

    QString outputFilePath = generateOutputPath(inputFilePath);

    QFile inputFile(inputFilePath);
    if (!inputFile.open(QIODevice::ReadOnly)) {
        emit statusMessage(QString("Cannot open input file: %1").arg(inputFilePath));
        emit fileProcessed(inputFilePath, outputFilePath, false);
        return;
    }

    QFile outputFile(outputFilePath);
    if (outputFile.exists() && !m_overwriteOutput) {
        QFileInfo info(outputFilePath);
        QString baseName = info.baseName();
        QString suffix = info.suffix();
        int counter = 1;
        while (outputFile.exists()) {
            QString newPath;
            if (suffix.isEmpty()) {
                newPath = QString("%1/%2_%3")
                    .arg(info.path())
                    .arg(baseName)
                    .arg(counter++);
            } else {
                newPath = QString("%1/%2_%3.%4")
                    .arg(info.path())
                    .arg(baseName)
                    .arg(counter++)
                    .arg(suffix);
            }
            outputFile.setFileName(newPath);
        }
    }

    if (!outputFile.open(QIODevice::WriteOnly)) {
        emit statusMessage(QString("Cannot open output file: %1").arg(outputFilePath));
        inputFile.close();
        emit fileProcessed(inputFilePath, outputFilePath, false);
        return;
    }

    qint64 totalSize = inputFile.size();
    qint64 processedSize = 0;
    const qint64 bufferSize = 64 * 1024;
    QByteArray buffer;
    buffer.resize(static_cast<int>(bufferSize));

    emit progressChanged(0);

    qDebug() << "File size:" << totalSize << "bytes";

    int lastProgress = -1;

    while (processedSize < totalSize && !m_shouldStop) {
        while (m_isPaused && !m_shouldStop) {
            QThread::msleep(50);
            QCoreApplication::processEvents();
        }

        if (m_shouldStop) break;

        qint64 bytesToRead = qMin(bufferSize, totalSize - processedSize);
        qint64 bytesRead = inputFile.read(buffer.data(), bytesToRead);

        if (bytesRead <= 0) break;

        char *data = buffer.data();
        for (qint64 i = 0; i < bytesRead; ++i) {
            int keyIndex = static_cast<int>(i % 8);
            data[i] = data[i] ^ xorKeyBytes[keyIndex];
        }

        qint64 bytesWritten = outputFile.write(buffer.constData(), bytesRead);
        if (bytesWritten != bytesRead) {
            emit statusMessage("Error writing to output file!");
            break;
        }

        processedSize += bytesRead;

        int currentProgress = static_cast<int>((static_cast<double>(processedSize) / totalSize) * 100);
        if (currentProgress != lastProgress) {
            lastProgress = currentProgress;
            qreal progress = static_cast<qreal>(processedSize) / static_cast<qreal>(totalSize);
            emit progressChanged(progress);
            qDebug() << "Progress:" << currentProgress << "%";
            QCoreApplication::processEvents();
        }
    }

    inputFile.close();
    outputFile.close();

    if (m_shouldStop) {
        outputFile.remove();
        emit statusMessage(QString("Processing cancelled for: %1").arg(inputFilePath));
        emit fileProcessed(inputFilePath, outputFilePath, false);
        qDebug() << "Processing cancelled for:" << inputFilePath;
    } else {
        if (m_deleteSource) {
            inputFile.remove();
        }
        emit statusMessage(QString("Successfully processed: %1").arg(inputFilePath));
        emit fileProcessed(inputFilePath, outputFilePath, true);
        qDebug() << "Successfully processed:" << inputFilePath;
    }

    emit currentFileChanged("");
    emit progressChanged(0);
}

QString FileWorker::generateOutputPath(const QString &inputFilePath)
{
    QFileInfo inputInfo(inputFilePath);
    QString fileName = inputInfo.fileName();

    if (m_outputPath.isEmpty()) {
        return inputFilePath + ".xor";
    }

    QDir outputDir(m_outputPath);
    if (!outputDir.exists()) {
        outputDir.mkpath(".");
    }

    return outputDir.filePath(fileName);
}

bool FileWorker::validateXorKey(const QString &key, QByteArray &outBytes)
{
    QString cleanedKey = key.trimmed();
    cleanedKey.remove(' ');
    cleanedKey.remove("0x");
    cleanedKey.remove("0X");

    if (cleanedKey.length() != 16) {
        qDebug() << "Invalid key length:" << cleanedKey.length();
        return false;
    }

    outBytes = QByteArray::fromHex(cleanedKey.toLatin1());
    bool ok = (outBytes.size() == 8);
    qDebug() << "Key validated, bytes:" << outBytes.toHex();
    return ok;
}

FileProcessor::FileProcessor(QObject *parent)
    : QObject(parent)
    , m_deleteSource(false)
    , m_overwriteOutput(false)
    , m_progress(0)
    , m_isProcessing(false)
    , m_isPaused(false)
{
    m_worker = new FileWorker();
    m_worker->moveToThread(&m_workerThread);

    connect(&m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_worker, &FileWorker::progressChanged, this, &FileProcessor::onProgressChanged);
    connect(m_worker, &FileWorker::currentFileChanged, this, &FileProcessor::onCurrentFileChanged);
    connect(m_worker, &FileWorker::statusMessage, this, &FileProcessor::onStatusMessage);
    connect(m_worker, &FileWorker::fileProcessed, this, &FileProcessor::onFileProcessed);
    connect(m_worker, &FileWorker::processingFinished, this, &FileProcessor::onProcessingFinished);

    m_workerThread.start();
}

FileProcessor::~FileProcessor()
{
    qDebug() << "FileProcessor destructor called, stopping worker...";
    if (m_worker) {
        m_worker->stopProcessing();
    }
    m_workerThread.quit();
    m_workerThread.wait();
    qDebug() << "FileProcessor destroyed";
}

void FileProcessor::setInputPath(const QString &path)
{
    if (m_inputPath != path) {
        m_inputPath = path;
        emit inputPathChanged();
    }
}

void FileProcessor::setOutputPath(const QString &path)
{
    if (m_outputPath != path) {
        m_outputPath = path;
        emit outputPathChanged();
    }
}

void FileProcessor::setFileMask(const QString &mask)
{
    if (m_fileMask != mask) {
        m_fileMask = mask;
        emit fileMaskChanged();
    }
}

void FileProcessor::setXorKey(const QString &key)
{
    if (m_xorKey != key) {
        m_xorKey = key;
        emit xorKeyChanged();
    }
}

void FileProcessor::setDeleteSource(bool deleteSource)
{
    if (m_deleteSource != deleteSource) {
        m_deleteSource = deleteSource;
        emit deleteSourceChanged();
    }
}

void FileProcessor::setOverwriteOutput(bool overwrite)
{
    if (m_overwriteOutput != overwrite) {
        m_overwriteOutput = overwrite;
        emit overwriteOutputChanged();
    }
}

void FileProcessor::startProcessing()
{
    qDebug() << "FileProcessor::startProcessing called";
    if (m_isProcessing) return;

    m_isProcessing = true;
    m_isPaused = false;
    emit isProcessingChanged();
    emit isPausedChanged();

    m_worker->setInputPath(m_inputPath);
    m_worker->setOutputPath(m_outputPath);
    m_worker->setFileMask(m_fileMask);
    m_worker->setXorKey(m_xorKey);
    m_worker->setDeleteSource(m_deleteSource);
    m_worker->setOverwriteOutput(m_overwriteOutput);

    QMetaObject::invokeMethod(m_worker, "startProcessing", Qt::QueuedConnection);
}

void FileProcessor::pauseProcessing()
{
    qDebug() << "FileProcessor::pauseProcessing called, isProcessing:" << m_isProcessing << "isPaused:" << m_isPaused;
    if (m_isProcessing && !m_isPaused) {
        m_isPaused = true;
        emit isPausedChanged();
        QMetaObject::invokeMethod(m_worker, "pauseProcessing", Qt::QueuedConnection);
        emit statusMessage("Pausing...");
        qDebug() << "Pause requested";
    }
}

void FileProcessor::resumeProcessing()
{
    qDebug() << "FileProcessor::resumeProcessing called, isProcessing:" << m_isProcessing << "isPaused:" << m_isPaused;
    if (m_isProcessing && m_isPaused) {
        m_isPaused = false;
        emit isPausedChanged();
        QMetaObject::invokeMethod(m_worker, "resumeProcessing", Qt::QueuedConnection);
        emit statusMessage("Resuming...");
        qDebug() << "Resume requested";
    }
}

void FileProcessor::stopProcessing()
{
    qDebug() << "FileProcessor::stopProcessing called";
    if (m_isProcessing) {
        QMetaObject::invokeMethod(m_worker, "stopProcessing", Qt::QueuedConnection);
        m_isPaused = false;
        emit isPausedChanged();
    }
}

void FileProcessor::processSingleFile(const QString &filePath)
{
    qDebug() << "FileProcessor::processSingleFile called:" << filePath;
    if (m_isProcessing) {
        emit statusMessage("Already processing, please wait...");
        return;
    }

    QFileInfo info(filePath);
    m_inputPath = info.path();
    m_fileMask = info.fileName();

    m_isProcessing = true;
    m_isPaused = false;
    emit isProcessingChanged();
    emit isPausedChanged();

    qDebug() << "Setting XOR key in worker:" << m_xorKey;

    m_worker->setInputPath(m_inputPath);
    m_worker->setOutputPath(m_outputPath);
    m_worker->setFileMask(m_fileMask);
    m_worker->setXorKey(m_xorKey);
    m_worker->setDeleteSource(m_deleteSource);
    m_worker->setOverwriteOutput(m_overwriteOutput);

    QMetaObject::invokeMethod(m_worker, "startProcessing", Qt::QueuedConnection);
}

void FileProcessor::onProgressChanged(qreal progress)
{
    m_progress = progress;
    emit progressChanged();
}

void FileProcessor::onCurrentFileChanged(const QString &fileName)
{
    m_currentFile = fileName;
    emit currentFileChanged();
}

void FileProcessor::onStatusMessage(const QString &message)
{
    emit statusMessage(message);
}

void FileProcessor::onFileProcessed(const QString &inputFile, const QString &outputFile, bool success)
{
    emit fileProcessed(inputFile, outputFile, success);
}

void FileProcessor::onProcessingFinished()
{
    qDebug() << "FileProcessor::onProcessingFinished called";
    m_isProcessing = false;
    m_isPaused = false;
    emit processingFinished();
    emit isProcessingChanged();
    emit isPausedChanged();
}
