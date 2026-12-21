# min2phase C++

`min2phaseCXX` — библиотека для проверки состояния и поиска решения кубика Рубика 3×3×3 на основе двухфазного алгоритма Кочембы. Проект является C++-реализацией, основанной на исходных проектах, перечисленных в авторских уведомлениях и лицензиях.

## Содержание

- [Обзор алгоритма](Algorithm.md) — краткая точка входа.
- [Математика и двухфазный поиск](docs/ALGORITHM_RU.md).
- [Координаты и симметрии](docs/COORDINATES_RU.md).
- [Таблицы отсечения](docs/PRUNING_TABLES_RU.md).
- [Архитектура](docs/ARCHITECTURE.md) — устройство текущей реализации.
- [Итоговый статус и известные ограничения](docs/REFACTORING_STATUS.md).
- [Финальный аудит контрольной точки Stage 9H](docs/FINAL_AUDIT_RU.md).
- [Формат кэша таблиц](docs/CACHE_FORMAT_RU.md).
- [Руководство разработчика](docs/DEVELOPMENT_RU.md).
- [Перевод и пояснения комментариев в коде](docs/STAGE7D_CODE_COMMENTS_RU.md).
- [Результаты измерений](Benchmarks.md).

## Быстрый старт

Для решения кубика создайте экземпляр `min2phase::Solver` и вызовите `solve()`:

```cpp
#include <iostream>
#include <min2phase/min2phase.h>

int main() {
    min2phase::Solver solver;

    const std::string facelets =
        "UUUUUUUUURRRRRRRRRFFFFFFFFFDDDDDDDDDLLLLLLLLLBBBBBBBBB";

    const std::string solution = solver.solve(
        facelets,
        21,                         // максимальная глубина решения
        1000000,                    // верхний предел перебора кандидатов
        0,                          // нижний порог probe
        min2phase::USE_SEPARATOR,   // формат результата
        nullptr);

    std::cout << solution << '\n';
}
```

Первый вызов операции, которой нужны таблицы, лениво строит их. Если таблицы уже сохранены в файл, их можно загрузить:

```cpp
min2phase::Solver solver;
if (!solver.loadFile("tables.m2pc")) {
    solver.init();
    if (!solver.writeFile("tables.m2pc")) {
        // Обработайте ошибку записи.
    }
}
```

Файл кэша использует версионированный переносимый формат `M2PCACHE` версии 1. Старый формат, представлявший собой непосредственную запись C++-структур, не поддерживается. Подробнее — в [описании формата кэша](docs/CACHE_FORMAT_RU.md).

## Публичный интерфейс

Основной интерфейс — экземпляр `min2phase::Solver` из `include/min2phase/min2phase.h`:

- `init()` — построить таблицы, если они ещё не готовы;
- `verify(facelets)` — проверить корректность состояния;
- `fromScramble(scramble)` — получить facelet-представление после последовательности ходов;
- `solve(...)` — найти решение последовательно;
- `solveParallel(...)` — искать решение одного куба с внутренним OpenMP-параллелизмом, если библиотека собрана с OpenMP;
- `writeFile(name)` и `loadFile(name)` — сохранить или загрузить таблицы.

Каждый `Solver` владеет собственным состоянием таблиц. Параллельные const-вызовы на одном живом экземпляре поддерживаются. Перемещать или уничтожать экземпляр можно только при отсутствии одновременных вызовов его методов. После перемещения объект-источник допускает только уничтожение или присваивание нового значения `Solver`.

Вспомогательные функции находятся в `min2phase::tools` и объявлены в `include/min2phase/tools.h`. HTTP-интерфейс — отдельная дополнительная часть проекта; он не является обязательной зависимостью математического ядра.

## Сборка

Требуются CMake 3.13 или новее и компилятор с поддержкой C++14.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Основные цели:

- `min2phase` — библиотека;
- `example` — пример использования;
- `benchmark` — измерение поиска и инициализации;
- `cache-benchmark` — измерение чтения и записи кэша;
- `profile` — диагностический профиль построения таблиц и поиска;
- `tests` — тесты;
- `single-solve-parallel-benchmark` — сравнение последовательного и внутреннего параллельного поиска одного и того же куба (только при наличии OpenMP).

Для Windows также предоставлены командные файлы `build.cmd`, `test.cmd`, `benchmark.cmd`, `cache-benchmark.cmd`, `profile.cmd`, `parallel-benchmark.cmd`, `parallel-benchmark-suite.cmd` и `single-solve-benchmark.cmd`. Benchmark-команды OpenMP требуют компилятор с поддержкой OpenMP. Все командные файлы записывают журналы в каталог, из которого были запущены. `parallel-benchmark-suite.cmd 2048 3` измеряет пропускную способность независимых запросов; `single-solve-benchmark.cmd` сравнивает последовательный и внутренний параллельный поиск одного куба на 1, 2, 4 и 6 потоках.

## Внутренний параллельный поиск

Для параллельного решения одного состояния используйте `solveParallel(...)`. Число потоков передаётся отдельным аргументом; `0` использует настройку OpenMP по умолчанию, фактическое число ограничивается доступными URF-задачами (не более шести). Без OpenMP метод автоматически выполняет обычный последовательный поиск. Сейчас распараллеливаются независимые URF-представления (до шести задач); DFS внутри одного представления пока последовательный. Проверки остановки и лучшей глубины в горячем цикле lock-free; запрос одного потока использует обычный последовательный путь. Оптимальный режим `OPTIMAL_SOLUTION` также остаётся последовательным. Подробности: [Stage 9G](docs/STAGE9G_OPENMP_INTERNAL_PARALLEL_SEARCH_RU.md) и [Stage 9H](docs/STAGE9H_OPENMP_HOT_PATH_RU.md).

Для сравнения на одном и том же кубе (скрипт Windows запускает 1, 2, 4 и 6 потоков):

```bash
./build/single-solve-parallel-benchmark 3 6
```

## Состояние версии

Stage 9H — текущая завершённая контрольная точка. Пользователь подтвердил Windows-тесты и benchmark на Intel Core i5-12400F с ускорением до 4,41× на шести потоках для измеренного состояния куба. В Linux повторно проверены Release, Debug и сборка без OpenMP. Дальнейшее разбиение поиска внутри URF-поддеревьев отложено: текущая реализация признана достаточной. Подробности — в [итоговом статусе](docs/REFACTORING_STATUS.md) и [финальном аудите](docs/FINAL_AUDIT_RU.md).

## Проверка

На Linux после сборки тестовый исполняемый файл можно запустить непосредственно:

```bash
./build/tests
```

На Windows используйте `test.cmd`. Успешный сценарий завершается строкой `TEST_RESULT=SUCCESS`.

## Лицензии и авторские уведомления

Ниже сохранены исходные лицензионные тексты из проекта. Они оставлены без перевода и редакторских изменений.

# License GPLv3

    Copyright (C) 2023  Shuang Chen

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.

# License MIT

    Copyright (c) 2023 Chen Shuang

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.



### Исследование производительности

- [Аудит SIMD-векторизации (Stage 8A)](docs/STAGE8A_SIMD_AUDIT_RU.md)
- [Параллельные независимые запросы (эксперимент OpenMP, не внутренний параллелизм)](docs/STAGE8B_OPENMP_QUERIES_RU.md).
- [Аудит внутреннего параллельного поиска одного куба (Stage 9A)](docs/STAGE9A_INTERNAL_PARALLEL_SEARCH_AUDIT_RU.md).
- [Контракт снимка узла первой фазы (Stage 9B)](docs/STAGE9B_PHASE1_FRONTIER_CONTRACT_RU.md).

- [Stage 9C — первый исполняемый снимок узла первой фазы](docs/STAGE9C_PHASE1_SNAPSHOT_RU.md)
- [Stage 9D — построение фронтира и проверка покрытия](docs/STAGE9D_PHASE1_FRONTIER_COVERAGE_RU.md)
- [Stage 9E — контракт общего бюджета и выбора результата](docs/STAGE9E_PROBE_BUDGET_AND_RESULT_CONTRACT_RU.md)
- [Stage 9F — общий координатор и последовательная диспетчеризация](docs/STAGE9F_COORDINATOR_AND_SEQUENTIAL_DISPATCH_RU.md)
- [Stage 9F.1 — матрица восстановления снимка фронтира](docs/STAGE9F1_FRONTIER_STATE_MATRIX_RU.md)
