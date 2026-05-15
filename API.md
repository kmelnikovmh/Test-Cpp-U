# Описание API и классов
Все классы находятся в namespace `tape_sort`.

---

# Конфигурация

## SortConfig (`sort_config.hpp`)
Хранит настройки задержек и лимитов сортировки.
- `SortConfig(int readDelay, int writeDelay, int moveDelay, int rewindDelay, std::uint64_t maxFiles, std::uint64_t maxRam)` — создать конфигурацию
- `static SortConfig from_file(const std::string& path)` — загрузить конфиг из файла
- `int read_delay() const` — задержка чтения
- `int write_delay() const` — задержка записи
- `int move_delay() const` — задержка перехода к следующему элементу
- `int rewind_delay() const` — задержка перемотки
- `std::uint64_t max_files() const` — максимум временных лент
- `std::uint64_t max_ram() const` — лимит памяти под сортировку

---

# Ленты

## ITape (`tape.hpp`)
Абстрактная лента. Хранит:
- текущую позицию головки
- состояние `EOF`
- задержки операций

Методы:
- `virtual std::uint64_t size() const = 0` — размер ленты
- `virtual bool is_eof() const` — достигнут ли конец
- `virtual int read()` — прочитать текущее значение
- `virtual void write(int value)` — записать значение
- `virtual bool next_pos()` — перейти к следующему элементу
- `virtual void rewind()` — перемотать ленту в начало
- `const SortConfig& config() const` — получить конфиг

Низкоуровневые операции реализуются через:
- `read_impl()`
- `write_impl(int)`
- `next_impl()`
- `rewind_impl()`

## BaseFileTape (`tape.hpp`)
Базовый класс file-backed лент. Отвечает за:
- хранение пути к файлу
- безопасную замену и удаление файла

Методы:
- `const std::string& file_path() const`
- `void close_for_removal()`
- `void close_for_replace()`
- `void finish_replace(std::uint64_t newSize)`


## BinaryFileTape (`binary_file_tape.hpp`)
Реализация бинарной ленты. Особенности:
- файл хранит подряд записанные `int`
- позиция вычисляется как `position() * sizeof(int)`

Методы:
- `BinaryFileTape(...)`
- `std::uint64_t size() const override`


## TextFileTape (`text_file_tape.hpp`)
Реализация текстовой ленты. Особенности:
- числа разделены пробелами
- хранится смещение текущего токена

Методы:
- `TextFileTape(...)`
- `std::uint64_t size() const override`

---

# Менеджеры лент
## ITapeManager (`tape.hpp`)
Абстрактный менеджер лент. Отвечает за:
- создание лент
- открытие файлов
- создание временных лент
- замену и удаление файлов

Методы:
- `create_tape(...)`
- `open_tape(...)`
- `tape_size(...)`
- `create_temp_tape(...)`
- `make_temp_tape(...)`
- `is_same_tape(...)`
- `reopen_tape(...)`
- `replace_tape(...)`
- `remove_tape(...)`
- `reset()`

## BaseFileTapeManager (`tape.hpp`)
Базовый менеджер file-backed лент. Особенности:
- хранит временную директорию
- создаёт имена вида `tape_<n>.temp`

## BinaryTapeManager (`binary_file_tape.hpp`)
Менеджер бинарных лент. Особенности:
- создаёт бинарные файлы
- вычисляет размер через `file_size / sizeof(int)`

## TextTapeManager (`text_file_tape.hpp`)
Менеджер текстовых лент. Особенности:
- создаёт файлы вида `0 0 0 ...`
- считает размер по количеству чисел

---

# Сортировка
## ITapeSorter (`sort.hpp`)
Интерфейс сортировщика. Методы:
- `virtual void sort(ITape& input, ITape& output) = 0`

## ExternalTapeSorter (`sort.hpp`)
Реализация внешней сортировки с ограничением памяти. Алгоритм:
- разбивает вход на чанки
- сортирует их в памяти
- сохраняет как временные ленты
- периодически сливает их
- записывает результат в `output`

Методы:
- `ExternalTapeSorter(...)`
- `void sort(...) override`
- `sort_chunk(...)`
- `merge_into(...)`

---

# Исключения (`tape.hpp`, `sort.hpp`)
- `TapeError` — базовая ошибка ленты
- `FileError` — ошибка работы с файлом
- `FormatError` — неверный формат данных или конфига
- `SortError` — базовая ошибка сортировки
- `ConfigError` — ошибка конфигурации
