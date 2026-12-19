/*
 * WEAVER STUDIO -- Implementation
 * Full ARMISTICE chrome: frameless window, oak grain title bar,
 * identity-colored sidebar, live web canvas.
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#include "weaver_studio.h"
#include <QSlider>
#include "armistice/armistice_theme.h"
#include "armistice/armistice_anim.h"
#include "armistice/armistice_chrome.h"
#include "armistice/armistice_widgets.h"
#include "armistice/armistice_bootstrap.h"
#include "armistice/armistice_toast.h"   // ArmisticeGeometry::restore

#include <QKeyEvent>
#include <QApplication>
#include <QHBoxLayout>
#include <QTimer>
#include <QFrame>
#include <QDir>
#include <QDateTime>
#include <QFontMetrics>
#include <QGraphicsDropShadowEffect>
#include <QRegularExpression>

#ifdef _WIN32
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#endif

/* ================================================================ */

WeaverStudio::WeaverStudio(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("ARANEA // The Weaver");
    applyWindowPreset(this, WindowPreset::Canvas);
    /* Canonical frameless chrome: 8 edge grips + status bar off. */
    armisticeFramelessSetup(this);
    setStatusBar(nullptr);
    setAttribute(Qt::WA_TranslucentBackground, false);

    /* Main container */
    QWidget *container = new QWidget;
    setCentralWidget(container);
    QVBoxLayout *rootLayout = new QVBoxLayout(container);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    /* -- Title bar -- */
    m_titleBar = new ArmisticeTitleBar(this, "ARANEA", IDENTITY_LAT);
    rootLayout->addWidget(m_titleBar);

    connect(m_titleBar, &ArmisticeTitleBar::minimizeClicked, this, [this]() {
        ArmisticeAnim::minimize(this);
    });
    connect(m_titleBar, &ArmisticeTitleBar::maximizeClicked, this, [this]() {
        if (isMaximized()) ArmisticeAnim::unmaximize(this);
        else               ArmisticeAnim::maximize(this);
    });
    connect(m_titleBar, &ArmisticeTitleBar::closeClicked, this, [this]() {
        ArmisticeAnim::closeFade(this);   // fade-to-void, mirror of minimize
    });

    /* -- Content: sidebar + canvas -- */
    QWidget *content = new QWidget;
    QHBoxLayout *contentLayout = new QHBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    rootLayout->addWidget(content, 1);

    /* ---- Sidebar (canonical ArmisticeSidebar pattern) ---- */
    const QString LAT = IDENTITY_LAT;
    const auto [identityC1, identityC2] = Armistice::identityColors(LAT);
    const bool highContrast = Armistice::prefersHighContrast();
    using Armistice::Palette;
    using Armistice::toHex;
    const QString focus = Armistice::ensureContrast(identityC2, Palette::SERAPH, 3.0);
    const QColor rail(0x07, 0x06, 0x0a);

    auto *sidebar = new ArmisticeSidebar(LAT, 288);
    if (!highContrast) {
        sidebar->setStyleSheet(QStringLiteral(
            "ArmisticeSidebar { background: qradialgradient(cx:0.50,cy:0.08,radius:0.53,"
            "fx:0.50,fy:0.08,stop:0 %1,stop:0.45 %2,stop:0.90 %3,stop:1 %3);"
            "border:none; border-right:1px solid %4; }")
            .arg(toHex(Armistice::blend(rail, identityC1, 0.11)),
                 toHex(Armistice::blend(rail, identityC2, 0.05)), toHex(rail),
                 toHex(Armistice::blend(rail, identityC1, 0.35))));
    }
    m_sidebar = sidebar;
    auto *sideLayout = sidebar->contentLayout();
    sideLayout->setSpacing(12);
    contentLayout->addWidget(sidebar);

    /* Canonical brand block */
    /* Centered identity sigil -- hash-derived procedural glyph for RETICULUM */
    sideLayout->addWidget(new Armistice::ArmisticeIdentityHeader("ARANEA WEAVER", LAT));

    const QString selectionEdge = toHex(Armistice::blend(Palette::SERAPH, identityC1, 0.44));
    const auto makeButton = [&](const QString& label, const QString& hint, bool primary = false) {
        auto *button = new QPushButton(label);
        button->setMinimumHeight(36);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(hint);
        if (!highContrast) {
            const QColor surface = primary ? Armistice::blend(Palette::SERAPH, identityC1, 0.14)
                                           : Palette::SERAPH;
            button->setStyleSheet(QStringLiteral(
                "QPushButton { font-family:'Inter','Segoe UI'; font-size:12px; font-weight:%1; letter-spacing:0.25px;"
                " color:%2; background:%3; border:1px solid %4; border-radius:3px; padding:5px 10px; }"
                "QPushButton:hover { background:%5; }"
                "QPushButton:checked { color:%6; border-color:%7; }"
                "QPushButton:pressed { background:%8; }"
                "QPushButton:focus { border-color:%9; }")
                .arg(primary ? QStringLiteral("700") : QStringLiteral("600"),
                     toHex(Palette::PRUINA), toHex(surface),
                     primary ? selectionEdge : toHex(Palette::EIGENGRAU),
                     toHex(Armistice::blend(surface, identityC1, 0.10)),
                     toHex(identityC1), selectionEdge,
                     toHex(Armistice::blend(surface, identityC1, 0.19)), focus));
        }
        return button;
    };

    /* Section label */
    sideLayout->addWidget(new Armistice::ArmisticeSectionLabel("SEED FILAMENT"));

    /* Seed input */
    m_seedInput = new QLineEdit;
    m_seedInput->setPlaceholderText("e.g. ARMISTICE");
    m_seedInput->setAccessibleName("Seed filament");
    m_seedInput->setToolTip("A repeatable text seed for the web. Press Enter to spin it again.");
    if (!highContrast) m_seedInput->setStyleSheet(QString(
        "QLineEdit {"
        "  font-family: 'JetBrains Mono', 'Consolas', monospace; font-size: 13px;"
        "  color: %1; background-color: %2;"
        "  border: 1px solid %3; border-radius: 4px;"
        "  padding: 10px 14px;"
        "}"
        "QLineEdit:focus { border-color: %4; }"
    ).arg(Armistice::toHex(Armistice::Palette::PRUINA))
     .arg(Armistice::toHex(Armistice::Palette::SERAPH))
     .arg(Armistice::toHex(Armistice::Palette::EIGENGRAU))
     .arg(focus));

    /* Shadow effect */
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect;
    shadow->setBlurRadius(15);
    shadow->setColor(QColor(0, 0, 0, 180));
    shadow->setOffset(0, 3);
    m_seedInput->setGraphicsEffect(shadow);

    connect(m_seedInput, &QLineEdit::returnPressed, this, &WeaverStudio::spinWeb);
    sideLayout->addWidget(m_seedInput);

    m_btnSpin = makeButton(tr("Spin silk"), tr("Spin a web from this seed (Enter)."), true);
    connect(m_btnSpin, &QPushButton::clicked, this, &WeaverStudio::spinWeb);
    sideLayout->addWidget(m_btnSpin);

    /* Speed selection. */
    QWidget *speedRow = new QWidget;
    speedRow->setStyleSheet("background: transparent;");
    QHBoxLayout *speedLayout = new QHBoxLayout(speedRow);
    speedLayout->setContentsMargins(0, 4, 0, 0);
    speedLayout->setSpacing(8);

    m_btnNormal = makeButton(tr("NORMAL"), tr("Watch the web form at normal speed."));
    m_btnNormal->setCheckable(true);
    m_btnNormal->setChecked(true);

    m_btnTurbo = makeButton(tr("TURBO"), tr("Accelerate web construction."));
    m_btnTurbo->setCheckable(true);

    connect(m_btnNormal, &QPushButton::clicked, this, [this]() {
        m_btnNormal->setChecked(true);
        m_btnTurbo->setChecked(false);
        m_builder->setSpeedMode(SpeedMode::NORMAL);
    });
    connect(m_btnTurbo, &QPushButton::clicked, this, [this]() {
        m_btnTurbo->setChecked(true);
        m_btnNormal->setChecked(false);
        m_builder->setSpeedMode(SpeedMode::TURBO);
    });

    speedLayout->addWidget(m_btnNormal, 1);
    speedLayout->addWidget(m_btnTurbo, 1);
    sideLayout->addWidget(speedRow);

    /* Keep the phase within the same control block as Spin silk. */
    auto *status = new QHBoxLayout;
    status->addWidget(new Armistice::ArmisticeSectionLabel(tr("STATUS")), 1);
    m_phaseLabel = new QLabel("IDLE");
    m_phaseLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_phaseLabel->setStyleSheet(QString(
        "font-family: 'Inter', 'Segoe UI'; font-size: 11px; font-weight: 700; "
        "letter-spacing: 2px; color: %1; background: transparent;"
    ).arg(Armistice::toHex(Armistice::Palette::VENENUM)));
    status->addWidget(m_phaseLabel);
    sideLayout->addLayout(status);

    auto *physics = new Armistice::ArmisticeDisclosure(tr("Web physics"), QString(), identityC1);
    physics->setObjectName("aranea/webPhysics");
    auto *physicsBody = new QWidget;
    auto *physicsLayout = new QVBoxLayout(physicsBody);
    physicsLayout->setContentsMargins(0, 4, 0, 4);
    const auto stylePhysicsText = [&](QLabel *label, const QColor &ink) {
        if (!highContrast) {
            label->setStyleSheet(QStringLiteral(
                "font-family:'Inter','Segoe UI'; font-size:12px; color:%1; background:transparent;")
                .arg(toHex(ink)));
        }
    };
    struct PhysicsControl {
        QSlider *slider;
        QLabel *value;
    };
    auto addPhysicsSlider = [&](const QString &name, int maximum, const QString &initialValue,
                                const QString &maxValue) {
        auto *row = new QHBoxLayout;
        auto *label = new QLabel(name);
        auto *slider = new QSlider(Qt::Horizontal);
        auto *value = new QLabel(initialValue);
        label->setBuddy(slider);
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        stylePhysicsText(label, Palette::PRUINA);
        stylePhysicsText(value, Palette::PRUINA);
        value->ensurePolished();
        value->setMinimumWidth(value->fontMetrics().horizontalAdvance(maxValue));
        slider->setRange(0, maximum);
        slider->setAccessibleName(name);
        slider->setAccessibleDescription(initialValue);
        if (!highContrast) slider->setStyleSheet(Armistice::sliderCss(identityC1));
        row->addWidget(label);
        row->addWidget(slider, 1);
        row->addWidget(value);
        physicsLayout->addLayout(row);
        return PhysicsControl{slider, value};
    };
    const QString windFormat = tr("%1 m/s");
    const QString humidityFormat = tr("%1%");
    const auto breeze = addPhysicsSlider(tr("Breeze"), 40, windFormat.arg(0.0, 0, 'f', 1),
                                         windFormat.arg(4.0, 0, 'f', 1));
    const auto humidity = addPhysicsSlider(tr("Humidity"), 90, humidityFormat.arg(0),
                                           humidityFormat.arg(90));
    breeze.slider->setToolTip(tr("Wind speed from 0 to 4 m/s in the visual model."));
    humidity.slider->setToolTip(tr("Humidity relaxation releases a fraction of silk prestress."));
    auto *physicsHelp = new QLabel(tr("Click silk to pluck. Right-click or Ctrl+click to snip."));
    physicsHelp->setWordWrap(true);
    stylePhysicsText(physicsHelp, Palette::CINIS);
    physicsLayout->addWidget(physicsHelp);
    auto *restoreThreads = makeButton(tr("Restore threads"), tr("Repair all cuts in the current web."));
    if (!highContrast) {
        restoreThreads->setStyleSheet(restoreThreads->styleSheet() + QStringLiteral(
            "QPushButton:disabled { color:%1; }").arg(toHex(Palette::CINIS)));
    }
    restoreThreads->setEnabled(false);
    physicsLayout->addWidget(restoreThreads);
    physics->setBody(physicsBody);
    sideLayout->addWidget(physics);
    auto *damageStatus = new QLabel;
    damageStatus->setWordWrap(true);
    stylePhysicsText(damageStatus, Palette::PRUINA);
    damageStatus->hide();
    sideLayout->addWidget(damageStatus);
    sideLayout->addStretch(1);

    /* Metadata */
    m_metaLabel = new QLabel("");
    m_metaLabel->setTextFormat(Qt::PlainText);
    m_metaLabel->setWordWrap(true);
    m_metaLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_metaLabel->setMinimumHeight(144);
    m_metaLabel->setMinimumWidth(0);
    m_metaLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_metaLabel->setStyleSheet(QString(
        "font-family: 'JetBrains Mono', 'Consolas', monospace; font-size: 11px; "
        "color: %1; background: transparent;"
    ).arg(Armistice::toHex(Armistice::Palette::PRUINA)));
    m_metaLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto *measurements = new Armistice::ArmisticeDisclosure("Web measurements", QString(), identityC1);
    measurements->setObjectName("aranea/webMeasurements");
    measurements->setBody(m_metaLabel);
    sideLayout->addWidget(measurements);

    /* Divider */
    QFrame *div2 = new QFrame;
    div2->setFrameShape(QFrame::HLine);
    div2->setStyleSheet(QString("color: %1; background: transparent;")
                        .arg(Armistice::toHex(Armistice::Palette::EIGENGRAU)));
    sideLayout->addWidget(div2);

    m_btnExport = makeButton(tr("Save silk PNG"), tr("Save the current web as an image."));
    connect(m_btnExport, &QPushButton::clicked, this, &WeaverStudio::exportPng);
    sideLayout->addWidget(m_btnExport);

    /* ---- Canvas ---- */
    m_canvas = new WebCanvas;
    contentLayout->addWidget(m_canvas, 1);

    /* ---- Builder ---- */
    m_builder = new WebBuilder(this);
    connect(m_builder, &WebBuilder::webUpdated, this, &WeaverStudio::onWebUpdated);
    connect(m_builder, &WebBuilder::buildComplete, this, &WeaverStudio::onBuildComplete);
    connect(m_builder, &WebBuilder::paramsChanged, this, &WeaverStudio::onParamsChanged);
    connect(breeze.slider, &QSlider::valueChanged, m_canvas, [this, breeze, windFormat](int value) {
        const QString text = windFormat.arg(value / 10.0, 0, 'f', 1);
        breeze.value->setText(text);
        breeze.slider->setAccessibleDescription(text);
        m_canvas->setBreeze(value / 10.0f);
    });
    connect(humidity.slider, &QSlider::valueChanged, m_builder, [this, humidity, humidityFormat](int value) {
        humidity.value->setText(humidityFormat.arg(value));
        humidity.slider->setAccessibleDescription(tr("%1 percent relaxation").arg(value));
        m_builder->setHumidity(value / 100.0f);
    });
    connect(m_canvas, &WebCanvas::threadSnipped, m_builder, &WebBuilder::snipThread);
    connect(restoreThreads, &QPushButton::clicked, m_builder, &WebBuilder::restoreThreads);
    connect(m_builder, &WebBuilder::damageChanged, this,
            [damageStatus, restoreThreads](int count, float fraction, bool compensated) {
        restoreThreads->setEnabled(count > 0);
        damageStatus->setVisible(count > 0);
        if (count == 0) return;
        const QString message = compensated ? tr("%1 cut (%2%). Surrounding silk is compensating.")
                                            : tr("%1 cut (%2%). Beyond the 25% compensation limit.");
        damageStatus->setText(message.arg(count).arg(fraction * 100.0f, 0, 'f', 1));
    });

    /* Apply main window stylesheet */
    container->setStyleSheet(QString(
        "background-color: %1;").arg(Armistice::toHex(Armistice::Palette::STYGIAN)));

    /* Restore persisted geometry (size + position + maximized state) */
    ArmisticeGeometry::restore(this);

    /* Prefill the default seed and present a finished, fully-spun
       ARMISTICE web on the canvas -- but no live animation. We tick
       the builder synchronously to completion on launch so the canvas
       opens with a static rendered web awaiting the user. The live-
       animated spin occurs only when the user triggers SPIN SILK or
       presses Return in the seed field. */
    m_seedInput->setText("ARMISTICE");
    m_builder->buildWeb("ARMISTICE");
    int safety = 0;
    while (m_builder->state().phase != BuildPhase::COMPLETE && safety < 50000) {
        QMetaObject::invokeMethod(m_builder, "tick", Qt::DirectConnection);
        safety++;
    }
}

/* ================================================================ */
/* SLOTS                                                            */
/* ================================================================ */

void WeaverStudio::spinWeb()
{
    QString seed = m_seedInput->text().trimmed();
    if (seed.isEmpty()) seed = "ARMISTICE";

    m_phaseLabel->setText("SPINNING...");
    m_builder->buildWeb(seed);
    m_canvas->setWebState(&m_builder->state());
}

void WeaverStudio::onWebUpdated()
{
    m_canvas->setWebState(&m_builder->state());

    /* Update phase display */
    static const char *PHASE_NAMES[] = {
        "IDLE", "FRAME", "RADIALS", "AUX SPIRAL",
        "CAPTURE SPIRAL", "FINISHING", "COMPLETE"
    };
    int phase = (int)m_builder->state().phase;
    if (phase >= 0 && phase <= 6) {
        m_phaseLabel->setText(PHASE_NAMES[phase]);
    }
}

void WeaverStudio::onBuildComplete()
{
    m_phaseLabel->setText("COMPLETE");
    m_phaseLabel->setStyleSheet(QString(
        "font-family: 'Inter', 'Segoe UI'; font-size: 11px; font-weight: 700; "
        "letter-spacing: 2px; color: %1; background: transparent;"
    ).arg(Armistice::toHex(Armistice::Palette::OPHANIM)));
}

void WeaverStudio::onParamsChanged(WebFamily family, const WebRecipe &r, const QString &hashHex)
{
    /* Update canvas colors */
    m_canvas->setPrimaryColor(r.c1r, r.c1g, r.c1b);
    m_canvas->setSecondaryColor(r.c2r, r.c2g, r.c2b);

    int fi = (int)family;
    const char *name = (fi >= 0 && fi < NUM_WEB_FAMILIES) ? FAMILY_INFO[fi].name : "UNKNOWN";
    const char *taxon = (fi >= 0 && fi < NUM_WEB_FAMILIES) ? FAMILY_INFO[fi].taxon : "?";
    const char *clade = (fi >= 0 && fi < NUM_WEB_FAMILIES) ? FAMILY_INFO[fi].clade : "?";
    const char *topo = (fi >= 0 && fi < NUM_WEB_FAMILIES) ? FAMILY_INFO[fi].topology : "?";

    QString meta = QString(
        "FAMILY : %1\n"
        "TAXON  : %2\n"
        "CLADE  : %3\n"
        "TOPO   : %4\n"
        "RADIALS: %5\n"
        "RINGS  : %6\n"
        "TENSION: %7\n"
        "HASH   : %8"
    ).arg(name).arg(taxon).arg(clade).arg(topo)
     .arg(r.numRadials).arg(r.numRings)
     .arg(1.0f - r.sagFactor, 0, 'f', 3)
     .arg(hashHex);

    m_metaLabel->setText(meta);
    m_metaLabel->setToolTip(meta);

    /* Reset phase label color */
    m_phaseLabel->setStyleSheet(QString(
        "font-family: 'Inter', 'Segoe UI'; font-size: 11px; font-weight: 700; "
        "letter-spacing: 2px; color: %1; background: transparent;"
    ).arg(Armistice::toHex(Armistice::Palette::VENENUM)));
}

void WeaverStudio::exportPng()
{
    if (!m_canvas) return;

    const QString outputRoot = Armistice::Paths::exportRoot();
    if (outputRoot.isEmpty()) {
        qWarning("aranea: export path unavailable");
        return;
    }
    const QString artifactDir =
        QDir(outputRoot)
            .filePath(QStringLiteral("CANON/MATERIA/FORGE/ARANEA"));
    QDir().mkpath(artifactDir);

    QString seed = m_seedInput->text().trimmed();
    if (seed.isEmpty()) seed = "ARMISTICE";

    /* Sanitize filename */
    QString safeName = seed.toUpper();
    safeName.replace(QRegularExpression("[^A-Za-z0-9_-]"), "_");

    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString path = QString("%1/SILK_%2_%3.png").arg(artifactDir, safeName, timestamp);

    if (m_canvas->exportPng(path)) {
        m_phaseLabel->setText("PNG SECURED");
    } else {
        m_phaseLabel->setText("EXPORT FAILED");
    }
}

/* ================================================================ */
/* KEY HANDLING                                                     */
/* ================================================================ */

void WeaverStudio::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_X:
        close();
        return;
    case Qt::Key_Escape: {
        qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (now - m_lastEscTime < 500) close();
        m_lastEscTime = now;
        return;
    }
    case Qt::Key_F:
    case Qt::Key_F11:
        if (isFullScreen()) showNormal();
        else showFullScreen();
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (!m_seedInput->hasFocus()) spinWeb();
        break;
    }
    QMainWindow::keyPressEvent(event);
}

/* ================================================================ */
/* NATIVE EVENT -- Frameless window resize                          */
/* ================================================================ */

#ifdef _WIN32
bool WeaverStudio::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
    MSG *msg = static_cast<MSG *>(message);
    if (msg->message == WM_NCHITTEST) {
        POINT pt;
        pt.x = GET_X_LPARAM(msg->lParam);
        pt.y = GET_Y_LPARAM(msg->lParam);
        ScreenToClient(msg->hwnd, &pt);

        RECT rc;
        GetClientRect(msg->hwnd, &rc);

        const int bw = 4;
        bool onEdge = (pt.x < bw || pt.x > rc.right - bw ||
                       pt.y < bw || pt.y > rc.bottom - bw);

        if (onEdge) {
            if (pt.y < bw) {
                if (pt.x < bw)            { *result = HTTOPLEFT;     return true; }
                if (pt.x > rc.right - bw) { *result = HTTOPRIGHT;    return true; }
                *result = HTTOP; return true;
            }
            if (pt.y > rc.bottom - bw) {
                if (pt.x < bw)            { *result = HTBOTTOMLEFT;  return true; }
                if (pt.x > rc.right - bw) { *result = HTBOTTOMRIGHT; return true; }
                *result = HTBOTTOM; return true;
            }
            if (pt.x < bw)            { *result = HTLEFT;  return true; }
            if (pt.x > rc.right - bw) { *result = HTRIGHT; return true; }
        }

        /* Everything inside the border: force HTCLIENT so Windows
           never shows a resize cursor over content */
        *result = HTCLIENT;
        return true;
    }
    return QMainWindow::nativeEvent(eventType, msg, result);
}
#endif
