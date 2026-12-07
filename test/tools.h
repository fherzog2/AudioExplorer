// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <ranges>
#include <QApplication>
#include <AudioLibrary.h>
#include <TrackInfoReader.h>

inline void PrintTo(const QString& str, ::std::ostream* os)
{
    *os << qPrintable(str);
}

namespace {

    [[maybe_unused]] std::unique_ptr<QApplication> makeApplication()
    {
        static int argc = 1;
        static char arg0[] = "test";
        static char* argv[] = { arg0 };
        return std::make_unique<QApplication>(argc, argv);
    }

    [[maybe_unused]] TrackInfo createTrackInfo(QString artist,
        QString album_artist,
        QString album,
        int year,
        QString genre,
        QByteArray cover,
        QString title,
        int track_number,
        int length_milliseconds = 0)
    {
        TrackInfo info;

        info.artist = artist;
        info.album_artist = album_artist;
        info.album = album;
        info.year = year;
        info.genre = genre;
        info.cover = cover;
        info.title = title;
        info.track_number = track_number;
        info.length_milliseconds = length_milliseconds;

        return info;
    }

    [[maybe_unused]] bool compareLibraries(const AudioLibrary& a, const AudioLibrary& b)
    {
        const auto albums_a = a.getAlbums();
        const auto albums_b = b.getAlbums();

        if (albums_a.size() != albums_b.size())
            return false;

        for (const auto& [album_a, album_b] : std::views::zip(albums_a, albums_b))
        {
            if (album_a->getKey() != album_b->getKey())
                return false;

            if (album_a->getCover() != album_b->getCover())
                return false;

            if (album_a->getTracks().size() != album_b->getTracks().size())
                return false;

            auto tracks_a = album_a->getTracks();
            auto tracks_b = album_b->getTracks();

            auto compare_tracks = [](const AudioLibraryTrack* a, const AudioLibraryTrack* b) {
                return a->getFilepath() < b->getFilepath();
            };

            // the library itself does not sort the tracks

            std::ranges::sort(tracks_a, compare_tracks);
            std::ranges::sort(tracks_b, compare_tracks);

            for (const auto& [track_a, track_b] : std::views::zip(album_a->getTracks(), album_b->getTracks()))
            {
                if (*track_a != *track_b)
                    return false;
            }
        }

        return true;
    }
}