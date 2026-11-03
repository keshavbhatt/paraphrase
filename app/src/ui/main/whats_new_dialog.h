#pragma once

#include "ui/common/theme.h"
#include "ui/core/changelog.h"

#include <QDialog>
#include <QList>
#include <QString>

class QComboBox;
class QFrame;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QTextBrowser;

namespace paraphrase::app {

/// What's new (whats-new.html): the notes of one release from the CHANGELOG.md built into the
/// app, with a Version picker for older releases, Full changelog and Got it. Opens on the
/// running version; AppFlow shows it once after an update, Settings, About on demand.
class WhatsNewDialog : public QDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(WhatsNewDialog)

public:
    /// `markdown` is the changelog to show (the bundled one unless a test gives its own).
    explicit WhatsNewDialog(QString runningVersion, QWidget* parent = nullptr, QString markdown = {});
    ~WhatsNewDialog() override = default;

    /// Shows `version`'s notes; ignored when the picker does not list it.
    void showVersion(const QString& version);
    [[nodiscard]] QString shownVersion() const;

    static constexpr auto kChangelogUrl = "https://github.com/keshavbhatt/paraphrase/blob/main/CHANGELOG.md";

protected:
    void changeEvent(QEvent* event) override;

private:
    [[nodiscard]] QHBoxLayout* buildHead();
    [[nodiscard]] QHBoxLayout* buildPicker();
    [[nodiscard]] QFrame* buildNotes();
    [[nodiscard]] QHBoxLayout* buildFoot(QPushButton*& ok);
    void applyTheme();

    QString m_running;
    QString m_markdown;
    QList<ChangelogRelease> m_releases;
    Tokens m_tokens;
    QLabel* m_badge = nullptr;
    QLabel* m_title = nullptr;
    QComboBox* m_picker = nullptr;
    QTextBrowser* m_notes = nullptr;
};

} // namespace paraphrase::app
