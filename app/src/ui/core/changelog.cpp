#include "ui/core/changelog.h"

#include <QFile>
#include <QRegularExpression>
#include <QStringList>

using namespace Qt::StringLiterals;

namespace paraphrase::app {
namespace {

const QRegularExpression& headingPattern()
{
    static const QRegularExpression kHeading(u"^## \\[v?([^\\]]+)\\](.*)$"_s);
    return kHeading;
}

QStringList lines(const QString& markdown)
{
    QStringList out = markdown.split(u'\n');
    for (QString& line : out) {
        if (line.endsWith(u'\r')) {
            line.chop(1);
        }
    }
    return out;
}

} // namespace

QList<ChangelogRelease> changelogReleases(const QString& markdown)
{
    static const QRegularExpression kDate(u"(\\d{4}-\\d{2}-\\d{2})"_s);
    QList<ChangelogRelease> releases;
    for (const QString& line : lines(markdown)) {
        const QRegularExpressionMatch m = headingPattern().match(line);
        if (!m.hasMatch()) {
            continue;
        }
        const QRegularExpressionMatch date = kDate.match(m.captured(2));
        releases.append({
            .version = m.captured(1).trimmed(),
            .date = date.hasMatch() ? QDate::fromString(date.captured(1), Qt::ISODate) : QDate(),
        });
    }
    return releases;
}

QString changelogSection(const QString& markdown, const QString& version)
{
    static const QRegularExpression kLinkReference(u"^\\[[^\\]]+\\]:\\s*\\S+"_s);
    QStringList body;
    bool inside = false;
    for (const QString& line : lines(markdown)) {
        if (line.startsWith(u"## "_s)) {
            if (inside) {
                break;
            }
            const QRegularExpressionMatch m = headingPattern().match(line);
            inside = m.hasMatch() && m.captured(1).trimmed() == version;
            continue;
        }
        if (inside && !kLinkReference.match(line).hasMatch()) {
            body << line;
        }
    }
    while (!body.isEmpty() && body.first().trimmed().isEmpty()) {
        body.removeFirst();
    }
    while (!body.isEmpty() && body.last().trimmed().isEmpty()) {
        body.removeLast();
    }
    return body.join(u'\n');
}

QString bundledChangelog()
{
    QFile file(u":/text/CHANGELOG.md"_s);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

QString releaseVersion(const QString& applicationVersion)
{
    return applicationVersion.section(u' ', 0, 0);
}

bool shouldShowWhatsNew(const QString& seenVersion, const QString& running, bool usedBefore,
                        const QString& markdown)
{
    if (running.isEmpty() || seenVersion == running || !usedBefore) {
        return false;
    }
    return !changelogSection(markdown, running).isEmpty();
}

} // namespace paraphrase::app
