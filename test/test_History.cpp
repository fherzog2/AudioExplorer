// SPDX-License-Identifier: GPL-2.0-only
#include "gtest/gtest.h"
#include "tools.h"

#include "MainWindow.h"

TEST(History, addItems)
{
    History history;
    history.addItem(std::make_unique<AudioLibraryViewAllArtists>(QString()), true, nullptr);
    EXPECT_FALSE(history.canGoBack());
    EXPECT_FALSE(history.canGoForward());
    EXPECT_EQ(history.getCurrentItems().size(), 1);

    {
        ViewRestoreData view_restore_data;
        history.addItem(std::make_unique<AudioLibraryViewArtist>("Blind Guardian"), false, &view_restore_data);
        EXPECT_TRUE(history.canGoBack());
        EXPECT_FALSE(history.canGoForward());
        EXPECT_EQ(history.getCurrentItems().size(), 2);
    }

    history.addItem(std::make_unique<AudioLibraryViewAllYears>(), true, nullptr);
    EXPECT_TRUE(history.canGoBack());
    EXPECT_FALSE(history.canGoForward());
    EXPECT_EQ(history.getCurrentItems().size(), 1);

    history.addItem(std::make_unique<AudioLibraryViewAllGenres>(QString()), true, nullptr);
    EXPECT_TRUE(history.canGoBack());
    EXPECT_FALSE(history.canGoForward());
    EXPECT_EQ(history.getCurrentItems().size(), 1);

    history.back();
    EXPECT_TRUE(history.canGoBack());
    EXPECT_TRUE(history.canGoForward());
    EXPECT_EQ(history.getCurrentItems().size(), 1);

    history.back();
    EXPECT_TRUE(history.canGoBack());
    EXPECT_TRUE(history.canGoForward());
    EXPECT_EQ(history.getCurrentItems().size(), 2);

    history.back();
    EXPECT_FALSE(history.canGoBack());
    EXPECT_TRUE(history.canGoForward());
    EXPECT_EQ(history.getCurrentItems().size(), 1);

    history.forward();
    EXPECT_TRUE(history.canGoBack());
    EXPECT_TRUE(history.canGoForward());
    EXPECT_EQ(history.getCurrentItems().size(), 2);

    history.forward();
    EXPECT_TRUE(history.canGoBack());
    EXPECT_TRUE(history.canGoForward());
    EXPECT_EQ(history.getCurrentItems().size(), 1);
}

TEST(History, pruneFollowingItems)
{
    History history;
    history.addItem(std::make_unique<AudioLibraryViewAllArtists>(QString()), true, nullptr);

    {
        ViewRestoreData view_restore_data;
        history.addItem(std::make_unique<AudioLibraryViewArtist>("Blind Guardian"), false, &view_restore_data);
    }

    history.back();
    EXPECT_FALSE(history.canGoBack());
    EXPECT_TRUE(history.canGoForward());

    history.addItem(std::make_unique<AudioLibraryViewAllYears>(), true, nullptr);
    EXPECT_TRUE(history.canGoBack());
    EXPECT_FALSE(history.canGoForward());

    history.back();
    EXPECT_FALSE(history.canGoBack());
    EXPECT_TRUE(history.canGoForward());
}
