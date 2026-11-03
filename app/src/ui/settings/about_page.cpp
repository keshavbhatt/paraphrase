#include "ui/settings/about_page.h"

#include "ui/common/widgets.h"
#include "ui/common/window_style.h"
#include "ui/core/changelog.h"
#include "ui/main/whats_new_dialog.h"
#include "ui/models/models_controller.h"

#include <QApplication>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include <tuple>

using namespace Qt::StringLiterals;

namespace paraphrase::app {
namespace {

const QString kWebsite = u"https://ktechpit.com"_s;
const QString kProductPage = u"https://ktechpit.com/USS/public/product.php?slug=paraphrase"_s;
const QString kSourceCode = u"https://github.com/keshavbhatt/paraphrase"_s;
const QString kDonate = u"https://www.paypal.com/paypalme/keshavnrj/10"_s; // as Omnidict and the metainfo
const QString kMoreApps = u"https://ktechpit.com/USS/public/products.php"_s;
const QString kWhatsNew = u"whats-new"_s;

QLabel* paragraph(const QString& text, const QString& role = {})
{
    QLabel* l = makeLabel(text, role);
    l->setWordWrap(true);
    l->setMaximumWidth(560);
    return l;
}

} // namespace

AboutPage::AboutPage(ModelsController& models, QWidget* parent)
    : QWidget(parent)
    , m_models(models)
    , m_modelLines(new QVBoxLayout)
    , m_version(makeLabel({}, u"muted"_s))
    , m_author(makeLabel({}))
{
    auto* col = new QVBoxLayout(this);
    col->setContentsMargins(0, 0, 0, 0);
    col->setSpacing(10);
    col->addWidget(makeLabel(tr("About Paraphrase"), u"h1"_s));
    // "Version 0.2.0 · What's new" (whats-new.html, c), as Omnidict's About.
    m_version->setObjectName(u"version"_s);
    m_version->setTextFormat(Qt::RichText);
    m_version->setTextInteractionFlags(Qt::TextBrowserInteraction);
    connect(m_version, &QLabel::linkActivated, this, &AboutPage::openWhatsNew);
    col->addWidget(m_version);
    col->addWidget(
        paragraph(tr("A private writing assistant: proofread, change tone and reply, with a language model "
                     "that runs on this computer. Free software under the GNU General Public License, "
                     "version 3 or later.")));
    m_author->setObjectName(u"author"_s);
    m_author->setTextFormat(Qt::RichText);
    m_author->setOpenExternalLinks(true);
    col->addWidget(m_author);
    auto* links = new QHBoxLayout;
    links->setSpacing(8);
    for (const auto& [name, text, url] : {
             std::tuple{u"productPage"_s, tr("Product page"), kProductPage},
             std::tuple{u"sourceCode"_s, tr("Source code"), kSourceCode},
             std::tuple{u"donate"_s, tr("Donate"), kDonate},
             std::tuple{u"moreApps"_s, tr("More apps"), kMoreApps},
         }) {
        QPushButton* button = makeButton(text);
        button->setObjectName(name);
        button->setToolTip(url);
        connect(button, &QPushButton::clicked, this, [url] { QDesktopServices::openUrl(QUrl(url)); });
        links->addWidget(button);
    }
    links->addStretch();
    col->addLayout(links);
    col->addSpacing(6);
    col->addWidget(makeLabel(tr("Built with"), u"h2"_s));
    col->addWidget(
        paragraph(tr("llama.cpp (MIT), yaml-cpp (MIT), Qt (LGPL-3.0), Lucide icons (ISC)."), u"muted"_s));
    col->addSpacing(6);
    col->addWidget(makeLabel(tr("Models"), u"h2"_s));
    m_modelLines->setSpacing(4);
    col->addLayout(m_modelLines);
    col->addStretch();
    connect(&m_models, &ModelsController::changed, this, &AboutPage::reload);
    updateLinks();
}

void AboutPage::setTheme(const Tokens& tokens)
{
    m_tokens = tokens;
    updateLinks();
    reload();
}

void AboutPage::updateLinks()
{
    m_version->setText(tr("Version %1 · %2")
                           .arg(QApplication::applicationVersion().toHtmlEscaped(),
                                link(kWhatsNew, tr("What's new"), m_tokens)));
    m_author->setText(
        tr("Designed and developed by Keshav Bhatt, %1").arg(link(kWebsite, u"ktechpit.com"_s, m_tokens)));
}

void AboutPage::openWhatsNew()
{
    auto* dialog = new WhatsNewDialog(releaseVersion(QApplication::applicationVersion()), window());
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->open();
}

void AboutPage::reload()
{
    while (const QLayoutItem* item = m_modelLines->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }
    for (const ModelInfo& m : m_models.models()) {
        if (!m.isModel() || !m.installed) {
            continue;
        }
        QLabel* line = makeLabel(tr("%1 by %2, %3")
                                     .arg(m.name.toHtmlEscaped(), m.maker().toHtmlEscaped(),
                                          link(m.licenceUrl, m.licence.toHtmlEscaped(), m_tokens)),
                                 u"muted"_s);
        line->setTextFormat(Qt::RichText);
        line->setOpenExternalLinks(true);
        m_modelLines->addWidget(line);
    }
    // count(), not isEmpty(): a layout counts lines it has not shown yet as empty, so a reload
    // while the page is open said "No model" under the models it had just listed.
    if (m_modelLines->count() == 0) {
        m_modelLines->addWidget(makeLabel(tr("No model is installed yet."), u"muted"_s));
    }
}

} // namespace paraphrase::app
