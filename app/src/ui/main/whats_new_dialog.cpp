#include "ui/main/whats_new_dialog.h"

#include "ui/common/widgets.h"
#include "ui/common/window_style.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextDocument>
#include <QUrl>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace paraphrase::app {
namespace {

constexpr int kBadge = 44;      ///< .badge { width: 44px; height: 44px; border-radius: 12px }
constexpr int kBadgeIcon = 22;  ///< .badge .ic
constexpr int kHeadingTop = 12; ///< .notes-card h3 { margin: 12px 0 6px }
constexpr int kHeadingBottom = 6;
constexpr int kHeadingPx = 13;

/// "4 November 2026"; the app's text is English.
QString longDate(const QDate& date)
{
    return QLocale(QLocale::English).toString(date, u"d MMMM yyyy"_s);
}

} // namespace

WhatsNewDialog::WhatsNewDialog(QString runningVersion, QWidget* parent, QString markdown)
    : QDialog(parent)
    , m_running(std::move(runningVersion))
    , m_markdown(markdown.isEmpty() ? bundledChangelog() : std::move(markdown))
    , m_tokens(Theme::current())
    , m_badge(new QLabel)
    , m_title(makeLabel({}, u"h1"_s))
    , m_picker(new QComboBox)
    , m_notes(new QTextBrowser)
{
    setObjectName(u"whatsNewDialog"_s);
    setWindowTitle(tr("What's new in Paraphrase"));
    // Over its window only: the popup stays usable meanwhile.
    setWindowModality(Qt::WindowModal);
    setMinimumWidth(560);
    resize(600, 520);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(22, 20, 22, 20);
    root->setSpacing(12);
    root->addLayout(buildHead());
    root->addLayout(buildPicker());
    root->addWidget(buildNotes(), 1);
    QPushButton* ok = nullptr;
    root->addLayout(buildFoot(ok));

    connect(m_picker, &QComboBox::currentIndexChanged, this,
            [this](int index) { showVersion(m_picker->itemData(index).toString()); });
    applyTheme();
    // The running version's notes, or the newest when this build has none.
    const int running = m_picker->findData(m_running);
    if (m_picker->count() > 0) {
        m_picker->setCurrentIndex(qMax(0, running));
        showVersion(m_picker->currentData().toString());
    }
    ok->setFocus();
}

QHBoxLayout* WhatsNewDialog::buildHead()
{
    auto* head = new QHBoxLayout;
    head->setSpacing(14);
    m_badge->setObjectName(u"badge"_s);
    m_badge->setFixedSize(kBadge, kBadge);
    m_badge->setAlignment(Qt::AlignCenter);
    head->addWidget(m_badge);
    auto* titles = new QVBoxLayout;
    titles->setSpacing(2);
    m_title->setObjectName(u"whatsNewTitle"_s);
    titles->addWidget(m_title);
    titles->addWidget(makeLabel(tr("Highlights of this release."), u"small"_s));
    head->addLayout(titles, 1);
    return head;
}

QHBoxLayout* WhatsNewDialog::buildPicker()
{
    // The Version picker on its own row; each release with its date, newest first. Releases
    // not out yet stay out, except the one running (a build ahead of the last release).
    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    QLabel* label = makeLabel(tr("Version"), u"small"_s);
    row->addWidget(label);
    m_picker->setObjectName(u"versionPicker"_s);
    m_picker->setAccessibleName(tr("Version"));
    label->setBuddy(m_picker);
    for (const ChangelogRelease& release : changelogReleases(m_markdown)) {
        if (release.date.isValid() || release.version == m_running) {
            m_releases.append(release);
        }
    }
    for (qsizetype i = 0; i < m_releases.size(); ++i) {
        const ChangelogRelease& r = m_releases.at(i);
        const QString name = i == 0 ? tr("%1 (latest)").arg(r.version) : r.version;
        const QString when = r.date.isValid() ? longDate(r.date) : tr("not released yet");
        m_picker->addItem(tr("%1 · %2").arg(name, when), r.version);
    }
    row->addWidget(m_picker);
    row->addStretch();
    return row;
}

QFrame* WhatsNewDialog::buildNotes()
{
    auto* card = new QFrame;
    card->setObjectName(u"card"_s);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    m_notes->setObjectName(u"whatsNewNotes"_s);
    m_notes->setReadOnly(true);
    m_notes->setFrameShape(QFrame::NoFrame);
    m_notes->viewport()->setAutoFillBackground(false);
    m_notes->setOpenExternalLinks(true);
    m_notes->setFocusPolicy(Qt::NoFocus); // Enter goes to Got it, not to a link
    m_notes->setAccessibleName(tr("Release notes"));
    layout->addWidget(m_notes);
    return card;
}

QHBoxLayout* WhatsNewDialog::buildFoot(QPushButton*& ok)
{
    auto* foot = new QHBoxLayout;
    foot->setSpacing(8);
    foot->addStretch();
    QPushButton* full = makeButton(tr("Full changelog"));
    full->setObjectName(u"fullChangelog"_s);
    full->setAutoDefault(false);
    connect(full, &QPushButton::clicked, this,
            [] { QDesktopServices::openUrl(QUrl(QString::fromLatin1(kChangelogUrl))); });
    foot->addWidget(full);
    ok = makeButton(tr("Got it"), u"primary"_s);
    ok->setObjectName(u"gotIt"_s);
    ok->setDefault(true);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    foot->addWidget(ok);
    return foot;
}

void WhatsNewDialog::showVersion(const QString& version)
{
    const int index = m_picker->findData(version);
    if (index < 0) {
        return;
    }
    if (index != m_picker->currentIndex()) {
        m_picker->setCurrentIndex(index); // comes back here through currentIndexChanged
        return;
    }
    m_title->setText(tr("What's new in Paraphrase %1").arg(version));
    m_notes->setMarkdown(changelogSection(m_markdown, version));
    // The Markdown import sizes headings itself, over any style sheet: the mock's small bold
    // heading per kind of change (Added, Fixed).
    for (QTextBlock block = m_notes->document()->begin(); block.isValid(); block = block.next()) {
        if (block.blockFormat().headingLevel() > 0) {
            QTextCursor cursor(block);
            cursor.select(QTextCursor::BlockUnderCursor);
            QTextCharFormat format;
            format.setProperty(QTextFormat::FontPixelSize, kHeadingPx);
            format.setProperty(QTextFormat::FontSizeAdjustment, 0);
            format.setFontWeight(QFont::DemiBold);
            cursor.mergeCharFormat(format);
            QTextBlockFormat spacing = block.blockFormat();
            spacing.setTopMargin(kHeadingTop);
            spacing.setBottomMargin(kHeadingBottom);
            cursor.setBlockFormat(spacing);
        }
    }
}

QString WhatsNewDialog::shownVersion() const
{
    return m_picker->count() > 0 ? m_picker->currentData().toString() : m_running;
}

void WhatsNewDialog::applyTheme()
{
    m_tokens = Theme::current();
    setStyleSheet(
        windowStyleSheet(m_tokens) +
        u"QDialog#whatsNewDialog { background: %1; color: %2; font-size: 14px; }"_s.arg(
            m_tokens.bg.name(), m_tokens.text.name()) +
        u"QLabel#badge { background: %1; border-radius: 12px; }"_s.arg(m_tokens.accentSoft.name()) +
        u"QTextBrowser#whatsNewNotes { background: transparent; border: none; font-size: 14px; }"_s);
    m_badge->setPixmap(Theme::icon(u"pen"_s, m_tokens.accent, kBadgeIcon).pixmap(kBadgeIcon, kBadgeIcon));
}

void WhatsNewDialog::changeEvent(QEvent* event)
{
    if ((event->type() == QEvent::ThemeChange || event->type() == QEvent::PaletteChange) &&
        Theme::current().dark != m_tokens.dark) {
        applyTheme();
    }
    QDialog::changeEvent(event);
}

} // namespace paraphrase::app
