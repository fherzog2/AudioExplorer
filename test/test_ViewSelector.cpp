// SPDX-License-Identifier: GPL-2.0-only
#include "gtest/gtest.h"
#include "tools.h"

#include "MainWindow.h"
#include "AudioLibraryView.h"

TEST(ViewSelector, setButtonCheckedFromId)
{
    const auto app = makeApplication();

    ViewSelector view_selector;

    const auto* filter_box = view_selector.findChild<QLineEdit*>();

    AudioLibraryViewAllArtists artists{QString()};
    AudioLibraryViewAllAlbums albums{QString()};
    AudioLibraryViewAllTracks tracks{QString()};
    AudioLibraryViewAllGenres genres{QString()};
    AudioLibraryViewAllYears years;
    AudioLibraryViewDuplicateAlbums duplicates;

    view_selector.setButtonCheckedFromId(artists.getId());
    EXPECT_TRUE(filter_box->isEnabled());

    view_selector.setButtonCheckedFromId(years.getId());
    EXPECT_FALSE(filter_box->isEnabled());

    view_selector.setButtonCheckedFromId(albums.getId());
    EXPECT_TRUE(filter_box->isEnabled());

    view_selector.setButtonCheckedFromId(duplicates.getId());
    EXPECT_FALSE(filter_box->isEnabled());

    view_selector.setButtonCheckedFromId(tracks.getId());
    EXPECT_TRUE(filter_box->isEnabled());

    view_selector.setButtonCheckedFromId(genres.getId());
    EXPECT_TRUE(filter_box->isEnabled());
}
