# Лабораторная работа №3 — ООП и тестирование

Многофайловый проект на C++17 и Go. В обеих реализациях есть массив, односвязный и двусвязный списки, очередь, стек, хеш-таблица и полное бинарное дерево. Код ЛР2 находится в `CPP/structures/`, `GO/structures/` и `GO/lab2_tasks/`.

## Сборка и запуск

Нужны GCC с `gcov` той же версии, Go 1.22+, Make, GoogleTest, Boost.Test, Catch2, LCOV 2.x и Cppcheck. Пример установки на Debian 13 или Ubuntu 24.04:

```bash
sudo apt update
sudo apt install build-essential pkg-config libgtest-dev libboost-test-dev catch2 lcov cppcheck
```

При первом запуске Go скачает Testify и его зависимости по `GO/go.sum`. Сборка, тесты и генерация HTML выполняются без запуска Python.

```bash
make test       # GoogleTest, Boost.Test, Catch2, testing и Testify
make coverage   # HTML-отчёты, проверка порога 85% на каждом языке
make benchmark  # замеры времени и статистика выделения памяти в Go
make lint       # Cppcheck и go vet
```

Команды принимают отдельные цели, например `make coverage-go` и `make benchmark-cpp`. Сборка C++ сохраняется в `build/`. `make clean` удаляет результаты сборки и локальные отчёты.

## Отчёты и сериализация

- [Покрытие C++](reports/cpp/index.html) содержит таблицу строк, функций и ветвей. При расчёте порога учитываются исполняемые строки структур и кода хранения.
- [Покрытие Go](reports/go/index.html) содержит общий итог и таблицу инструкций по файлам. Имена файлов открывают исходники с подсветкой в `reports/go/source.html`. Для работы ссылок оба HTML-файла должны лежать рядом.
- C++ сохраняет структуры в бинарный контейнер `LR3B` через `saveBinary` и `loadBinary`. В Go `MarshalTextSnapshot` и `UnmarshalTextSnapshot` сохраняют снимок структуры в JSON.
- Хеш-таблицу с записью операций нужно создавать через адаптер ЛР3. Для C++ это `PersistentHashTable` из `CPP/storage/`, для Go — `storage.NewHashTable`. Снимок восстанавливает данные обоих методов хеширования, добавленные через адаптер.

[Отчёт по ЛР3](docs/report.md) содержит UML, описание форматов, результаты проверки и источники.
