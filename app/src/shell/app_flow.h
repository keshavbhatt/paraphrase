#pragma once

#include "ui/core/desktop_support.h"

#include <QObject>

#include <memory>

namespace paraphrase::client {
class DaemonClient;
}

namespace paraphrase::app {

namespace history {
class Keeper;
}
class MainWindow;
class Preferences;
class SettingsWindow;
class SetupWindow;

/// Which windows the app shows: first run (no model installed) opens the setup window, then
/// the main window; Settings opens from the main window, the notice or the tray.
class AppFlow : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(AppFlow)

public:
    explicit AppFlow(client::DaemonClient& client, QObject* parent = nullptr);

    /// What Settings shows on General and Shortcut, from the app.
    void setSettingsContext(Preferences* preferences, bool hasTray, const DesktopSupport& support);
    /// The app's history, for the main window and Settings, Privacy.
    void setHistory(history::Keeper* keeper) { m_history = keeper; }
    ~AppFlow() override;

    /// Opens setup on first run, else the main window (or keeps it hidden: tray autostart).
    void start(bool showWindow = true);
    /// Brings the main window up, creating it when needed (not during setup).
    void showMain();
    void showSettings();
    /// Settings, Shortcut: how to open Paraphrase over other apps on this desktop.
    void showShortcutHelp();
    /// Settings, Privacy: the history switch.
    void showPrivacy();
    /// Settings, My actions, with the editor on a new action.
    void newAction();
    /// The main window, created on first use.
    [[nodiscard]] MainWindow& mainWindow();
    /// Whether the desktop gave a global shortcut; the main window's notice depends on it.
    void setGlobalShortcut(bool available);

private:
    [[nodiscard]] bool hasModel();
    void showSetup();
    /// What's new over the main window, once per version after an update.
    void maybeShowWhatsNew();

    client::DaemonClient& m_client; ///< the app's one connection, for every window
    std::unique_ptr<MainWindow> m_main;
    std::unique_ptr<SetupWindow> m_setup;
    std::unique_ptr<SettingsWindow> m_settings;
    bool m_globalShortcut = false;
    bool m_whatsNewChecked = false;
    Preferences* m_preferences = nullptr;
    history::Keeper* m_history = nullptr;
    bool m_hasTray = false;
    DesktopSupport m_support;
};

} // namespace paraphrase::app
