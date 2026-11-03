// What's new: the changelog parser, when it opens on its own, and the dialog (whats-new.html).

#include "ui/core/changelog.h"
#include "ui/main/whats_new_dialog.h"

#include <QComboBox>
#include <QLabel>
#include <QTextBrowser>
#include <QtTest>

using namespace Qt::StringLiterals;
using namespace paraphrase::app;

namespace {

const QString kChangelog = uR"(# Changelog

Intro text.

## [0.3.0] - unreleased

Next one.

### Added
- Something new.

## [0.2.0] - 2026-11-04

Natural and Markdown.

### Added
- A Natural tone.

### Fixed
- A fix.

## [v0.1.0] - 2026-10-29

The first version.

[0.2.0]: https://example.com/compare
[0.1.0]: https://example.com/tag
)"_s;

} // namespace

class TestChangelog : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void listsReleasesNewestFirstWithDates()
    {
        const QList<ChangelogRelease> releases = changelogReleases(kChangelog);
        QCOMPARE(releases.size(), 3);
        QCOMPARE(releases.at(0).version, u"0.3.0"_s);
        QVERIFY(!releases.at(0).date.isValid()); // unreleased
        QCOMPARE(releases.at(1).date, QDate(2026, 11, 4));
        QCOMPARE(releases.at(2).version, u"0.1.0"_s); // the "v" goes
    }

    void cutsOneSectionWithoutLinkReferences()
    {
        const QString section = changelogSection(kChangelog, u"0.2.0"_s);
        QVERIFY(section.startsWith(u"Natural and Markdown."_s));
        QVERIFY(section.contains(u"### Fixed\n- A fix."_s));
        QVERIFY(!section.contains(u"0.1.0"_s));
        QCOMPARE(changelogSection(kChangelog, u"0.1.0"_s), u"The first version."_s);
        QVERIFY(changelogSection(kChangelog, u"9.9.9"_s).isEmpty());
    }

    void opensOnItsOwnOnlyAfterAnUpdate()
    {
        QCOMPARE(releaseVersion(u"0.2.0 (1a2b3c4)"_s), u"0.2.0"_s);
        // An update from a version that recorded what it showed.
        QVERIFY(shouldShowWhatsNew(u"0.1.0"_s, u"0.2.0"_s, true, kChangelog));
        // From 0.1.0, which had no What's new: nothing seen, but the app was used.
        QVERIFY(shouldShowWhatsNew({}, u"0.2.0"_s, true, kChangelog));
        // Already seen, a new install, or a build without notes.
        QVERIFY(!shouldShowWhatsNew(u"0.2.0"_s, u"0.2.0"_s, true, kChangelog));
        QVERIFY(!shouldShowWhatsNew({}, u"0.2.0"_s, false, kChangelog));
        QVERIFY(!shouldShowWhatsNew(u"0.1.0"_s, u"0.2.1"_s, true, kChangelog));
        QVERIFY(!shouldShowWhatsNew(u"0.1.0"_s, {}, true, kChangelog));
    }

    void projectVersionHasNotes()
    {
        // A release cannot ship without notes (whats-new.html note 6).
        const QString version = QStringLiteral(PARAPHRASE_PROJECT_VERSION);
        QVERIFY2(!changelogSection(bundledChangelog(), version).isEmpty(),
                 qPrintable(u"CHANGELOG.md has no section for "_s + version));
    }

    void dialogListsReleasesWithDatesAndFollowsThePicker()
    {
        const WhatsNewDialog dialog(u"0.2.0"_s, nullptr, kChangelog);
        auto* picker = dialog.findChild<QComboBox*>(u"versionPicker"_s);
        QVERIFY(picker != nullptr);
        // 0.3.0 is not out and not running, so it stays out.
        QCOMPARE(picker->count(), 2);
        QCOMPARE(picker->itemText(0), u"0.2.0 (latest) · 4 November 2026"_s);
        QCOMPARE(picker->itemText(1), u"0.1.0 · 29 October 2026"_s);
        QCOMPARE(dialog.shownVersion(), u"0.2.0"_s);
        const auto* title = dialog.findChild<QLabel*>(u"whatsNewTitle"_s);
        QCOMPARE(title->text(), u"What's new in Paraphrase 0.2.0"_s);
        const auto* notes = dialog.findChild<QTextBrowser*>(u"whatsNewNotes"_s);
        QVERIFY(notes->toPlainText().contains(u"A Natural tone."_s));

        picker->setCurrentIndex(1);
        QCOMPARE(dialog.shownVersion(), u"0.1.0"_s);
        QCOMPARE(title->text(), u"What's new in Paraphrase 0.1.0"_s);
        QVERIFY(notes->toPlainText().contains(u"The first version."_s));
    }

    void aBuildAheadListsItsOwnUnreleasedNotes()
    {
        const WhatsNewDialog dialog(u"0.3.0"_s, nullptr, kChangelog);
        const auto* picker = dialog.findChild<QComboBox*>(u"versionPicker"_s);
        QCOMPARE(picker->count(), 3);
        QCOMPARE(picker->itemText(0), u"0.3.0 (latest) · not released yet"_s);
        QCOMPARE(dialog.shownVersion(), u"0.3.0"_s);
    }
};

QTEST_MAIN(TestChangelog)
#include "tst_changelog.moc"
