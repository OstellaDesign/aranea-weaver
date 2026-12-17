/*
 * WEAVER STUDIO -- Main application window
 * Sidebar with seed input + metadata display + export controls.
 * Canvas with live spider web construction.
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#pragma once

#include <QMainWindow>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include "armistice/armistice_chrome.h"
#include "web_canvas.h"
#include "web_builder.h"

class WeaverStudio : public QMainWindow {
    Q_OBJECT
public:
    explicit WeaverStudio(QWidget *parent = nullptr);

    void keyPressEvent(QKeyEvent *event) override;

#ifdef _WIN32
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
#endif

private slots:
    void spinWeb();
    void onWebUpdated();
    void onBuildComplete();
    void onParamsChanged(WebFamily family, const WebRecipe &recipe, const QString &hashHex);
    void exportPng();

private:
    static constexpr const char *IDENTITY_LAT = "RETICULUM";

    /* UI */
    ArmisticeTitleBar *m_titleBar = nullptr;
    QWidget *m_sidebar = nullptr;
    QLineEdit *m_seedInput = nullptr;
    QPushButton *m_btnNormal = nullptr;
    QPushButton *m_btnTurbo = nullptr;
    QLabel *m_metaLabel = nullptr;
    QLabel *m_phaseLabel = nullptr;
    QPushButton *m_btnSpin = nullptr;
    QPushButton *m_btnExport = nullptr;

    /* Core */
    WebCanvas *m_canvas = nullptr;
    WebBuilder *m_builder = nullptr;

    /* Escape double-tap */
    qint64 m_lastEscTime = 0;
};
