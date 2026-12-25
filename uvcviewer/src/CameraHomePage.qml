/*
    SPDX-FileCopyrightText: 2025 Seshan Ravikumar <seshan@sineware.ca>
    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtMultimedia

import org.kde.bigscreen.ui as BigscreenUI

BigscreenUI.Page {
    id: root

    signal cameraSelected(cameraDevice cameraDevice)

    title: i18nc("@title", "Select Media Device")

    MediaDevices {
        id: mediaDevices
    }

    // Stays visible when empty, so that the page keeps focus and can handle the back key
    BigscreenUI.ListView {
        id: cameraList
        anchors.fill: parent
        focus: true

        model: mediaDevices.videoInputs

        delegate: BigscreenUI.ButtonDelegate {
            required property cameraDevice modelData

            width: cameraList.rowWidth

            text: modelData.description
            description: modelData.id
            icon.name: "camera-web"

            onClicked: root.cameraSelected(modelData)
        }
    }

    BigscreenUI.PlaceholderMessage {
        anchors.centerIn: parent
        visible: cameraList.count === 0
        iconName: "camera-web"
        text: i18n("No video devices found")
    }
}
