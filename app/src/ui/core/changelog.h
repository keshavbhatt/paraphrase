#pragma once

#include <QDate>
#include <QList>
#include <QString>

namespace paraphrase::app {

/// One `## [<version>] - <date>` heading of CHANGELOG.md (Keep a Changelog).
struct ChangelogRelease
{
    QString version; ///< without a `v` prefix
    QDate date;      ///< invalid while the release is not out yet (`- unreleased`)
};

/// Every release heading, in the file's order (newest first). Pure.
[[nodiscard]] QList<ChangelogRelease> changelogReleases(const QString& markdown);

/// The body of `version`'s section: everything after its heading up to the next `## `,
/// trimmed, with `### ` subheadings kept and link reference lines (`[0.1.0]: https://...`)
/// dropped. Empty when the version has no section. Pure.
[[nodiscard]] QString changelogSection(const QString& markdown, const QString& version);

/// The CHANGELOG.md built into the app.
[[nodiscard]] QString bundledChangelog();

/// The version without the git revision the app adds to it ("0.2.0 (1a2b3c4)" -> "0.2.0").
[[nodiscard]] QString releaseVersion(const QString& applicationVersion);

/// Whether What's new opens on its own (whats-new.html note 1): an update happened, so the
/// running version is not the one last seen, the app was used before (a version seen, or a
/// model installed by a version from before What's new), and the changelog has notes for it.
[[nodiscard]] bool shouldShowWhatsNew(const QString& seenVersion, const QString& running, bool usedBefore,
                                      const QString& markdown);

} // namespace paraphrase::app
