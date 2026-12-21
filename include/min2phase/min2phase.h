/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 *
 * Публичный интерфейс библиотеки для решения кубика Рубика 3×3×3.
 * Параметры поиска позволяют ограничить длину решения и число проверяемых
 * кандидатов, а также выбрать формат результата. Строка результата содержит
 * последовательность ходов; при необходимости в неё добавляется разделитель
 * фаз, обратная последовательность и число ходов.
 * Реализован двухфазный алгоритм Кочембы (http://kociemba.org/).
 * В основе реализации лежит порт алгоритма min2phase на Java:
 * https://github.com/cs0x7f/min2phase/.
 */

#ifndef MIN2PHASE
#define MIN2PHASE 1

#include <cstdint>
#include <string>
#include <memory>

/**
 * Уровень диагностического вывода решателя.
 * 0 — общие сообщения.
 * 1 — подробная диагностика.
 *
 * Не изменяйте значение, если не отлаживаете решатель.
 */
//#define MIN2PHASE_DEBUG 0

#ifdef MIN2PHASE_DEBUG
#include <iostream>
/// Реальный обработчик диагностических сообщений.
#define MIN2PHASE_OUTPUT(x) std::cout << x << std::endl;
#else
/// Пустой обработчик диагностических сообщений.
#define MIN2PHASE_OUTPUT(x)
#endif

namespace min2phase{

    /**
     * Независимый экземпляр решателя. Таблицы строятся при первом обращении,
     * после чего публикуются как неизменяемый снимок, совместно используемый поисками.
     * Каждый вызов solve() владеет собственным состоянием Search и может выполняться
     * параллельно с другими вызовами, в том числе других экземпляров Solver.
     * Параллельные const-операции над одним действующим экземпляром поддерживаются.
     * Перемещение или уничтожение требует исключительного владения: в это время
     * другие потоки не должны вызывать методы объекта. Перемещённый объект
     * можно только уничтожить или присвоить ему новый экземпляр Solver.
     */
    class Solver {
    public:
        Solver();
        ~Solver();

        Solver(const Solver&) = delete;
        Solver& operator=(const Solver&) = delete;
        Solver(Solver&&) noexcept;
        Solver& operator=(Solver&&) noexcept;

        /** Строит таблицы этого экземпляра и публикует их, если они ещё не готовы. */
        void init() const;

        /** Проверяет строку цветов граней, используя неизменяемый снимок таблиц экземпляра. */
        int8_t verify(const std::string& facelets) const;

        /** Преобразует последовательность ходов в строку цветов с использованием таблиц экземпляра. */
        std::string fromScramble(const std::string& scramble) const;

        /** Ищет решение, используя неизменяемый снимок таблиц экземпляра. */
        std::string solve(const std::string& facelets, int8_t maxDepth,
                          int32_t probeMax, int32_t probeMin, int8_t verbose,
                          uint8_t* usedMoves = nullptr) const;

        /**
         * Ищет решение с внутренним параллелизмом первой фазы.
         * OpenMP используется, если библиотека была собрана с его поддержкой;
         * иначе выполняется обычный последовательный поиск.
         * threads <= 0 означает число потоков по умолчанию среды OpenMP.
         * Фактическое число потоков ограничивается числом доступных URF-задач (не более шести).
         * Оптимальный режим (OPTIMAL_SOLUTION) остаётся последовательным.
         */
        std::string solveParallel(const std::string& facelets, int8_t maxDepth,
                                  int32_t probeMax, int32_t probeMin, int8_t verbose,
                                  int32_t threads = 0, uint8_t* usedMoves = nullptr) const;

        /** Сохраняет таблицы координат экземпляра или транзакционно загружает их. */
        bool writeFile(const std::string& name) const;
        bool loadFile(const std::string& name) const;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;
    };

    /**
     * Добавляет разделитель между ходами первой и второй фаз.
     * 
     */
    const int8_t USE_SEPARATOR = 0x1;

    /**
     * Формирует обратную последовательность: скрембл, который переводит
     * решённый кубик в заданное состояние, а не решение заданного состояния.
     */
    const int8_t INVERSE_SOLUTION = 0x2;

    /**
     * Добавляет в конец строки количество использованных ходов.
     * 
     */
    const int8_t APPEND_LENGTH = 0x4;

    /**
     *  Определяет, требуется ли искать оптимальное по длине решение.
     */
    const int8_t OPTIMAL_SOLUTION = 0x8;

    /**
     * Запускает HTTP-сервер решателя.
     *
     * @warning: функция устанавливает обработчик SIGCHLD для завершения дочерних процессов.
     *           Не устанавливайте другой обработчик SIGCHLD параллельно.
     *
     * @param port      : порт сервера.
     * @param mReq      : необязательное максимальное число запросов.
     * @return          : true при успешном выполнении, иначе false.
     */
    bool server(uint16_t port, uint16_t mReq = 10000);

    /**
     * Останавливает сервер решателя и снимает обработчик SIGCHLD.
     *
     * @return          : true при успешном выполнении, иначе false.
     */
    bool stop();

    /**
     * Удалённый решатель: подключается к серверу и
     * запрашивает решение состояния кубика.
     *
     * @see: документация локального решателя.
     *
     * @param ip        : IP-адрес сервера.
     * @param port      : порт сервера.
     * @param facelet   : строка цветов граней в указанном выше порядке.
     * @param maxDepth  : максимальная глубина решения (обычно от 20 до 31).
     * @param probeMax  : максимальное число проверяемых кандидатов второй фазы.
     * @param probeMin  : порог числа кандидатов перед ранним завершением.
     * @param verbose   : флаги формата выходной строки.
     * @param usedMoves : указатель для записи числа ходов.
     * @param time      : указатель на строку для записи времени поиска.
     * @return          : строка ходов, необходимая для решения кубика.
     */
    std::string webSearch(const std::string& ip, int32_t port,
                          const std::string &facelets, int8_t maxDepth,
                          int32_t probeMax, int32_t probeMin,
                          int8_t verbose, uint8_t* usedMoves = nullptr,
                          std::string *time = nullptr);
}

#endif //MIN2PHASE