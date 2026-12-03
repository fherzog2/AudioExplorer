// SPDX-License-Identifier: GPL-2.0-only
#include "gtest/gtest.h"
#include "ChooseEnabledDirectoriesDialog.h"

#include <filesystem>
#include <QApplication>
#include <QDir>
#include <QTemporaryDir>

class ChooseEnabledDirectories : public testing::Test
{
public:
    std::filesystem::path lib1;
    std::filesystem::path lib2;

    void SetUp() override
    {
        static int argc = 1;
        static char arg0[] = "test";
        static char* argv[] = { arg0, nullptr };
        app = std::make_unique<QApplication>(argc, argv);

        temp_dir = std::make_unique<QTemporaryDir>();
        ASSERT_TRUE(temp_dir->isValid());

        const auto temp_dir_path = std::filesystem::path(temp_dir->path().toStdU16String());

        lib1 = temp_dir_path / "Library 1";
        lib2 = temp_dir_path / "Library 2";

        std::filesystem::create_directories(lib1 / "Pop");
        std::filesystem::create_directories(lib1 / "Rock");
        std::filesystem::create_directories(lib1 / "Metal" / "Heavy");
        std::filesystem::create_directories(lib1 / "Metal" / "Thrash");

        std::filesystem::create_directories(lib2);
    }

    void TearDown() override
    {
        temp_dir.reset();
        app.reset();
    }

private:
    std::unique_ptr<QApplication> app;
    std::unique_ptr<QTemporaryDir> temp_dir;
};

TEST_F(ChooseEnabledDirectories, SetAndGetEnabledDirs)
{
    ChooseEnabledDirectoriesDialog dialog(nullptr);
    dialog.addRoot(QString::fromStdU16String(lib1.u16string()));
    dialog.addRoot(QString::fromStdU16String(lib2.u16string()));

    const QStringList enabled {
        QDir::cleanPath(QString::fromStdU16String((lib1 / "Metal").u16string())),
        QDir::cleanPath(QString::fromStdU16String(lib2.u16string()))
    };

    dialog.setEnabledDirs(enabled);

    EXPECT_EQ(enabled, dialog.getEnabledDirs()) << dialog.formatAsString().toStdString();
}

TEST_F(ChooseEnabledDirectories, NonExistantDirs)
{
    ChooseEnabledDirectoriesDialog dialog(nullptr);
    dialog.addRoot(QString::fromStdU16String(lib1.u16string()));
    dialog.addRoot(QString::fromStdU16String(lib2.u16string()));

    const auto metal = QDir::cleanPath(QString::fromStdU16String((lib1 / "Metal").u16string()));
    const auto jazz = QDir::cleanPath(QString::fromStdU16String((lib1 / "Jazz").u16string()));
    const auto something_else_entirely = QDir::cleanPath(QString::fromStdU16String((lib1.parent_path() / "something else entirely").u16string()));

    const QStringList enabled {
        metal, jazz, something_else_entirely
    };

    dialog.setEnabledDirs(enabled);

    const QStringList expected {
        metal
    };

    const QStringList expected_missing {
        jazz, something_else_entirely
    };

    EXPECT_EQ(expected, dialog.getEnabledDirs()) << dialog.formatAsString().toStdString();

    auto warning_label = dialog.findChild<QLabel*>();
    EXPECT_EQ(warning_label->text().toStdString(), "⚠️ Some previously enabled folders cannot be found anymore!");
    EXPECT_EQ(warning_label->toolTip().toStdString(), "Pressing OK will drop previous invalid folder references.\n\n" + expected_missing.join("\n").toStdString());
}