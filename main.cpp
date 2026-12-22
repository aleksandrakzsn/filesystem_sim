#include "file_system.h"

#include <iostream>
#include <sstream>
#include <string>

void printHelp() {
    std::cout
        << "Доступные команды:\n"
        << "  ls [путь]             - список файлов и папок\n"
        << "  cd <путь>             - перейти в директорию\n"
        << "  pwd                   - показать текущий путь\n"
        << "  mkdir <путь>          - создать директорию\n"
        << "  touch <путь>          - создать файл\n"
        << "  rm <путь>             - удалить файл или пустую директорию\n"
        << "  cat <файл>            - вывести содержимое файла\n"
        << "  write <файл> <текст>  - записать текст в файл\n"
        << "  stat <путь>           - подробная информация об объекте\n"
        << "  tree                  - показать всё дерево\n"
        << "  help                  - справка\n"
        << "  exit                  - выход\n";
}

int main() {
    FileSystem fs;
    std::string line;

    std::cout << "=== Симулятор файловой системы ===\n";
    printHelp();

    while (true) {
        std::cout << "\n> ";

        if (!std::getline(std::cin, line)) {
            break;
        }

        if (line.empty()) {
            continue;
        }

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "exit" || cmd == "quit") {
            break;
        } else if (cmd == "help") {
            printHelp();
        } else if (cmd == "pwd") {
            fs.pwd();
        } else if (cmd == "ls") {
            std::string path;
            iss >> path;
            fs.ls(path);
        } else if (cmd == "cd" || cmd == "mkdir" || cmd == "touch"
                   || cmd == "rm" || cmd == "cat" || cmd == "stat") {
            std::string path;

            if (!(iss >> path)) {
                std::cout << "Ошибка: укажите путь. Введите 'help' для справки.\n";
                continue;
            }

            if (cmd == "cd") {
                fs.cd(path);
            } else if (cmd == "mkdir") {
                fs.mkdir(path);
            } else if (cmd == "touch") {
                fs.touch(path);
            } else if (cmd == "rm") {
                fs.rm(path);
            } else if (cmd == "cat") {
                fs.cat(path);
            } else if (cmd == "stat") {
                fs.stat(path);
            }
        } else if (cmd == "write") {
            std::string path;

            if (!(iss >> path)) {
                std::cout << "Ошибка: укажите имя файла и текст.\n";
                continue;
            }

            std::string content;
            std::getline(iss, content);

            // удаление пробела-разделителя.
            if (!content.empty() && content.front() == ' ') {
                content.erase(0, 1);
            }

            fs.write(path, content);
        } else if (cmd == "tree") {
            fs.tree();
        } else {
            std::cout << "Неизвестная команда. Введите 'help'.\n";
        }
    }

    std::cout << "Выход из симулятора.\n";
    return 0;
}
