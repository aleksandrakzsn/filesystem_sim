#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>

// предварительное объявление: node ссылается на directory, а directory наследует node
class Directory;

// базовый абстрактный класс для всех узлов
class Node {
protected:
    std::string name;
    Directory* parent;
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point modifiedAt;

    // directory может менять parent у дочерних узлов
    friend class Directory;

    void updateModifiedTime();

public:
    Node(const std::string& name, Directory* parent = nullptr);
    // виртуальный деструктор обязателен при наследовании
    virtual ~Node() = default;

    std::string getName() const { return name; }
    Directory* getParent() const { return parent; }
    std::string getPath() const;

    // чисто виртуальные: делают node абстрактным
    virtual bool isDirectory() const = 0;
    virtual size_t getSize() const = 0;
    virtual void printInfo() const = 0;
};

// файл
class File : public Node {
private:
    std::string content;
    size_t size;

public:
    File(const std::string& name, Directory* parent = nullptr);

    std::string read() const;
    void write(const std::string& newContent);
    size_t getSize() const override;

    bool isDirectory() const override { return false; }
    void printInfo() const override;
};

// директория
class Directory : public Node {
private:
    // unique_ptr: удаление папки удаляет и все вложенные узлы
    std::vector<std::unique_ptr<Node>> children;

public:
    Directory(const std::string& name, Directory* parent = nullptr);

    bool add(std::unique_ptr<Node> node);
    bool remove(const std::string& name);
    Node* find(const std::string& name) const;
    void list() const;

    bool isEmpty() const { return children.empty(); }
    const std::vector<std::unique_ptr<Node>>& getChildren() const { return children; }

    bool isDirectory() const override { return true; }
    size_t getSize() const override;
    void printInfo() const override;
};

// фасад: единая точка входа для команд
class FileSystem {
private:
    std::unique_ptr<Directory> root;
    Directory* currentDirectory;

    std::vector<std::string> splitPath(const std::string& path) const;
    Node* resolvePath(const std::string& path) const;
    Directory* resolveParentForCreation(const std::string& path, std::string& outName) const;

    void printTree(const Directory* dir, const std::string& prefix) const;

public:
    FileSystem();

    void mkdir(const std::string& path);
    void touch(const std::string& path);
    void cd(const std::string& path);
    void ls(const std::string& path = "") const;
    void rm(const std::string& path);
    void cat(const std::string& path) const;
    void write(const std::string& path, const std::string& content);
    void pwd() const;
    void tree() const;
};