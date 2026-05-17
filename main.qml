import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtQuick.Window 2.12
import FileProcessor 1.0
import FileWatcher 1.0

ApplicationWindow {
    id: mainWindow
    width: 1280
    height: 800
    visible: true
    title: "XOR File Processor"

    property bool isClosing: false

    onClosing: {
        console.log("Application closing, stopping all processes...")
        isClosing = true
        fileWatcher.stopWatching()
        fileProcessor.stopProcessing()
        close.accepted = true
    }

    property string currentTheme: "dark"
    property bool autoReprocess: true

    QtObject {
        id: darkTheme
        property color background: "#2b2b2b"
        property color surface: "#3c3c3c"
        property color text: "#ffffff"
        property color textSecondary: "#aaaaaa"
        property color border: "#555555"
        property color button: "#4caf50"
        property color buttonHover: "#66bb6a"
        property color progress: "#4caf50"
        property color accent: "#2196f3"
    }

    QtObject {
        id: lightTheme
        property color background: "#f5f5f5"
        property color surface: "#ffffff"
        property color text: "#000000"
        property color textSecondary: "#666666"
        property color border: "#dddddd"
        property color button: "#4caf50"
        property color buttonHover: "#66bb6a"
        property color progress: "#4caf50"
        property color accent: "#2196f3"
    }

    function getTheme() {
        return currentTheme === "dark" ? darkTheme : lightTheme
    }

    background: Rectangle {
        color: getTheme().background
    }

    Button {
        id: themeSwitcher
        anchors {
            top: parent.top
            right: parent.right
            margins: 10
        }
        width: 100
        height: 30
        text: currentTheme === "dark" ? "☀️ Light" : "🌙 Dark"
        background: Rectangle {
            color: getTheme().button
            radius: 5
        }
        contentItem: Text {
            text: parent.text
            color: getTheme().text
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        onClicked: {
            currentTheme = currentTheme === "dark" ? "light" : "dark"
        }
    }

    Button {
        id: autoReprocessBtn
        anchors {
            top: parent.top
            right: themeSwitcher.left
            rightMargin: 10
            margins: 10
        }
        width: 120
        height: 30
        text: autoReprocess ? "Auto: ON" : "Auto: OFF"
        background: Rectangle {
            color: autoReprocess ? getTheme().progress : getTheme().accent
            radius: 5
        }
        contentItem: Text {
            text: parent.text
            color: getTheme().text
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        onClicked: {
            autoReprocess = !autoReprocess
            console.log("Auto reprocess:", autoReprocess)
            if (autoReprocess && !fileProcessor.isProcessing) {
                fileWatcher.clearProcessedFiles()
                fileWatcher.setReprocessAll(true)
            }
        }
    }

    Button {
        id: forceProcessBtn
        anchors {
            top: parent.top
            right: autoReprocessBtn.left
            rightMargin: 10
            margins: 10
        }
        width: 120
        height: 30
        text: "Force Process"
        background: Rectangle {
            color: getTheme().button
            radius: 5
        }
        contentItem: Text {
            text: parent.text
            color: getTheme().text
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        onClicked: {
            console.log("Force process clicked")
            if (!fileProcessor.isProcessing) {
                fileWatcher.clearProcessedFiles()
                fileWatcher.setReprocessAll(true)
            }
        }
    }

    ColumnLayout {
        anchors {
            fill: parent
            margins: 20
            topMargin: 60
        }
        spacing: 15

        SettingsPanel {
            id: settingsPanel
            Layout.fillWidth: true
            Layout.preferredHeight: 420
            theme: getTheme()

            onStartProcessing: {
                console.log("Start processing signal received")
                console.log("XOR Key from settings:", xorKey)
                fileWatcher.setProcessingInProgress(true)
                fileProcessor.inputPath = inputDir
                fileProcessor.outputPath = outputDir
                fileProcessor.fileMask = fileMask
                fileProcessor.xorKey = xorKey
                fileProcessor.deleteSource = deleteSource
                fileProcessor.overwriteOutput = overwriteOutput
                fileProcessor.startProcessing()
            }

            onStartWatching: {
                console.log("Start watching signal received")
                console.log("XOR Key from settings for watching:", xorKey)
                fileProcessor.xorKey = xorKey
                fileWatcher.startWatching(inputDir, fileMask)
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 150
            color: getTheme().surface
            border.color: getTheme().border
            radius: 5

            ColumnLayout {
                anchors {
                    fill: parent
                    margins: 10
                }
                spacing: 10

                Text {
                    text: "Current Processing"
                    color: getTheme().text
                    font.bold: true
                    font.pixelSize: 16
                }

                Text {
                    text: fileProcessor.currentFile || "No file processing"
                    color: getTheme().text
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 20
                    radius: 3
                    border.color: getTheme().border
                    border.width: 1
                    color: getTheme().background

                    Rectangle {
                        width: parent.width * fileProcessor.progress
                        height: parent.height
                        radius: 3
                        color: getTheme().progress

                        Behavior on width {
                            NumberAnimation { duration: 100 }
                        }
                    }
                }

                Text {
                    text: Math.round(fileProcessor.progress * 100) + "%"
                    color: getTheme().text
                    horizontalAlignment: Text.AlignHCenter
                    Layout.fillWidth: true
                    font.bold: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Button {
                        text: "Start"
                        enabled: !fileProcessor.isProcessing
                        background: Rectangle {
                            color: enabled ? getTheme().button : getTheme().surface
                            radius: 5
                        }
                        contentItem: Text {
                            text: parent.text
                            color: enabled ? getTheme().text : getTheme().border
                            horizontalAlignment: Text.AlignHCenter
                        }
                        onClicked: {
                            console.log("Start button clicked")
                            settingsPanel.startProcessing()
                        }
                    }

                    Button {
                        text: "Pause"
                        enabled: fileProcessor.isProcessing && !fileProcessor.isPaused
                        background: Rectangle {
                            color: enabled ? getTheme().button : getTheme().surface
                            radius: 5
                        }
                        contentItem: Text {
                            text: parent.text
                            color: enabled ? getTheme().text : getTheme().border
                            horizontalAlignment: Text.AlignHCenter
                        }
                        onClicked: {
                            console.log("Pause button clicked")
                            fileProcessor.pauseProcessing()
                        }
                    }

                    Button {
                        text: "Resume"
                        enabled: fileProcessor.isProcessing && fileProcessor.isPaused
                        background: Rectangle {
                            color: enabled ? getTheme().button : getTheme().surface
                            radius: 5
                        }
                        contentItem: Text {
                            text: parent.text
                            color: enabled ? getTheme().text : getTheme().border
                            horizontalAlignment: Text.AlignHCenter
                        }
                        onClicked: {
                            console.log("Resume button clicked")
                            fileProcessor.resumeProcessing()
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: getTheme().surface
            border.color: getTheme().border
            radius: 5

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 40
                    color: getTheme().surface

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 1
                        color: getTheme().border
                    }

                    Text {
                        anchors {
                            left: parent.left
                            verticalCenter: parent.verticalCenter
                            margins: 10
                        }
                        text: "Recent Files"
                        color: getTheme().text
                        font.bold: true
                        font.pixelSize: 14
                    }
                }

                ListView {
                    id: recentFilesList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: recentFilesModel

                    delegate: Rectangle {
                        width: parent.width
                        height: 50
                        color: index % 2 === 0 ? getTheme().surface : Qt.darker(getTheme().surface, 1.05)

                        Row {
                            anchors {
                                fill: parent
                                margins: 10
                            }
                            spacing: 10

                            Column {
                                width: parent.width - 50
                                spacing: 5

                                Text {
                                    width: parent.width
                                    text: model.path || ""
                                    color: getTheme().text
                                    font.pixelSize: 12
                                    elide: Text.ElideMiddle
                                }

                                Text {
                                    text: model.timeAgo || ""
                                    color: getTheme().textSecondary
                                    font.pixelSize: 10
                                }
                            }

                            Rectangle {
                                width: 10
                                height: 10
                                radius: 5
                                anchors.verticalCenter: parent.verticalCenter
                                color: model.processed ? getTheme().progress : getTheme().accent
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: false
                        }
                    }
                }
            }
        }
    }

    FileProcessor {
        id: fileProcessor

        xorKey: "1234567890ABCDEF"

        onStatusMessage: {
            console.log("Status:", message)
        }

        onFileProcessed: {
            console.log("File processed:", inputFile, "Success:", success)
            if (success && !mainWindow.isClosing) {
                fileWatcher.markFileProcessed(inputFile)
            }
            if (!mainWindow.isClosing) {
                fileWatcher.addRecentFile(inputFile, success)
            }
        }

        onProcessingFinished: {
            console.log("Processing finished")
            if (!mainWindow.isClosing) {
                fileWatcher.setProcessingInProgress(false)

                if (autoReprocess && !mainWindow.isClosing) {
                    console.log("Auto reprocess enabled, clearing and restarting...")
                    fileWatcher.clearProcessedFiles()
                    fileWatcher.setReprocessAll(true)
                }
            }
        }

        onIsProcessingChanged: {
            console.log("Is processing:", isProcessing)
            if (!isProcessing && !mainWindow.isClosing) {
                fileWatcher.setProcessingInProgress(false)
            }
        }

        onProgressChanged: {
        }
    }

    FileWatcher {
        id: fileWatcher

        interval: 5000

        onNewFileDetected: {
            if (!mainWindow.isClosing && !fileProcessor.isProcessing) {
                console.log("New file detected:", filePath)
                setProcessingInProgress(true)
                fileProcessor.processSingleFile(filePath)
            }
        }

        onRecentFilesUpdated: {
            if (!mainWindow.isClosing) {
                console.log("Recent files updated, count:", files.length)
                recentFilesModel.clear()
                for (var i = 0; i < files.length; i++) {
                    recentFilesModel.append(files[i])
                }
            }
        }
    }

    ListModel {
        id: recentFilesModel
    }
}
