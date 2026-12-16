# Лабораторная работа №4: многопоточность

Три задания на C++ и Go: общее задание о гонке символов, задание 2,
вариант 21 (квартиры), и задание 3, вариант 2 (обедающие философы).
Каждая программа содержит меню выбора задания.

## Структура

- `cpp/main.cpp` — меню; `cpp/tasks.h` — объявления заданий.
- `cpp/race.cpp` — гонка и способы синхронизации.
- `cpp/apartments.cpp` — последовательная и параллельная обработка квартир.
- `cpp/philosophers.cpp`, `go/philosophers.go` — задача обедающих философов.
- `go/main.go`, `go/race.go`, `go/apartments.go` — соответствующие модули Go.
- `Makefile` — сборка и запуск программ.
- `examples` — готовые входные данные для трёх заданий.

## Запуск

Из этой папки в терминале Linux:

```sh
make            # собрать обе программы в корневую папку проекта
make run-cpp    # запустить версию C++
make run-go     # запустить версию Go
```

Для отдельной сборки доступны `make cpp` и `make go`. Команда `make clean`
удаляет собранные программы. Необходимы make, g++ и Go.

Примеры (из корневой папки проекта после `make`):

```sh
./lab4_cpp < examples/race.txt
./lab4_cpp < examples/apartments.txt
./lab4_cpp < examples/philosophers.txt
./lab4_go < examples/race.txt
./lab4_go < examples/apartments.txt
./lab4_go < examples/philosophers.txt
```

в и состояния компьютера.
