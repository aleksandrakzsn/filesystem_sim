#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <vector>

// объявление класса Directory (Node содержит указатель на Directory до объявления)
class Directory;

// базовый полиморфный класс элементов файловой системы (File и Directory)
class Node {
protected:
    std::string name;
    Directory* parent;
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point modifiedAt;

    friend class Directory; // Directory изменяет родителя дочернего узла

    void updateModifiedTime(); // обновление времени изменения на текущее

public:
    Node(const std::string& name, Directory* parent = nullptr); //конструктор
    virtual ~Node() = default; //виртуальный деструктор (для правильного уничтожения объектов-наследников)

    std::string getName() const { return name; } /// геттеры
    Directory* getParent() const { return parent; }
    std::string getPath() const;

    std::chrono::system_clock::time_point getCreatedAt() const {
        return createdAt;
    }

    std::chrono::system_clock::time_point getModifiedAt() const {
        return modifiedAt;
    }

    virtual bool isDirectory() const = 0; //виртуальные методы для наследников (динамическое связывание)
    virtual size_t getSize() const = 0;
    virtual void printInfo() const = 0;
};

// файл, наследование от Node
class File : public Node {
private:
    std::string content;
    size_t size;

public:
    File(const std::string& name, Directory* parent = nullptr); //конструктор

    std::string read() const; //чтение содержимого
    void write(const std::string& newContent); //перезапись содержимого (string)
    //явное переопределение виртуальных функций
    size_t getSize() const override;
    bool isDirectory() const override { return false; }
    void printInfo() const override;
};

// директория
class Directory : public Node {
private:
    std::vector<std::unique_ptr<Node>> children; // директория владеет дочерними узлами

public:
    Directory(const std::string& name, Directory* parent = nullptr); // конструктор

    bool add(std::unique_ptr<Node> node); //добавление нового объекта в директорию
    bool remove(const std::string& name);
    Node* find(const std::string& name) const;
    void list() const;

    bool isEmpty() const { return children.empty(); }
    const std::vector<std::unique_ptr<Node>>& getChildren() const { //возврат ссылки на контейнер дочерних элементов
        return children;
    }

    bool isDirectory() const override { return true; }
    size_t getSize() const override; //размер складывается из размеров всех дочерних элементов
    void printInfo() const override;
};

// единая точка входа для команд
class FileSystem {
private:
    std::unique_ptr<Directory> root;
    Directory* currentDirectory;

    std::vector<std::string> splitPath(const std::string& path) const;
    Node* resolvePath(const std::string& path) const;
    Directory* resolveParentForCreation(
        const std::string& path,
        std::string& outName
    ) const;

    void printTree(const Directory* dir, const std::string& prefix) const;

public:
    FileSystem();

    // указатель на текущую директорию
    Directory* getCurrentDirectory() const { return currentDirectory; }

    void mkdir(const std::string& path);
    void touch(const std::string& path);
    void cd(const std::string& path);
    void ls(const std::string& path = "") const;
    void rm(const std::string& path);
    void cat(const std::string& path) const;
    void write(const std::string& path, const std::string& content);
    void pwd() const;
    void tree() const;
    void stat(const std::string& path) const;
};
