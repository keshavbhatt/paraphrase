#include "shell/app_flow.h"

#include "daemon_client.h"
#include "ui/core/changelog.h"
#include "ui/main/main_window.h"
#include "ui/main/whats_new_dialog.h"
#include "ui/models/model_info.h"
#include "ui/settings/settings_window.h"
#include "ui/setup/setup_window.h"

#include <QApplication>
#include <QDBusMessage>
#include <QSettings>
#include <QTimer>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace paraphrase::app {
namespace {

const QString kSeenVersion = u"whatsNew/seenVersion"_s; ///< the last version whose notes were shown

QString runningVersion()
{
    return releaseVersion(QApplication::applicationVersion());
}

} // namespace

AppFlow::AppFlow(client::DaemonClient& client, QObject* parent)
    : QObject(parent)
    , m_client(client)
{}

AppFlow::~AppFlow() = default;

void AppFlow::start(bool showWindow)
{
    // When the daemon cannot start, the main window says why (it connects on its own).
    if (m_client.connectToDaemon().isEmpty() && !hasModel()) {
        showSetup();
        return;
    }
    if (showWindow) {
        showMain();
    } else {
        (void)mainWindow(); // ready for the tray and the popup's "Open in window"
    }
}

bool AppFlow::hasModel()
{
    const QList<ModelInfo> models =
        parseModels(m_client.call(u"ListModels"_s, {}).arguments().value(0).toString());
    return std::ranges::any_of(models, [](const ModelInfo& m) { return m.isModel() && m.installed; });
}

void AppFlow::showSetup()
{
    // A new install: setup shows what Paraphrase does, so these notes count as seen.
    QSettings().setValue(kSeenVersion, runningVersion());
    m_setup = std::make_unique<SetupWindow>(m_client);
    m_setup->setDesktopSupport(m_support);
    connect(m_setup.get(), &SetupWindow::finished, this, [this] {
        // Let go of setup first: while it is set, showMain() only raises it. Show the main
        // window before hiding setup, so the app always has a window and does not quit.
        SetupWindow* setup = m_setup.release();
        showMain();
        setup->hide();
        setup->deleteLater();
    });
    m_setup->show();
    QTimer::singleShot(0, m_setup.get(), &SetupWindow::start);
}

void AppFlow::setSettingsContext(Preferences* preferences, bool hasTray, const DesktopSupport& support)
{
    m_preferences = preferences;
    m_hasTray = hasTray;
    m_support = support;
    // Both follow the desktop live: the keys can change while either is open.
    if (m_settings) {
        m_settings->setDesktopSupport(support);
    }
    if (m_setup) {
        m_setup->setDesktopSupport(support);
    }
}

MainWindow& AppFlow::mainWindow()
{
    if (!m_main) {
        m_main = std::make_unique<MainWindow>(&m_client);
        m_main->setGlobalShortcut(m_globalShortcut);
        m_main->setHistory(m_history);
        connect(m_main.get(), &MainWindow::privacyRequested, this, &AppFlow::showPrivacy);
        connect(m_main.get(), &MainWindow::settingsRequested, this, &AppFlow::showSettings);
        connect(m_main.get(), &MainWindow::newActionRequested, this, &AppFlow::newAction);
        connect(m_main.get(), &MainWindow::shortcutHelpRequested, this, &AppFlow::showShortcutHelp);
        // Connect after the window is up: starting the daemon can take a moment.
        QTimer::singleShot(0, m_main.get(), &MainWindow::start);
    }
    return *m_main;
}

void AppFlow::showMain()
{
    if (m_setup) {
        m_setup->raise(); // setup first: the main window follows it
        return;
    }
    MainWindow& main = mainWindow();
    main.show();
    main.raise();
    main.activateWindow();
    maybeShowWhatsNew();
}

void AppFlow::maybeShowWhatsNew()
{
    // Once per version, the first time the window opens after an update (whats-new.html,
    // note 1): never over the popup or in the tray at login, which do not come here. The
    // window only opens once a model is installed, so the app was used before.
    if (m_whatsNewChecked) {
        return;
    }
    m_whatsNewChecked = true;
    const QString running = runningVersion();
    const QString seen = QSettings().value(kSeenVersion).toString();
    if (!shouldShowWhatsNew(seen, running, true, bundledChangelog())) {
        return;
    }
    QSettings().setValue(kSeenVersion, running); // when shown, so a crash cannot bring it back
    QTimer::singleShot(0, m_main.get(), [this, running] {
        auto* dialog = new WhatsNewDialog(running, m_main.get());
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->open();
    });
}

void AppFlow::setGlobalShortcut(bool available)
{
    m_globalShortcut = available;
    if (m_main) {
        m_main->setGlobalShortcut(available);
    }
}

void AppFlow::showShortcutHelp()
{
    showSettings();
    m_settings->showPage(SettingsWindow::Shortcut);
}

void AppFlow::showPrivacy()
{
    showSettings();
    m_settings->showPage(SettingsWindow::Privacy);
}

void AppFlow::newAction()
{
    showSettings();
    m_settings->newAction();
}

void AppFlow::showSettings()
{
    if (!m_settings) {
        m_settings = std::make_unique<SettingsWindow>(m_client, m_preferences, m_hasTray, m_history);
        m_settings->setDesktopSupport(m_support);
    }
    m_settings->showPage(SettingsWindow::Models);
    m_settings->show();
    m_settings->raise();
    m_settings->activateWindow();
}

} // namespace paraphrase::app
