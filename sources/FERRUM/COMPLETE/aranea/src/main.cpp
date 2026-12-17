/*
 * ARANEA WEAVER C++ EDITION -- Entry Point
 * Live spider web construction from text seeds.
 * Research-enhanced geometry (Peters 1937, Eberhard 2014, Dal Poggetto 2022).
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#include <QApplication>
#include <QDebug>
#include "armistice/armistice_runtime.h"

#ifdef QT_STATICPLUGIN
#include <QtPlugin>
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)
Q_IMPORT_PLUGIN(QModernWindowsStylePlugin)
Q_IMPORT_PLUGIN(QICOPlugin)
#endif

#include "weaver_studio.h"
#include "armistice/armistice_launcher.h"
#include "armistice/armistice_theme.h"
#include "armistice/armistice_logging.h"

/* Aranea launcher -- overrides launchAction for immediate entry */
class AraneaLauncher : public ArmisticeLauncher {
public:
    AraneaLauncher() : ArmisticeLauncher(
        "ARMISTICE // ARANEA WEAVER",
        "DATA SILK TOPOLOGY v2.0",
        "RETICULUM",
        "[1] INITIALIZE SEQUENCE"
    ) {}

    void launchAction() override {
        emit launched(QString());
        close();
    }
};

int main(int argc, char *argv[]) {
    QApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    app.setApplicationName("Aranea Weaver");
    app.setOrganizationName("Armistice");
    if (!Armistice::Runtime::initialize(QStringLiteral("aranea"))) {
        qCritical().noquote() << Armistice::Runtime::error();
        return 2;
    }
    app.setStyleSheet(Armistice::mundaneCss());
    Armistice::Logger::init("ARANEA");

    auto *launcher = new AraneaLauncher;

    QObject::connect(launcher, &ArmisticeLauncher::launched,
                     [](const QString &) {
        auto *studio = new WeaverStudio;
        studio->show();
    });

    launcher->show();
    return app.exec();
}
