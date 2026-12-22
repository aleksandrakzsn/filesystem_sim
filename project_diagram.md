# Схема проекта «Симулятор файловой системы»

```mermaid
classDiagram
    class Node {
        <<abstract>>
        #string name
        #Directory* parent
        #time_point createdAt
        #time_point modifiedAt
        +getName()
        +getParent()
        +getPath()
        +isDirectory()* bool
        +getSize()* size_t
        +printInfo()* void
    }

    class File {
        -string content
        -size_t size
        +read() string
        +write(content) void
        +getSize() size_t
        +isDirectory() bool
        +printInfo() void
    }

    class Directory {
        -vector~unique_ptr~Node~~ children
        +add(node) bool
        +remove(name) bool
        +find(name) Node*
        +list() void
        +getSize() size_t
    }

    class FileSystem {
        -unique_ptr~Directory~ root
        -Directory* currentDirectory
        +mkdir(path) void
        +touch(path) void
        +cd(path) void
        +ls(path) void
        +rm(path) void
        +cat(path) void
        +write(path, content) void
        +pwd() void
        +tree() void
        +stat(path) void
    }

    Node <|-- File
    Node <|-- Directory
    Directory "1" o-- "0..*" Node : owns children
    FileSystem "1" *-- "1" Directory : owns root
    FileSystem ..> Directory : manages
    FileSystem ..> File : creates and accesses
```

## Поток выполнения программы

```mermaid
flowchart TD
    A["Запуск main.cpp"] --> B["Создание FileSystem"]
    B --> C["Создание корневой директории /"]
    C --> D["Ожидание команды пользователя"]
    D --> E{"Какая команда?"}
    E -->|mkdir / touch| F["Определение родительской папки"]
    F --> G["Создание объекта и добавление в Directory"]
    E -->|cd / ls / rm| H["Поиск объекта по пути"]
    H --> I["Проверка и выполнение операции"]
    E -->|cat / write / stat| J["Поиск файла или объекта"]
    J --> K["Чтение, запись или вывод информации"]
    E -->|pwd / tree| L["Вывод пути или дерева"]
    E -->|help| M["Вывод справки"]
    I --> D
    G --> D
    K --> D
    L --> D
    M --> D
    E -->|exit| N["Завершение программы"]
```

## Кратко о связях

- `File` и `Directory` наследуются от абстрактного `Node`.
- `Directory` владеет дочерними объектами через `unique_ptr<Node>`.
- `FileSystem` владеет корневой директорией.
- `currentDirectory` — обычный указатель на текущую папку, он не владеет объектом.
- `main.cpp` получает команды пользователя и вызывает методы `FileSystem`.
