// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2

import org.kde.kirigami as Kirigami
import org.kde.bigscreen as Bigscreen
import org.kde.bigscreen.ui as BigscreenUI

Bigscreen.ItemDelegate {
    id: root

    property var tasksModel

    signal closeHomeRequested()

    // Whether the last press was held long enough that letting go shouldn't activate the task
    property bool pressWasHeld: false

    onDownChanged: {
        if (down) {
            closeAnim.restart();
        } else {
            closeAnim.stop();
            if (closeFactor >= 0.2) {
                // The click for this press comes right after, before callLater runs
                pressWasHeld = true;
                Qt.callLater(() => { pressWasHeld = false; });
            }
            closeFactor = 0;
        }
    }

    // Hold-and-close threshold
    property real closeFactor: 0
    NumberAnimation on closeFactor {
        id: closeAnim
        from: 0
        to: 1
        running: false
        duration: 1000
        onFinished: {
            tasksModel.requestClose(tasksModel.makeModelIndex(index));
        }
    }
    opacity: 1 - closeFactor

    onClicked: {
        if (pressWasHeld) {
            return;
        }
        tasksModel.minimizeAllTasks();
        tasksModel.requestActivate(tasksModel.makeModelIndex(index));
        root.closeHomeRequested();
    }

    BigscreenUI.EnterKeyHandler.enabled: true

    contentItem: Item {
        ColumnLayout {
            opacity: 1 - Math.min(1, root.closeFactor * 8)
            anchors.fill: parent
            spacing: Kirigami.Units.mediumSpacing

            Kirigami.Icon {
                Layout.alignment: Qt.AlignHCenter | Qt.AlignBottom
                implicitWidth: Kirigami.Units.iconSizes.medium
                implicitHeight: Kirigami.Units.iconSizes.medium
                source: model.decoration
            }

            QQC2.Label {
                Layout.alignment: Qt.AlignTop
                Layout.fillWidth: true
                text: model.AppName
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                font.pixelSize: Bigscreen.Units.defaultFontPixelSize
            }
        }

        ColumnLayout {
            id: closeComponent
            opacity: Math.min(1, root.closeFactor * 2)
            anchors.fill: parent
            spacing: Kirigami.Units.mediumSpacing

            Kirigami.Icon {
                id: closeIcon
                Layout.alignment: Qt.AlignHCenter | Qt.AlignBottom
                implicitWidth: Kirigami.Units.iconSizes.medium
                implicitHeight: Kirigami.Units.iconSizes.medium
                source: "tab-close"
            }

            QQC2.Label {
                Layout.alignment: Qt.AlignTop
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                text: i18n("Hold to close…")
                font.pixelSize: Bigscreen.Units.defaultFontPixelSize
            }
        }
    }
}
