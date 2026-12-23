// SPDX-License-Identifier: BSD-3-Clause

pragma ComponentBehavior: Bound

import QtQuick

import Nemo
import Nemo.Controls

ApplicationWindow {
    id: window

    // DialogRequest of the kind "app"
    required property var request

    title: qsTr("Open with")

    initialPage: Page {
        id: page

        headerTools: HeaderToolsLayout {
            title: qsTr("Open with")
        }

        Label {
            id: subjectLabel
            anchors {
                top: parent.top
                left: parent.left
                right: parent.right
                margins: Theme.itemSpacingMedium
            }
            visible: text !== ""
            text: window.request.subject
            elide: Text.ElideMiddle
            font.pixelSize: Theme.fontSizeSmall
        }

        ListView {
            id: appList
            anchors {
                top: subjectLabel.visible ? subjectLabel.bottom : parent.top
                topMargin: Theme.itemSpacingMedium
                left: parent.left
                right: parent.right
                bottom: cancelButton.top
                bottomMargin: Theme.itemSpacingMedium
            }
            clip: true
            model: window.request.apps

            delegate: ListViewItemWithActions {
                // ListViewItemWithActions reads index
                required property int index
                required property var modelData

                label: modelData.name
                description: modelData.id === window.request.lastChoice ? qsTr("Used last time") : ""
                icon: modelData.icon !== "" ? "image://appicon/" + encodeURIComponent(modelData.icon) : ""
                iconColorized: false
                showNext: false
                onClicked: window.request.acceptApp(modelData.id)
            }
        }

        Label {
            anchors.centerIn: appList
            visible: appList.count === 0
            text: qsTr("No app can open this")
        }

        Button {
            id: cancelButton
            anchors {
                bottom: parent.bottom
                horizontalCenter: parent.horizontalCenter
                bottomMargin: Theme.itemSpacingMedium
            }
            text: qsTr("Cancel")
            onClicked: window.request.cancel()
        }
    }
}
