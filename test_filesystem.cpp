#include <gtest/gtest.h>
#include <iostream>
#include <sstream>

#include "file_system.h"

TEST(FileSystemTest, StartsAtRoot) {
    FileSystem fs;
    ASSERT_NE(fs.getCurrentDirectory(), nullptr);
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/");
}

TEST(FileSystemTest, Mkdir) {
    FileSystem fs;
    fs.mkdir("a");
    EXPECT_NE(fs.getCurrentDirectory()->find("a"), nullptr);
}

TEST(FileSystemTest, MkdirDuplicate) {
    FileSystem fs;
    fs.mkdir("a");
    fs.mkdir("a");
    EXPECT_EQ(fs.getCurrentDirectory()->getChildren().size(), 1u);
}

TEST(FileSystemTest, MkdirMissingParent) {
    FileSystem fs;
    fs.mkdir("a/b");
    EXPECT_EQ(fs.getCurrentDirectory()->getChildren().size(), 0u);
}

TEST(FileSystemTest, Touch) {
    FileSystem fs;
    fs.touch("a.txt");

    Node* node = fs.getCurrentDirectory()->find("a.txt");
    ASSERT_NE(node, nullptr);
    EXPECT_FALSE(node->isDirectory());
}

TEST(FileSystemTest, Cd) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/a");
}

TEST(FileSystemTest, CdUp) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    fs.cd("..");
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/");
}

TEST(FileSystemTest, CdToFile) {
    FileSystem fs;
    fs.touch("a.txt");
    fs.cd("a.txt");
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/");
}

TEST(FileSystemTest, RmFile) {
    FileSystem fs;
    fs.touch("a.txt");
    fs.rm("a.txt");
    EXPECT_EQ(fs.getCurrentDirectory()->find("a.txt"), nullptr);
}

TEST(FileSystemTest, RmNonEmpty) {
    FileSystem fs;
    fs.mkdir("a");
    fs.touch("a/b.txt");
    fs.rm("a");
    EXPECT_NE(fs.getCurrentDirectory()->find("a"), nullptr);
}

TEST(FileSystemTest, RmRoot) {
    FileSystem fs;
    fs.rm("/");
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/");
}

TEST(FileSystemTest, Write) {
    FileSystem fs;
    fs.touch("a.txt");
    fs.write("a.txt", "hi");

    Node* node = fs.getCurrentDirectory()->find("a.txt");
    ASSERT_NE(node, nullptr);
    EXPECT_EQ(static_cast<File*>(node)->read(), "hi");
}

TEST(FileSystemTest, RelativeAfterCd) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    fs.touch("b.txt");
    EXPECT_NE(fs.getCurrentDirectory()->find("b.txt"), nullptr);
}

TEST(FileSystemTest, AbsolutePath) {
    FileSystem fs;
    fs.mkdir("a");
    fs.mkdir("a/b");
    fs.touch("a/b/file.txt");

    fs.cd("/a/b");
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/a/b");
}

TEST(FileSystemTest, DotPath) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");
    fs.cd(".");
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/a");
}

TEST(FileSystemTest, RootBoundary) {
    FileSystem fs;
    fs.cd("..");
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/");
}

TEST(FileSystemTest, CannotRemoveCurrentDirectory) {
    FileSystem fs;
    fs.mkdir("a");
    fs.cd("a");

    testing::internal::CaptureStderr();
    fs.rm(".");
    const std::string error = testing::internal::GetCapturedStderr();

    EXPECT_NE(error.find("нельзя удалить"), std::string::npos);
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/a");
}

TEST(FileSystemTest, CannotRemoveCurrentDirectoryParent) {
    FileSystem fs;
    fs.mkdir("a");
    fs.mkdir("a/b");
    fs.cd("a/b");

    testing::internal::CaptureStderr();
    fs.rm("/a");
    const std::string error = testing::internal::GetCapturedStderr();

    EXPECT_NE(error.find("нельзя удалить"), std::string::npos);
    EXPECT_EQ(fs.getCurrentDirectory()->getPath(), "/a/b");
}

TEST(FileSystemTest, InvalidNameIsRejected) {
    FileSystem fs;

    testing::internal::CaptureStderr();
    fs.touch("..");
    const std::string error = testing::internal::GetCapturedStderr();

    EXPECT_NE(error.find("Ошибка"), std::string::npos);
    EXPECT_TRUE(fs.getCurrentDirectory()->isEmpty());
}

TEST(FileSystemTest, TreeDoesNotPrintDoubleSlash) {
    FileSystem fs;

    testing::internal::CaptureStdout();
    fs.tree();
    const std::string output = testing::internal::GetCapturedStdout();

    EXPECT_EQ(output, "/\n");
}

TEST(FileSystemTest, StatPrintsObjectInformation) {
    FileSystem fs;
    fs.touch("a.txt");

    testing::internal::CaptureStdout();
    fs.stat("a.txt");
    const std::string output = testing::internal::GetCapturedStdout();

    EXPECT_NE(output.find("Имя: a.txt"), std::string::npos);
    EXPECT_NE(output.find("Тип: файл"), std::string::npos);
    EXPECT_NE(output.find("Создан:"), std::string::npos);
    EXPECT_NE(output.find("Изменён:"), std::string::npos);
}
