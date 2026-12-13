import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import Trazo

ApplicationWindow {
    id: win
    width: 1100
    height: 760
    minimumWidth: 640
    minimumHeight: 460
    // Fullscreen from the start: a child traces with a whole arm, and a tiled
    // corner of the screen leaves letters too small for a finger. F11 leaves.
    visibility: Window.FullScreen
    title: "Trazo"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool celebrating: false
    property string flash: ""

    function stopCar() {
        carAnimation.stop()
        colorAnimation.stop()
        view.carVisible = false
        view.colorProgress = 0
        celebrating = false
    }
    function say(message) {
        flash = message
        flashTimer.restart()
    }
    function backToTracing() {
        view.forceActiveFocus()
    }

    // Ctrl+Q rather than Q: a child pressing keys shouldn't close the app.
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut {
        sequence: "F11"; context: Qt.ApplicationShortcut
        onActivated: win.visibility = win.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen
    }
    Shortcut { sequence: "Ctrl+Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; onActivated: backend.next() }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; onActivated: backend.next() }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; onActivated: backend.previous() }
    Shortcut { sequence: "Ctrl+R"; context: Qt.ApplicationShortcut; onActivated: backend.restart() }
    Shortcut { sequences: [StandardKey.Undo]; context: Qt.ApplicationShortcut; onActivated: backend.undo() }
    Shortcut { sequences: ["Ctrl+Shift+Z", StandardKey.Redo]; context: Qt.ApplicationShortcut; onActivated: backend.redo() }
    Shortcut {
        sequence: "Ctrl+L"; context: Qt.ApplicationShortcut
        onActivated: { backend.drawingMode = false; field.forceActiveFocus(); field.selectAll() }
    }
    Shortcut {
        sequence: "Ctrl+D"; context: Qt.ApplicationShortcut
        onActivated: { backend.drawingMode = !backend.drawingMode; win.backToTracing() }
    }
    Shortcut {
        sequence: "Escape"; context: Qt.ApplicationShortcut
        onActivated: win.helpVisible ? win.helpVisible = false : win.backToTracing()
    }

    Connections {
        target: backend
        function onTextChanged() { win.stopCar() }
        function onProgressChanged() { if (!backend.completed) win.stopCar() }
        // Letters get the car; drawings colour themselves in.
        function onFinished() {
            if (backend.drawingMode) {
                view.colorProgress = 0
                colorAnimation.restart()
            } else {
                view.carProgress = 0
                view.carVisible = true
                carAnimation.restart()
            }
        }
        function onMissed() { win.say(qsTr("Start at the green dot")) }
        function onLost() { win.say(qsTr("Oops! Go back to the green dot")) }
    }

    Timer { id: flashTimer; interval: 2500; onTriggered: win.flash = "" }

    NumberAnimation {
        id: carAnimation
        target: view
        property: "carProgress"
        from: 0
        to: 1
        duration: Math.max(2200, backend.journeyLength / 150 * 1000)
        easing.type: Easing.InOutSine
        onFinished: win.celebrating = true
    }

    NumberAnimation {
        id: colorAnimation
        target: view
        property: "colorProgress"
        from: 0
        to: 1
        duration: 1600
        easing.type: Easing.InOutQuad
        onFinished: win.celebrating = true
    }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                TabBar {
                    id: modes
                    Layout.preferredWidth: 280
                    currentIndex: backend.drawingMode ? 1 : 0
                    background: null
                    TabButton {
                        text: qsTr("Letters")
                        font.pixelSize: 18
                        onClicked: { backend.drawingMode = false; win.backToTracing() }
                    }
                    TabButton {
                        text: qsTr("Drawings")
                        font.pixelSize: 18
                        onClicked: { backend.drawingMode = true; win.backToTracing() }
                    }
                }
                ComboBox {
                    id: picker
                    visible: backend.drawingMode
                    Layout.preferredWidth: 260
                    font.pixelSize: 20
                    model: backend.drawingNames
                    currentIndex: backend.drawing
                    displayText: qsTr(currentText)
                    delegate: ItemDelegate {
                        required property string modelData
                        required property int index
                        width: picker.width
                        text: qsTr(modelData)
                        font.pixelSize: 18
                        highlighted: picker.highlightedIndex === index
                    }
                    onActivated: (index) => { backend.drawing = index; win.backToTracing() }
                }
                TextField {
                    id: field
                    visible: !backend.drawingMode
                    Layout.preferredWidth: 260
                    placeholderText: qsTr("Letter or word")
                    text: backend.text
                    maximumLength: 12
                    font.pixelSize: 22
                    onTextEdited: backend.text = text
                    onAccepted: win.backToTracing()
                }
                ToolButton {
                    text: "‹"
                    font.pixelSize: 28
                    onClicked: { backend.previous(); win.backToTracing() }
                    ToolTip.visible: hovered
                    ToolTip.text: backend.drawingMode ? qsTr("Previous drawing") : qsTr("Previous letter")
                }
                ToolButton {
                    text: "›"
                    font.pixelSize: 28
                    onClicked: { backend.next(); win.backToTracing() }
                    ToolTip.visible: hovered
                    ToolTip.text: backend.drawingMode ? qsTr("Next drawing") : qsTr("Next letter")
                }
                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 8
                    elide: Text.ElideRight
                    color: backend.missing !== "" ? "#ff6b6b" : "#8a8a93"
                    font.pixelSize: 15
                    text: backend.missing !== ""
                          ? qsTr("Trazo can't draw “%1” yet").arg(backend.missing)
                          : backend.strokeCount > 0 && !backend.completed
                            ? qsTr("Stroke %1 of %2").arg(Number(backend.currentStroke + 1).toLocaleString(Qt.locale(), 'f', 0))
                                                     .arg(Number(backend.strokeCount).toLocaleString(Qt.locale(), 'f', 0))
                            : ""
                }
                Button {
                    text: qsTr("Start over")
                    enabled: backend.started
                    flat: true
                    onClicked: { backend.restart(); win.backToTracing() }
                }
                ToolButton {
                    text: "?"
                    font.pixelSize: 20
                    onClicked: win.helpVisible = !win.helpVisible
                }
            }

            TraceView {
                id: view
                Layout.fillWidth: true
                Layout.fillHeight: true
                lesson: backend
                accent: theme.accent
                focus: true

                // Pressing a letter on the keyboard picks it, so a child can
                // choose without the text field.
                Keys.onPressed: (event) => {
                    if (!backend.drawingMode && event.text.length === 1 && event.text.trim() !== "" && event.text !== "?"
                            && !(event.modifiers & Qt.ControlModifier) && backend.supports(event.text)) {
                        backend.text = event.text
                        event.accepted = true
                    }
                }

                SequentialAnimation on pulse {
                    loops: Animation.Infinite
                    NumberAnimation { from: 0; to: 1; duration: 700; easing.type: Easing.InOutSine }
                    NumberAnimation { from: 1; to: 0; duration: 700; easing.type: Easing.InOutSine }
                }
            }

            // The hint, or the cheer once the car has arrived. It sits below
            // the letters so it never covers a descender.
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 52

                Label {
                    anchors.fill: parent
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    wrapMode: Text.WordWrap
                    visible: !win.celebrating
                    font.pixelSize: 20
                    color: win.flash !== "" ? "#ffb347" : "#c8c8d0"
                    text: win.flash !== "" ? win.flash
                        : backend.completed ? (backend.drawingMode ? qsTr("Let's colour it in!") : qsTr("Here comes the car!"))
                        : backend.strokeCount === 0 ? qsTr("Type a letter or a word to trace")
                        : backend.started ? qsTr("Keep going, follow the arrows")
                        : qsTr("Put your finger on the green dot and follow the arrows")
                }

                RowLayout {
                    anchors.centerIn: parent
                    spacing: 20
                    opacity: win.celebrating ? 1 : 0
                    visible: opacity > 0
                    scale: win.celebrating ? 1 : 0.8
                    Behavior on opacity { NumberAnimation { duration: 250 } }
                    Behavior on scale { NumberAnimation { duration: 350; easing.type: Easing.OutBack } }

                    Label {
                        text: qsTr("Great job!")
                        font.pixelSize: 36
                        font.bold: true
                        color: theme.accent
                    }
                    Button {
                        text: qsTr("Again")
                        font.pixelSize: 18
                        background: Rectangle {
                            implicitWidth: 120; implicitHeight: 48
                            radius: theme.radius
                            color: parent.down ? "#3a3a42" : parent.hovered ? "#32323a" : "#2a2a30"
                        }
                        onClicked: { backend.restart(); win.backToTracing() }
                    }
                    Button {
                        text: qsTr("Next") + "  ␣"
                        font.pixelSize: 18
                        Material.foreground: theme.accentForeground
                        background: Rectangle {
                            implicitWidth: 140; implicitHeight: 48
                            radius: theme.radius
                            color: theme.accent
                            opacity: parent.down ? 0.8 : 1
                        }
                        onClicked: { backend.next(); win.backToTracing() }
                    }
                }
            }
        }

        // Every shortcut, toggled with ?.
        Rectangle {
            anchors.fill: parent
            color: "#d90e0e10"
            visible: win.helpVisible
            MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }

            Rectangle {
                anchors.centerIn: parent
                width: helpGrid.implicitWidth + 64
                height: helpGrid.implicitHeight + 64
                radius: theme.radius
                color: "#1c1c21"
                border.color: "#33333a"

                GridLayout {
                    id: helpGrid
                    anchors.centerIn: parent
                    columns: 2
                    columnSpacing: 28
                    rowSpacing: 10

                    Repeater {
                        model: [
                            ["A–Z, 0–9", qsTr("Pick that letter")],
                            ["Ctrl+D", qsTr("Letters or drawings")],
                            ["Ctrl+L", qsTr("Type a letter or word")],
                            ["Space / →", qsTr("Next one")],
                            ["←", qsTr("Previous one")],
                            ["Ctrl+R", qsTr("Start over")],
                            ["Ctrl+Z", qsTr("Undo the last stroke")],
                            ["Ctrl+Shift+Z", qsTr("Redo")],
                            ["Esc", qsTr("Back to tracing")],
                            ["F11", qsTr("Fullscreen")],
                            ["?", qsTr("Show or hide shortcuts")],
                            ["Ctrl+Q", qsTr("Quit")]
                        ]
                        delegate: RowLayout {
                            Layout.columnSpan: 2
                            spacing: 28
                            Label {
                                Layout.preferredWidth: 140
                                text: modelData[0]
                                font.bold: true
                                color: theme.accent
                            }
                            Label { text: modelData[1]; color: "#e0e0e6" }
                        }
                    }
                }
            }
        }
    }
}
