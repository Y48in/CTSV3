import QtQuick
import QtQuick.VirtualKeyboard

import ctsBackend_qml 1.0
import ctsClient_qml 1.0

Window {
    id: window
    width: 1400
    height: 480
    visible: true
    title: qsTr("CTS")

    // InputPanel {
    //     id: inputPanel
    //     z: 99
    //     x: 0
    //     y: window.height
    //     width: window.width

    //     states: State {
    //         name: "visible"
    //         when: inputPanel.active
    //         PropertyChanges {
    //             target: inputPanel
    //             y: window.height - inputPanel.height
    //         }
    //     }
    //     transitions: Transition {
    //         from: ""
    //         to: "visible"
    //         reversible: true
    //         ParallelAnimation {
    //             NumberAnimation {
    //                 properties: "y"
    //                 duration: 250
    //                 easing.type: Easing.InOutQuad
    //             }
    //         }
    //     }
    // }

    QMLStrategyTester {
        anchors.fill: parent
    }
}
