// SPDX-License-Identifier: BSD-3-Clause

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as Controls
import Qt.labs.folderlistmodel

import Nemo
import Nemo.Controls

ApplicationWindow {
    id: window

    // DialogRequest of the kind "open", "save" or "savefiles"
    required property var request

    readonly property bool saving: request.kind === "save"
    readonly property bool choosingFolder: request.directory
    property string currentFolder: request.folder
    property int filterIndex: request.currentFilter
    // Files shown with a thumbnail
    readonly property var pictureSuffixes: ["jpg", "jpeg", "png", "gif", "webp", "bmp"]
    // Paths of the chosen files when several can be chosen
    property var selectedPaths: []
    readonly property string savePath: currentFolder.replace(/\/$/, "") + "/" + nameField.text

    title: request.title !== "" ? request.title : defaultTitle()

    function defaultTitle() {
        if (saving) {
            return qsTr("Save file")
        }
        if (choosingFolder) {
            return qsTr("Choose folder")
        }
        return request.multiple ? qsTr("Open files") : qsTr("Open file")
    }

    function acceptText() {
        if (request.acceptLabel !== "") {
            return request.acceptLabel
        }
        if (saving) {
            return qsTr("Save")
        }
        if (choosingFolder) {
            return qsTr("Choose this folder")
        }
        return qsTr("Open")
    }

    function toggleSelected(path) {
        var paths = selectedPaths.slice()
        var index = paths.indexOf(path)
        if (index >= 0) {
            paths.splice(index, 1)
        } else {
            paths.push(path)
        }
        selectedPaths = paths
    }

    function accept() {
        if (saving) {
            request.acceptFiles([savePath], filterIndex)
        } else if (choosingFolder) {
            request.acceptFiles([currentFolder], filterIndex)
        } else {
            request.acceptFiles(selectedPaths, filterIndex)
        }
    }

    function fileClicked(path, isDir) {
        if (isDir) {
            currentFolder = path
            selectedPaths = []
        } else if (saving) {
            nameField.text = path.substring(path.lastIndexOf("/") + 1)
        } else if (request.multiple) {
            toggleSelected(path)
        } else {
            request.acceptFiles([path], filterIndex)
        }
    }

    initialPage: Page {
        id: page

        headerTools: HeaderToolsLayout {
            title: window.title
            tools: [
                ToolButton {
                    iconSource: "image://theme/arrow-up"
                    enabled: window.currentFolder !== "/"
                    onClicked: window.fileClicked(window.request.pathForUrl(folderModel.parentFolder), true)
                },
                ToolButton {
                    iconSource: "image://theme/home"
                    onClicked: window.fileClicked(window.request.homeFolder, true)
                }
            ]
        }

        Rectangle {
            id: folderBar
            anchors {
                top: parent.top
                left: parent.left
                right: parent.right
            }
            height: Theme.itemHeightMedium
            color: Theme.accentColor

            Label {
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: Theme.itemSpacingSmall
                }
                text: window.currentFolder
                elide: Text.ElideLeft
            }
        }

        Button {
            id: filterButton
            objectName: "filterButton"
            anchors {
                top: folderBar.bottom
                topMargin: Theme.itemSpacingSmall
                horizontalCenter: parent.horizontalCenter
            }
            visible: !window.choosingFolder && window.request.filterNames.length > 0
            enabled: window.request.filterNames.length > 1
            text: window.request.filterNames[window.filterIndex] ?? ""
            onClicked: filterMenu.open()
        }

        Controls.Popup {
            id: filterMenu
            objectName: "filterMenu"
            parent: Controls.Overlay.overlay
            anchors.centerIn: parent
            width: parent.width - 2 * Theme.itemSpacingLarge
            height: Math.min(filterList.contentHeight, parent.height - 2 * Theme.itemSpacingLarge)
            modal: true
            padding: 0
            background: Rectangle {
                color: Theme.backgroundColor
                border.color: Theme.accentColor
            }

            contentItem: ListView {
                id: filterList
                clip: true
                model: window.request.filterNames
                delegate: ListViewItemWithActions {
                    required property int index
                    required property string modelData

                    objectName: "filter" + index
                    width: filterList.width
                    label: modelData
                    showNext: false
                    iconVisible: false
                    selected: index === window.filterIndex
                    onClicked: {
                        window.filterIndex = index
                        filterMenu.close()
                    }
                }
            }
        }

        ListView {
            id: fileList
            anchors {
                top: filterButton.visible ? filterButton.bottom : folderBar.bottom
                topMargin: Theme.itemSpacingSmall
                left: parent.left
                right: parent.right
                bottom: bottomArea.top
            }
            clip: true

            model: FolderListModel {
                id: folderModel
                folder: window.request.urlForPath(window.currentFolder)
                showDirsFirst: true
                showDotAndDotDot: false
                showFiles: !window.choosingFolder
                nameFilters: window.choosingFolder ? [] : window.request.filterPatterns(window.filterIndex)
                caseSensitive: false
            }

            delegate: ListViewItemWithActions {
                id: fileItem

                // ListViewItemWithActions reads index
                required property int index
                required property string fileName
                required property string filePath
                required property url fileUrl
                required property string fileSuffix
                required property bool fileIsDir
                readonly property bool isPicture: window.pictureSuffixes.indexOf(fileSuffix.toLowerCase()) >= 0

                objectName: fileName
                label: fileName
                icon: fileIsDir ? "image://theme/folder-o" : isPicture ? fileUrl : "image://theme/file-o"
                // Pictures load in the background: a folder of camera photos would block the list
                iconDelegate: Component {
                    Image {
                        width: parent.width
                        height: parent.height
                        source: fileItem.icon
                        sourceSize.width: width
                        sourceSize.height: height
                        fillMode: fileItem.isPicture ? Image.PreserveAspectCrop : Image.PreserveAspectFit
                        asynchronous: fileItem.isPicture
                    }
                }
                showNext: fileIsDir
                selected: window.selectedPaths.indexOf(filePath) >= 0
                onClicked: window.fileClicked(filePath, fileIsDir)
            }
        }

        Label {
            anchors.centerIn: fileList
            visible: fileList.count === 0 && folderModel.status === FolderListModel.Ready
            text: window.choosingFolder ? qsTr("No folders here") : qsTr("No files here")
        }

        Column {
            id: bottomArea
            anchors {
                left: parent.left
                right: parent.right
                bottom: parent.bottom
                margins: Theme.itemSpacingMedium
            }
            spacing: Theme.itemSpacingSmall

            TextField {
                id: nameField
                width: parent.width
                visible: window.saving
                text: window.request.currentName
                placeholderText: qsTr("File name")
            }

            Label {
                width: parent.width
                visible: window.saving && nameField.text !== "" && window.request.fileExists(window.savePath)
                text: qsTr("A file with this name exists and will be replaced")
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.itemSpacingMedium

                Button {
                    text: qsTr("Cancel")
                    onClicked: window.request.cancel()
                }

                Button {
                    primary: true
                    // Opening one file needs only a tap on it
                    visible: window.saving || window.choosingFolder || window.request.multiple
                    enabled: window.saving ? nameField.text !== ""
                                           : window.choosingFolder || window.selectedPaths.length > 0
                    text: window.acceptText()
                    onClicked: window.accept()
                }
            }
        }
    }
}
