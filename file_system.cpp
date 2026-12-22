#include "file_system.h"

#include <algorithm>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {

// проверка имени элемента (для исключения имен с . .. /)
bool isValidName(const std::string& name) {
    return !name.empty()
        && name != "."
        && name != ".."
        && name.find('/') == std::string::npos;
}

std::string formatTime(const std::chrono::system_clock::time_point& timePoint) { // форматирование времени в строку
    const std::time_t time = std::chrono::system_clock::to_time_t(timePoint);
    std::tm* localTime = std::localtime(&time);

    if (localTime == nullptr) {
        return "не удалось определить";
    }

    std::ostringstream result;
    result << std::put_time(localTime, "%d.%m.%Y %H:%M:%S");
    return result.str();
}

} 

// методы Node

Node::Node(const std::string& name, Directory* parent)
    : name(name),
      parent(parent),
      createdAt(std::chrono::system_clock::now()),
      modifiedAt(createdAt) {} // конструктор класса, принимает имя объекта и указатель на родителя

void Node::updateModifiedTime() { //обновление времени изменения файла на текущее
    modifiedAt = std::chrono::system_clock::now();
}

std::string Node::getPath() const { //рекурсивно запрашивает путь у родительской директории и затем добавляет свое имя
    if (parent == nullptr) {
        return "/";
    }

    const std::string parentPath = parent->getPath();

    if (parentPath == "/") {
        return parentPath + name;
    }

    return parentPath + "/" + name;
}

// методы File

File::File(const std::string& name, Directory* parent)
    : Node(name, parent), content(""), size(0) {} //конструктор - получаем имя, директорию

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

// методы Directory

Directory::Directory(const std::string& name, Directory* parent)
    : Node(name, parent) {} //конструктор

bool Directory::add(std::unique_ptr<Node> node) {
    if (!node || !isValidName(node->getName())) {
        return false;
    }

    if (find(node->getName()) != nullptr) {
        return false;
    }

    node->parent = this;
    children.push_back(std::move(node));
    updateModifiedTime();
    return true;
}

bool Directory::remove(const std::string& name) {
    auto it = std::find_if(
        children.begin(),
        children.end(),
        [&name](const std::unique_ptr<Node>& child) { //проверка совпадения имени дочернего элемента с искомым
            return child->getName() == name;
        }
    );

    if (it == children.end()) { //если элемент не найден
        return false;
    }

    // нельзя удалить непустую директорию
    if ((*it)->isDirectory()) {
        const Directory* dir = static_cast<const Directory*>(it->get());
        if (!dir->isEmpty()) {
            return false;
        }
    }

    children.erase(it);
    updateModifiedTime();
    return true;
}

Node* Directory::find(const std::string& name) const { //ищем дочерний элемент по имени
    for (const auto& child : children) {
        if (child->getName() == name) {
            return child.get();
        }
    }

    return nullptr;
}

void Directory::list() const { //вывод содержимого директории
    if (children.empty()) {
        std::cout << "(пусто)\n";
        return;
    }

    for (const auto& child : children) {
        child->printInfo();
    }
}

size_t Directory::getSize() const {
    size_t total = 0;

    for (const auto& child : children) {
        total += child->getSize();
    }

    return total;
}

void Directory::printInfo() const {
    std::cout << "d " << name << "/\n";
}

// методы File.System

FileSystem::FileSystem()
    : root(std::make_unique<Directory>("/", nullptr)),
      currentDirectory(root.get()) {}

std::vector<std::string> FileSystem::splitPath(
    const std::string& path
) const {
    std::vector<std::string> parts;
    std::stringstream stream(path);
    std::string item;

    while (std::getline(stream, item, '/')) {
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

    Node* current = (path[0] == '/')
        ? static_cast<Node*>(root.get())
        : static_cast<Node*>(currentDirectory);

    const auto parts = splitPath(path);

    for (const auto& part : parts) {
        if (part == ".") {
            continue;
        }

        if (part == "..") {
            // нельзя подняться выше корня.
            if (current->getParent() != nullptr) {
                current = current->getParent();
            }
            continue;
        }

        if (!current->isDirectory()) {
            return nullptr;
        }

        auto* directory = static_cast<Directory*>(current);
        current = directory->find(part);

        if (current == nullptr) {
            return nullptr;
        }
    }

    return current;
}

Directory* FileSystem::resolveParentForCreation(
    const std::string& path,
    std::string& outName
) const {
    if (path.empty() || path == "/") {
        return nullptr;
    }

    std::string cleanPath = path;

    // удаление завершающих слэшей.
    while (cleanPath.size() > 1 && cleanPath.back() == '/') {
        cleanPath.pop_back();
    }

    const size_t pos = cleanPath.find_last_of('/');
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

    if (!isValidName(outName)) {
        return nullptr;
    }

    Node* parentNode = resolvePath(parentPath);

    if (parentNode == nullptr || !parentNode->isDirectory()) {
        return nullptr;
    }

    return static_cast<Directory*>(parentNode);
}

void FileSystem::mkdir(const std::string& path) {
    std::string name;
    Directory* parent = resolveParentForCreation(path, name);

    if (parent == nullptr) {
        std::cerr << "Ошибка: неверный путь или родительская директория не найдена.\n";
        return;
    }

    if (!parent->add(std::make_unique<Directory>(name, parent))) {
        std::cerr << "Ошибка: объект '" << name
                  << "' уже существует или имя недопустимо.\n";
    }
}

void FileSystem::touch(const std::string& path) {
    std::string name;
    Directory* parent = resolveParentForCreation(path, name);

    if (parent == nullptr) {
        std::cerr << "Ошибка: неверный путь или родительская директория не найдена.\n";
        return;
    }

    if (!parent->add(std::make_unique<File>(name, parent))) {
        std::cerr << "Ошибка: объект '" << name
                  << "' уже существует или имя недопустимо.\n";
    }
}

void FileSystem::cd(const std::string& path) {
    Node* target = resolvePath(path);

    if (target == nullptr || !target->isDirectory()) {
        std::cerr << "Ошибка: директория '" << path << "' не найдена.\n";
        return;
    }

    currentDirectory = static_cast<Directory*>(target);
}

void FileSystem::ls(const std::string& path) const {
    Node* target = path.empty()
        ? static_cast<Node*>(currentDirectory)
        : resolvePath(path);

    if (target == nullptr) {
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

    if (target == nullptr) {
        std::cerr << "Ошибка: путь '" << path << "' не найден.\n";
        return;
    }

    // нельзя удалить текущую директорию или её родителя.

    if (target->isDirectory()) {
        auto* targetDirectory = static_cast<Directory*>(target);
        Directory* current = currentDirectory;

        while (current != nullptr) {
            if (current == targetDirectory) {
                std::cerr << "Ошибка: нельзя удалить текущую директорию "
                             "или её родителя.\n";
                return;
            }

            current = current->getParent();
        }
    }

    Directory* parent = target->getParent();

    if (parent == nullptr || !parent->remove(target->getName())) {
        std::cerr << "Ошибка при удалении. Возможно, директория не пуста.\n";
    }
}

void FileSystem::cat(const std::string& path) const {
    Node* target = resolvePath(path);

    if (target == nullptr || target->isDirectory()) {
        std::cerr << "Ошибка: файл '" << path << "' не найден.\n";
        return;
    }

    const auto* file = static_cast<const File*>(target);
    std::cout << file->read() << "\n";
}

void FileSystem::write(const std::string& path, const std::string& content) {
    Node* target = resolvePath(path);

    if (target == nullptr || target->isDirectory()) {
        std::cerr << "Ошибка: файл '" << path << "' не найден.\n";
        return;
    }

    auto* file = static_cast<File*>(target);
    file->write(content);
}

void FileSystem::pwd() const {
    std::cout << currentDirectory->getPath() << "\n";
}

void FileSystem::printTree(
    const Directory* dir,
    const std::string& prefix
) const {
    // корень уже содержит слэш.
    if (dir == root.get()) {
        std::cout << prefix << "/\n";
    } else {
        std::cout << prefix << dir->getName() << "/\n";
    }

    for (const auto& child : dir->getChildren()) {
        if (child->isDirectory()) {
            printTree(
                static_cast<const Directory*>(child.get()),
                prefix + "  "
            );
        } else {
            std::cout << prefix << "  " << child->getName() << "\n";
        }
    }
}

void FileSystem::tree() const {
    printTree(root.get(), "");
}

void FileSystem::stat(const std::string& path) const {
    Node* target = resolvePath(path);

    if (target == nullptr) {
        std::cerr << "Ошибка: объект '" << path << "' не найден.\n";
        return;
    }

    std::cout << "Имя: " << target->getName() << "\n";
    std::cout << "Тип: "
              << (target->isDirectory() ? "директория" : "файл") << "\n";
    std::cout << "Путь: " << target->getPath() << "\n";
    std::cout << "Размер: " << target->getSize() << " байт\n";
    std::cout << "Создан: " << formatTime(target->getCreatedAt()) << "\n";
    std::cout << "Изменён: " << formatTime(target->getModifiedAt()) << "\n";
}
