# Покрытие тестами

Все тесты написаны с использованием GTest.

---

## BinaryFileTape — 1 тест

- `CreateWriteReadAndRewindTape` — проверяет запись, чтение, повторное открытие и перемотку бинарной ленты

---

## TextFileTape — 1 тест

- `ReadsValues` — читает числа разной длины

---

## Sort — 1 тест

- `SortsInput` — проверяет внешнюю сортировку на нескольких чанках и проходах слияния

---

## SortConfig — 1 тест

- `StoresUnsignedLimits` — читает большие значения `max_files` и `max_ram` из конфига

---

## Main / интеграционные тесты — 3 теста

- `ReturnsErrorWhenStartedWithoutArguments` — запуск без аргументов завершается с кодом `1`
- `SortsBinaryInputFile` — проверяет полный сценарий сортировки бинарной ленты
- `SortsTextInputFile` — проверяет полный сценарий сортировки текстовой ленты
