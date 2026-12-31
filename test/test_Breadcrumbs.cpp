// SPDX-License-Identifier: GPL-2.0-only
#include "gtest/gtest.h"
#include "tools.h"

#include "MainWindow.h"

TEST(Breadcrumbs, AddRemove)
{
    const auto app = makeApplication();

    BreadcrumbWidget breadcrumbs(nullptr);

    std::vector<QString> texts = {"Artists"};
    breadcrumbs.setButtonTexts(texts);
    EXPECT_EQ(breadcrumbs.getButtonTexts(), texts);

    texts = {"Artists", "Artist", "Album"};
    breadcrumbs.setButtonTexts(texts);
    EXPECT_EQ(breadcrumbs.getButtonTexts(), texts);

    texts = {"Artists", "Artist"};
    breadcrumbs.setButtonTexts(texts);
    EXPECT_EQ(breadcrumbs.getButtonTexts(), texts);

    texts = {"Genres"};
    breadcrumbs.setButtonTexts(texts);
    EXPECT_EQ(breadcrumbs.getButtonTexts(), texts);
}

TEST(Breadcrumbs, Signals)
{
    const auto app = makeApplication();

    BreadcrumbWidget breadcrumbs(nullptr);

    size_t clicked_button_index = std::numeric_limits<size_t>::max();
    QObject::connect(&breadcrumbs, &BreadcrumbWidget::buttonClicked, &breadcrumbs, [&clicked_button_index](size_t index){ clicked_button_index = index; });

    breadcrumbs.setButtonTexts({"A"});
    breadcrumbs.setButtonTexts({"U", "V", "W", "X", "Y", "Z"});
    breadcrumbs.setButtonTexts({"A", "B", "C"});

    const auto find_button_by_text = [](QWidget& w, const QString& text) -> QPushButton* {
        for (auto button : w.findChildren<QPushButton*>())
            if (button->text() == text)
                return button;

        return nullptr;
    };

    find_button_by_text(breadcrumbs, "A")->click();
    EXPECT_EQ(clicked_button_index, 0);
    find_button_by_text(breadcrumbs, "B")->click();
    EXPECT_EQ(clicked_button_index, 1);
    find_button_by_text(breadcrumbs, "C")->click();
    EXPECT_EQ(clicked_button_index, 2);
}