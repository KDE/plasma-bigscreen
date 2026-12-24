// SPDX-FileCopyrightText: 2025 Devin Lin <devin@kde.org>
// SPDX-License-Identifier: LGPL-2.0-or-later

import QtQuick
import QtQuick.Layouts
import QtQuick.Effects
import QtQuick.Window
import QtQuick.Controls as QQC2

import org.kde.plasma.plasmoid
import org.kde.plasma.private.nanoshell as NanoShell

import org.kde.milou as Milou
import org.kde.kirigami as Kirigami
import org.kde.layershell as LayerShell
import org.kde.bigscreen as Bigscreen
import org.kde.bigscreen.ui as BigscreenUI

Window {
    id: root

    LayerShell.Window.scope: "utility"
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight | LayerShell.Window.AnchorBottom
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.exclusionZone: -1

    flags: Qt.FramelessWindowHint
    color: 'transparent'

    function showOverlay() {
        queryField.clear();
        root.showFullScreen();
    }

    function hideOverlay() {
        root.close();
    }

    onActiveChanged: {
        if (!active) {
            hideOverlay();
        }
    }

    onVisibleChanged: {
        // Fade in when window is opening
        if (visible) {
            opacityAnim.to = 1;
            opacityAnim.restart();

            // Delay focus to ensure keyboard comes up
            queryFieldFocusTimer.restart();
        } else {
            // Unfocus to ensure refocus brings up keyboard
            queryField.focus = false;
        }
    }

    onClosing: (close) => {
        // Fade out before closing
        if (windowContents.opacity !== 0) {
            close.accepted = false;
            opacityAnim.to = 0;
            opacityAnim.restart();
        }
    }

    Timer {
        id: queryFieldFocusTimer
        interval: 100
        onTriggered: queryField.forceActiveFocus();
    }

    // Search window contents
    Rectangle {
        id: windowContents
        anchors.fill: parent

        // Background color
        color: Qt.rgba(Kirigami.Theme.backgroundColor.r, Kirigami.Theme.backgroundColor.g, Kirigami.Theme.backgroundColor.b, 0.8)

        opacity: 0
        NumberAnimation on opacity {
            id: opacityAnim
            duration: 400
            easing.type: Easing.OutCubic
            onFinished: {
                if (windowContents.opacity === 0) {
                    root.close();
                }
            }
        }

        BigscreenUI.BackHandler.onActivated: root.hideOverlay()

        // Forward key presses to text field, and focus
        Keys.onPressed: (event) => {
            queryField.forceActiveFocus();
            if (event.key !== Qt.Key_Backspace) {
                queryField.text += event.text;
            }
        }

        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Window

        // Background panel
        Rectangle {
            id: backgroundPanel
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: column.height - queryField.height

            color: Kirigami.Theme.backgroundColor
        }

        // Panel shadow
        Rectangle {
            height: Kirigami.Units.largeSpacing
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: backgroundPanel.top
            opacity: 0.1

            gradient: Gradient {
                orientation: Gradient.Vertical
                GradientStop { position: 0.0; color: 'transparent' }
                GradientStop { position: 1.0; color: 'black' }
            }
        }

        // Search page
        ColumnLayout {
            id: column
            anchors.fill: parent

            property real columnContentWidth: Math.max(Kirigami.Units.gridUnit * 30, width * 0.8)

            // Search field
            SearchTextField {
                id: queryField
                Layout.fillWidth: true
                Layout.maximumWidth: column.columnContentWidth
                Layout.alignment: Qt.AlignHCenter

                KeyNavigation.down: listView.count > 0 ? listView : null

                onAccepted: focusResultsTimer.restart();

                // Focus on search results after "enter" pressed
                Timer {
                    id: focusResultsTimer
                    interval: 1
                    repeat: false
                    running: false
                    onTriggered: {
                        if (listView.count > 0) {
                            listView.forceActiveFocus();
                        }
                    }
                }
            }

            // Search results
            QQC2.ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: listView.contentHeight > availableHeight
                Layout.maximumWidth: column.columnContentWidth
                Layout.alignment: Qt.AlignHCenter

                QQC2.ScrollBar.vertical.policy: QQC2.ScrollBar.AlwaysOff
                QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

                SearchListView {
                    id: listView
                    anchors.fill: parent
                    queryTextField: queryField
                    onHideOverlayRequested: root.hideOverlay()
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }
    }
}
