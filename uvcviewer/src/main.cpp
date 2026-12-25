/*
    SPDX-FileCopyrightText: 2025 Seshan Ravikumar <seshan@sineware.ca>
    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <KAboutData>
#include <KIconTheme>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

int main(int argc, char *argv[])
{
    KIconTheme::initTheme();

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        qputenv("QT_QUICK_CONTROLS_STYLE", "org.kde.desktop");
    }

    QGuiApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("plasma-bigscreen-uvcviewer");

    KAboutData aboutData(QStringLiteral("plasma-bigscreen-uvcviewer"),
                         i18nc("@title:window", "Bigscreen UVC Viewer"),
                         QStringLiteral("0.1"),
                         QString(),
                         KAboutLicense::GPL_V2);
    aboutData.setDesktopFileName(QStringLiteral("org.kde.plasma.bigscreen.uvcviewer"));
    KAboutData::setApplicationData(aboutData);

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    engine.loadFromModule("org.kde.plasma.bigscreen.uvcviewer", "Main");

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
