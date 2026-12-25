/*
    SPDX-FileCopyrightText: 2025 Seshan Ravikumar <seshan@sineware.ca>
    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick

import org.kde.bigscreen.ui as BigscreenUI

BigscreenUI.ApplicationWindow {
    id: root

    width: 1280
    height: 720
    visible: true

    title: i18nc("@title:window", "Bigscreen UVC Viewer")

    initialPage: CameraHomePage {
        focus: true

        onCameraSelected: cameraDevice => root.pageStack.push(viewerPage, { cameraDevice })

        // There is no navigation bar or sidebar to go back to, so ask to quit right away
        BigscreenUI.BackHandler.onActivated: root.quitDialog.open()
    }

    Component {
        id: viewerPage
        UvcViewer {}
    }
}
