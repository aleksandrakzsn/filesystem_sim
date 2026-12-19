#include "filesystem.hpp"
#include <iostream>
#include <sstream>
#include <ctime>
#include <algorithm>

// node

Node::Node(const std::string& name, Directory* parent)
    : name(name), parent(parent) {
    createdAt = std::chrono::system_clock::now();
    modifiedAt = createdAt;
}

void Node::updateModifiedTime() {
    modifiedAt = std::chrono::system_clock::now();
}

std::string Node::getPath() const {
    // корень — единственный узел без родителя
    if (parent == nullptr) {
        return "/";
    }
    std::string parentPath = parent->getPath();
    if (parentPath == "/") {
        return "/" + name;
    }
    return parentPath + "/" + name;
}

// file

File::File(const std::string& name, Directory* parent)
    : Node(name, parent), content(""), size(0) {}

std::string File::read() const {
    return content;
}

void File::write(const std::string& newContent) {
    content = newContent;
    size = content.size();
    updateModifiedTime();
}

size_t File::getSize() const {
    return size;
}

void File::printInfo() const {
    std::cout << "- " << name << " (" << size << " байт)\n";
}

// directory

Directory::Directory(const std::string& name, Directory* parent)
    : Node(name, parent) {}

bool Directory::add(std::unique_ptr<Node> node) {
    if (!node) return false;
    // имена внутри одной директории уникальны
    if (find(node->getName()) != nullptr) {
        return false;
    }
    node->parent = this;
    children.push_back(std::move(node));
    updateModifiedTime();
    return true;
}

bool Directory::remove(const std::string& name) {
    auto it = std::find_if(children.begin(), children.end(),
        [&name](const std::unique_ptr<Node>& child) {
            return child->getName() == name;
        });

    if (it == children.end()) {
        return false;
    }

    // непустую директорию удалять нельзя
    if ((*it)->isDirectory()) {
        Directory* dir = static_cast<Directory*>(it->get());
        if (!dir->isEmpty()) {
            return false;
        }
    }

    children.erase(it);
    updateModifiedTime();
    return true;
}

Node* Directory::find(const std::string& name) const {
    for (const auto& child : children) {
        if (child->getName() == name) {
            return child.get();
        }
    }
    return nullptr;
}

void Directory::list() const {
    if (children.empty()) {
        std::cout << "(пусто)\n";
        return;
    }
    // полиморфизм: реальный тип определяет, что выведется
    for (const auto& child : children) {
        child->printInfo();
    }
}

size_t Directory::getSize() const {
    // рекурсивно суммируем размеры детей
    size_t total = 0;
    for (const auto& child : children) {
        total += child->getSize();
    }
    return total;
}

void Directory::printInfo() const {
    std::cout << "d " << name << "/\n";
}

// filesystem

FileSystem::FileSystem() {
    root = std::make_unique<Directory>("/", nullptr);
    currentDirectory = root.get();
}

std::vector<std::string> FileSystem::splitPath(const std::string& path) const {
    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string item;
    while (std::getline(ss, item, '/')) {
        if (!item.empty()) {
            parts.push_back(item);
        }
    }
    return parts;
}

Node* FileSystem::resolvePath(const std::string& path) const {
    if (path.empty() || path == ".") {
        return currentDirectory;
    }
    if (path == "/") {
        return root.get();
    }

    // абсолютный путь идёт от корня, относительный — от текущей директории
    Node* current = (path[0] == '/') ? static_cast<Node*>(root.get()) : static_cast<Node*>(currentDirectory);
    auto parts = splitPath(path);

    for (const auto& part : parts) {
        if (part == ".") {
            continue;
        }
        if (part == "..") {
            // выше корня не подняться
            if (current->getParent() != nullptr) {
                current = current->getParent();
            }
            continue;
        }

        if (!current->isDirectory()) {
            return nullptr;
        }
        Directory* dir = static_cast<Directory*>(current);
        current = dir->find(part);
        if (!current) {
            return nullptr;
        }
    }
    return current;
}

Directory* FileSystem::resolveParentForCreation(const std::string& path, std::string& outName) const {
    if (path.empty() || path == "/") return nullptr;

    // отрезаем хвостовой слэш
    std::string cleanPath = path;
    while (cleanPath.size() > 1 && cleanPath.back() == '/') {
        cleanPath.pop_back();
    }

    // отделяем имя от родительского пути
    size_t pos = cleanPath.find_last_of('/');
    std::string parentPath;
    if (pos == std::string::npos) {
        parentPath = "";
        outName = cleanPath;
    } else if (pos == 0) {
        parentPath = "/";
        outName = cleanPath.substr(1);
    } else {
        parentPath = cleanPath.substr(0, pos);
        outName = cleanPath.substr(pos + 1);
    }

    if (outName.empty() || outName == "." || outName == "..") {
        return nullptr;
    }

    Node* parentNode = resolvePath(parentPath);
    if (!parentNode || !parentNode->isDirectory()) {
        return nullptr;
    }
    return static_cast<Directory*>(parentNode);
}

void FileSystem::mkdir(const std::string& path) {
    std::string name;
    Directory* parent = resolveParentForCreation(path, name);
    if (!parent) {
        std::cerr << "Ошибка: неверный путь или родительская директория не найдена.\n";
        return;
    }
    if (!parent->add(std::make_unique<Directory>(name, parent))) {
        std::cerr << "Ошибка: объект '" << name << "' уже существует.\n";
    }
}

void FileSystem::touch(const std::string& path) {
    std::string name;
    Directory* parent = resolveParentForCreation(path, name);
    if (!parent) {
        std::cerr << "Ошибка: неверный путь или родительская директория не найдена.\n";
        return;
    }
    if (!parent->add(std::make_unique<File>(name, parent))) {
        std::cerr << "Ошибка: объект '" << name << "' уже существует.\n";
    }
}

void FileSystem::cd(const std::string& path) {
    Node* target = resolvePath(path);
    if (!target || !target->isDirectory()) {
        std::cerr << "Ошибка: директория '" << path << "' не найдена.\n";
        return;
    }
    currentDirectory = static_cast<Directory*>(target);
}

void FileSystem::ls(const std::string& path) const {
    Node* target = (path.empty()) ? static_cast<Node*>(currentDirectory) : resolvePath(path);
    if (!target) {
        std::cerr << "Ошибка: путь '" << path << "' не найден.\n";
        return;
    }
    if (!target->isDirectory()) {
        target->printInfo();
        return;
    }
    static_cast<Directory*>(target)->list();
}

void FileSystem::rm(const std::string& path) {
    if (path == "/") {
        std::cerr << "Ошибка: нельзя удалить корневую директорию.\n";
        return;
    }
    Node* target = resolvePath(path);
    if (!target) {
        std::cerr << "Ошибка: путь '" << path << "' не найден.\n";
        return;
    }
    // защита от удаления непустой папки
    if (target->isDirectory()) {
        Directory* dir = static_cast<Directory*>(target);
        if (!dir->isEmpty()) {
            std::cerr << "Ошибка: директория не пуста, удаление невозможно.\n";
            return;
        }
    }

    Directory* parent = target->getParent();
    if (!parent || !parent->remove(target->getName())) {
        std::cerr << "Ошибка при удалении.\n";
    }
}

void FileSystem::cat(const std::string& path) const {
    Node* target = resolvePath(path);
    if (!target || target->isDirectory()) {
        std::cerr << "Ошибка: файл '" << path << "' не найден.\n";
        return;
    }
    File* file = static_cast<File*>(target);
    std::cout << file->read() << "\n";
}

void FileSystem::write(const std::string& path, const std::string& content) {
    Node* target = resolvePath(path);
    if (!target || target->isDirectory()) {
        std::cerr << "Ошибка: файл '" << path << "' не найден.\n";
        return;
    }
    File* file = static_cast<File*>(target);
    file->write(content);
}

void FileSystem::pwd() const {
    std::cout << currentDirectory->getPath() << "\n";
}

void FileSystem::printTree(const Directory* dir, const std::string& prefix) const {
    std::cout << prefix << dir->getName() << "/\n";
    for (const auto& child : dir->getChildren()) {
        if (child->isDirectory()) {
            printTree(static_cast<Directory*>(child.get()), prefix + "  ");
        } else {
            std::cout << prefix << "  " << child->getName() << "\n";
        }
    }
}

void FileSystem::tree() const {
    printTree(root.get(), "");
}