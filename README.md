# Симулятор файловой системы на C++

Учебный проект по ООП. Файлы и папки существуют в оперативной памяти и не изменяют настоящую файловую систему компьютера.

## Возможности

- создание файлов и директорий;
- удаление файлов и пустых директорий;
- переход между директориями;
- просмотр содержимого (`ls`);
- чтение и запись текстовых файлов (`cat`, `write`);
- просмотр текущего пути (`pwd`);
- вывод дерева (`tree`);
- подробная информация об объекте (`stat`);
- абсолютные и относительные пути;
- автоматические тесты Google Test.

## Структура классов

На схеме показаны основные классы проекта, их поля, методы и связи.

![Схема классов проекта](class_diagram.png)

## Файлы проекта

- `file_system.h` — объявления классов;
- `file_system.cpp` — реализация классов;
- `main.cpp` — консольный интерфейс;
- `main_test.cpp` — точка входа тестовой программы;
- `test_file.cpp` — тесты класса File;
- `test_directory.cpp` — тесты класса Directory;
- `test_filesystem.cpp` — тесты класса FileSystem;
- `project_diagram.md` — диаграммы классов и выполнения программы.

## Сборка основной программы

Из папки проекта:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp file_system.cpp -o file_system
```

Запуск:

```bash
./file_system
```

В Windows (MinGW) запуск обычно выполняется командой:

```bash
file_system.exe
```

## Сборка тестов

Необходимо установить Google Test. Если библиотека доступна в системе:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic \
    main_test.cpp test_file.cpp test_directory.cpp test_filesystem.cpp \
    file_system.cpp -lgtest -pthread -o file_system_tests
```

Запуск:

```bash
./file_system_tests
```

Способ подключения Google Test зависит от операционной системы и среды разработки. В Visual Studio или CLion библиотеку можно подключить через CMake.

## Примеры команд

```text
mkdir documents
touch documents/report.txt
write documents/report.txt Текст курсовой работы
ls documents
cat documents/report.txt
stat documents/report.txt
cd documents
pwd
cd ..
tree
rm documents/report.txt
rm documents
exit
```

У команды `write` всё, что идёт после имени файла, считается содержимым. Пути и имена с пробелами в этой простой версии не поддерживаются.
