import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtQuick.Dialogs 1.2

Rectangle {
    id: root
    property var theme
    property string inputDir: ""
    property string outputDir: ""
    property string fileMask: "*.txt"
    property string xorKey: "1234567890ABCDEF"
    property bool deleteSource: false
    property bool overwriteOutput: false
    property bool timerEnabled: false
    property int timerInterval: 5000

    signal startProcessing()
    signal startWatching()

    color: theme ? theme.surface : "#3c3c3c"
    border.color: theme ? theme.border : "#555555"
    radius: 5

    Component.onCompleted: {
        console.log("SettingsPanel loaded")
        inputDirField.text = root.inputDir
        outputDirField.text = root.outputDir
        maskField.text = root.fileMask
        keyField.text = root.xorKey
        deleteCheck.checked = root.deleteSource
        overwriteCheck.checked = root.overwriteOutput
        timerCheck.checked = root.timerEnabled
        intervalField.text = root.timerInterval.toString()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 15
        spacing: 10

        Text {
            text: "Settings"
            color: theme ? theme.text : "#ffffff"
            font.bold: true
            font.pixelSize: 18
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Input Directory:";
                color: theme ? theme.text : "#ffffff"
                Layout.preferredWidth: 120
            }

            TextField {
                id: inputDirField
                Layout.fillWidth: true
                placeholderText: "Select input directory"
                color: theme ? theme.text : "#ffffff"
                background: Rectangle {
                    color: theme ? theme.background : "#2b2b2b"
                    border.color: theme ? theme.border : "#555555"
                    radius: 3
                }
                onTextChanged: root.inputDir = text
            }

            Button {
                text: "Browse"
                onClicked: inputDirDialog.open()
                background: Rectangle {
                    color: theme ? theme.button : "#4caf50"
                    radius: 3
                }
                contentItem: Text {
                    text: parent.text
                    color: theme ? theme.text : "#ffffff"
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Output Directory:";
                color: theme ? theme.text : "#ffffff"
                Layout.preferredWidth: 120
            }

            TextField {
                id: outputDirField
                Layout.fillWidth: true
                placeholderText: "Select output directory"
                color: theme ? theme.text : "#ffffff"
                background: Rectangle {
                    color: theme ? theme.background : "#2b2b2b"
                    border.color: theme ? theme.border : "#555555"
                    radius: 3
                }
                onTextChanged: root.outputDir = text
            }

            Button {
                text: "Browse"
                onClicked: outputDirDialog.open()
                background: Rectangle {
                    color: theme ? theme.button : "#4caf50"
                    radius: 3
                }
                contentItem: Text {
                    text: parent.text
                    color: theme ? theme.text : "#ffffff"
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "File Mask:";
                color: theme ? theme.text : "#ffffff"
                Layout.preferredWidth: 120
            }

            TextField {
                id: maskField
                Layout.fillWidth: true
                placeholderText: "e.g., *.txt, test.bin"
                text: root.fileMask
                color: theme ? theme.text : "#ffffff"
                background: Rectangle {
                    color: theme ? theme.background : "#2b2b2b"
                    border.color: theme ? theme.border : "#555555"
                    radius: 3
                }
                onTextChanged: root.fileMask = text
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "XOR Key (8 bytes hex):";
                color: theme ? theme.text : "#ffffff"
                Layout.preferredWidth: 120
            }

            TextField {
                id: keyField
                Layout.fillWidth: true
                placeholderText: "16 hex characters"
                text: root.xorKey
                maximumLength: 16
                color: theme ? theme.text : "#ffffff"
                background: Rectangle {
                    color: theme ? theme.background : "#2b2b2b"
                    border.color: theme ? theme.border : "#555555"
                    radius: 3
                }
                onTextChanged: root.xorKey = text.toUpperCase()
                validator: RegExpValidator { regExp: /[0-9A-Fa-f]*/ }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 20

            Text {
                text: "Options:";
                color: theme ? theme.text : "#ffffff"
                Layout.preferredWidth: 120
            }

            CheckBox {
                id: deleteCheck
                text: "Delete source files"
                checked: root.deleteSource
                onCheckedChanged: root.deleteSource = checked

                indicator: Rectangle {
                    implicitWidth: 20
                    implicitHeight: 20
                    x: deleteCheck.leftPadding
                    y: parent.height / 2 - height / 2
                    radius: 3
                    border.color: theme ? theme.border : "#555555"
                    color: deleteCheck.checked ? (theme ? theme.button : "#4caf50") : (theme ? theme.background : "#2b2b2b")

                    Rectangle {
                        width: 12
                        height: 12
                        x: 4
                        y: 4
                        radius: 2
                        color: theme ? theme.text : "#ffffff"
                        visible: deleteCheck.checked
                    }
                }

                contentItem: Text {
                    text: deleteCheck.text
                    color: theme ? theme.text : "#ffffff"
                    leftPadding: deleteCheck.indicator.width + deleteCheck.spacing
                }
            }

            CheckBox {
                id: overwriteCheck
                text: "Overwrite existing"
                checked: root.overwriteOutput
                onCheckedChanged: root.overwriteOutput = checked

                indicator: Rectangle {
                    implicitWidth: 20
                    implicitHeight: 20
                    x: overwriteCheck.leftPadding
                    y: parent.height / 2 - height / 2
                    radius: 3
                    border.color: theme ? theme.border : "#555555"
                    color: overwriteCheck.checked ? (theme ? theme.button : "#4caf50") : (theme ? theme.background : "#2b2b2b")

                    Rectangle {
                        width: 12
                        height: 12
                        x: 4
                        y: 4
                        radius: 2
                        color: theme ? theme.text : "#ffffff"
                        visible: overwriteCheck.checked
                    }
                }

                contentItem: Text {
                    text: overwriteCheck.text
                    color: theme ? theme.text : "#ffffff"
                    leftPadding: overwriteCheck.indicator.width + overwriteCheck.spacing
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 20

            Text {
                text: "Timer Mode:";
                color: theme ? theme.text : "#ffffff"
                Layout.preferredWidth: 120
            }

            CheckBox {
                id: timerCheck
                text: "Enable periodic scanning"
                checked: root.timerEnabled
                onCheckedChanged: {
                    root.timerEnabled = checked
                    intervalRow.visible = checked
                }

                indicator: Rectangle {
                    implicitWidth: 20
                    implicitHeight: 20
                    x: timerCheck.leftPadding
                    y: parent.height / 2 - height / 2
                    radius: 3
                    border.color: theme ? theme.border : "#555555"
                    color: timerCheck.checked ? (theme ? theme.button : "#4caf50") : (theme ? theme.background : "#2b2b2b")

                    Rectangle {
                        width: 12
                        height: 12
                        x: 4
                        y: 4
                        radius: 2
                        color: theme ? theme.text : "#ffffff"
                        visible: timerCheck.checked
                    }
                }

                contentItem: Text {
                    text: timerCheck.text
                    color: theme ? theme.text : "#ffffff"
                    leftPadding: timerCheck.indicator.width + timerCheck.spacing
                }
            }
        }

        RowLayout {
            id: intervalRow
            Layout.fillWidth: true
            spacing: 20
            visible: root.timerEnabled

            Text {
                text: "Interval (ms):";
                color: theme ? theme.text : "#ffffff"
                Layout.preferredWidth: 120
            }

            TextField {
                id: intervalField
                text: root.timerInterval.toString()
                width: 100
                color: theme ? theme.text : "#ffffff"
                background: Rectangle {
                    color: theme ? theme.background : "#2b2b2b"
                    border.color: theme ? theme.border : "#555555"
                    radius: 3
                }
                onTextChanged: {
                    var value = parseInt(text)
                    if (!isNaN(value) && value >= 1000 && value <= 60000) {
                        root.timerInterval = value
                        fileWatcher.interval = value
                    }
                }
                validator: IntValidator { bottom: 1000; top: 60000 }
            }
        }

        Button {
            text: "Process Now"
            Layout.fillWidth: true
            Layout.topMargin: 10
            height: 40

            background: Rectangle {
                color: theme ? theme.button : "#4caf50"
                radius: 5
            }

            contentItem: Text {
                text: parent.text
                color: theme ? theme.text : "#ffffff"
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            onClicked: {
                console.log("Process Now clicked")
                console.log("Input dir:", root.inputDir)
                console.log("Output dir:", root.outputDir)
                console.log("Mask:", root.fileMask)
                console.log("Key:", root.xorKey)

                if (timerCheck.checked) {
                    root.startWatching()
                } else {
                    root.startProcessing()
                }
            }
        }
    }

    FileDialog {
        id: inputDirDialog
        title: "Select Input Directory"
        selectFolder: true
        onAccepted: {
            var path = folder.toString()
            path = path.replace("file:///", "").replace("file://", "")
            inputDirField.text = path
            console.log("Selected input dir:", path)
        }
    }

    FileDialog {
        id: outputDirDialog
        title: "Select Output Directory"
        selectFolder: true
        onAccepted: {
            var path = folder.toString()
            path = path.replace("file:///", "").replace("file://", "")
            outputDirField.text = path
            console.log("Selected output dir:", path)
        }
    }
}
