#pragma once

#include "ui/common/theme.h"

#include <QWidget>

class QLabel;
class QVBoxLayout;

namespace paraphrase::app {

class ModelsController;

/// Settings, About: the version with What's new, the licence, who made it with the product page,
/// source code and donate links, what Paraphrase is built with and the licence of each
/// installed model.
class AboutPage : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(AboutPage)

public:
    explicit AboutPage(ModelsController& models, QWidget* parent = nullptr);
    ~AboutPage() override = default;

    /// Link colours for the current theme.
    void setTheme(const Tokens& tokens);

private:
    void reload();
    void openWhatsNew();
    /// The version line with What's new and the author line, in the theme's link colour.
    void updateLinks();

    ModelsController& m_models;
    QVBoxLayout* m_modelLines = nullptr;
    QLabel* m_version = nullptr;
    QLabel* m_author = nullptr;
    Tokens m_tokens;
};

} // namespace paraphrase::app
