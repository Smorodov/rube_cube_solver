/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 *
 * Файл объявляет основные функции HTTP-сервера удалённого решателя.
 */

#ifndef MIN2PHASE_HTTP_H
#define MIN2PHASE_HTTP_H

#include <cstdint>
#include <string>

namespace min2phase{ namespace http{

    /**
     * Удалённый решатель: подключается к серверу и
     * запрашивает решение состояния кубика.
     *
     * @see: документация локального решателя.
     *
     * @param ip        : IP-адрес сервера.
     * @param port      : порт сервера.
     * @param facelet   : строка цветов граней в установленном порядке.
     * @param maxDepth  : максимальная глубина решения.
     * @param probeMax  : максимальное число кандидатов второй фазы.
     * @param probeMin  : минимальный порог кандидатов второй фазы.
     * @param verbose   : флаги форматирования результата.
     * @param usedMoves : указатель для записи числа ходов.
     * @param time      : указатель на строку для записи времени поиска.
     * @return          : строка ходов решения.
     */
    std::string webSolver(const std::string& ip, int32_t port,
                          const std::string &facelets, int8_t maxDepth,
                          int32_t probeMax, int32_t probeMin,
                          int8_t verbose, uint8_t* usedMoves,
                          std::string *time);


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
    extern bool init(uint16_t port, uint16_t mReq);

    /**
     * Останавливает сервер решателя и снимает обработчик SIGCHLD.
     *
     * @return          : true при успешном выполнении, иначе false.
     */
    extern bool stop();

}   }

#endif //MIN2PHASE_HTTP_H
