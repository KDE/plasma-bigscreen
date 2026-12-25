/*
    SPDX-FileCopyrightText: 2025 Seshan Ravikumar <seshan@sineware.ca>
    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick
import QtMultimedia

import org.kde.bigscreen.ui as BigscreenUI

BigscreenUI.Page {
    id: root

    required property cameraDevice cameraDevice

    background: Rectangle {
        color: "black"
    }

    CaptureSession {
        camera: Camera {
            cameraDevice: root.cameraDevice
            active: true
        }
        videoOutput: cameraOutput
    }

    VideoOutput {
        id: cameraOutput
        anchors.fill: parent
        fillMode: VideoOutput.PreserveAspectCrop
    }
}
