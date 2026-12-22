#include <gtest/gtest.h>
#include "file_system.h"

TEST(DirectoryTest, Empty) {
    Directory directory("dir");
    EXPECT_TRUE(directory.isEmpty());
    EXPECT_EQ(directory.getSize(), 0u);
}

TEST(DirectoryTest, Add) {
    Directory directory("dir");
    EXPECT_TRUE(directory.add(std::make_unique<File>("a.txt")));
    EXPECT_NE(directory.find("a.txt"), nullptr);
}

TEST(DirectoryTest, AddDuplicate) {
    Directory directory("dir");
    directory.add(std::make_unique<File>("a.txt"));
    EXPECT_FALSE(directory.add(std::make_unique<File>("a.txt")));
    EXPECT_EQ(directory.getChildren().size(), 1u);
}

TEST(DirectoryTest, AddSetsParent) {
    Directory directory("dir");
    auto file = std::make_unique<File>("a.txt");
    File* raw = file.get();

    directory.add(std::move(file));
    EXPECT_EQ(raw->getParent(), &directory);
}

TEST(DirectoryTest, Remove) {
    Directory directory("dir");
    directory.add(std::make_unique<File>("a.txt"));

    EXPECT_TRUE(directory.remove("a.txt"));
    EXPECT_EQ(directory.find("a.txt"), nullptr);
}

TEST(DirectoryTest, RemoveMissing) {
    Directory directory("dir");
    EXPECT_FALSE(directory.remove("nope"));
}

TEST(DirectoryTest, RemoveNonEmpty) {
    Directory directory("dir");
    auto subdirectory = std::make_unique<Directory>("sub");
    subdirectory->add(std::make_unique<File>("a.txt"));
    directory.add(std::move(subdirectory));

    EXPECT_FALSE(directory.remove("sub"));
}

TEST(DirectoryTest, SizeRecursive) {
    Directory directory("dir");

    auto file1 = std::make_unique<File>("a.txt");
    file1->write("12345");
    directory.add(std::move(file1));

    auto subdirectory = std::make_unique<Directory>("sub");
    auto file2 = std::make_unique<File>("b.txt");
    file2->write("123");
    subdirectory->add(std::move(file2));
    directory.add(std::move(subdirectory));

    EXPECT_EQ(directory.getSize(), 8u);
}

TEST(DirectoryTest, RejectInvalidNames) {
    Directory directory("dir");

    EXPECT_FALSE(directory.add(std::make_unique<File>("")));
    EXPECT_FALSE(directory.add(std::make_unique<File>(".")));
    EXPECT_FALSE(directory.add(std::make_unique<File>("..")));
    EXPECT_FALSE(directory.add(std::make_unique<File>("a/b")));
    EXPECT_TRUE(directory.isEmpty());
}
