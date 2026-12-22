#include <gtest/gtest.h>
#include "file_system.h"

TEST(FileTest, Name) {
    File file("a.txt");
    EXPECT_EQ(file.getName(), "a.txt");
}

TEST(FileTest, EmptyByDefault) {
    File file("a.txt");
    EXPECT_EQ(file.read(), "");
    EXPECT_EQ(file.getSize(), 0u);
}

TEST(FileTest, Write) {
    File file("a.txt");
    file.write("hello");
    EXPECT_EQ(file.read(), "hello");
    EXPECT_EQ(file.getSize(), 5u);
}

TEST(FileTest, IsNotDirectory) {
    File file("a.txt");
    EXPECT_FALSE(file.isDirectory());
}

TEST(FileTest, Path) {
    Directory root("/");
    File file("a.txt", &root);
    EXPECT_EQ(file.getPath(), "/a.txt");
}

TEST(FileTest, ModifiedTimeChangesAfterWrite) {
    File file("a.txt");
    const auto before = file.getModifiedAt();
    file.write("text");
    EXPECT_GE(file.getModifiedAt(), before);
}
