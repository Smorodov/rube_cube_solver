/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 */

#include <min2phase/min2phase.h>
#include "http.h"

namespace min2phase {

    // Запускает сервер.
    bool server(uint16_t port, uint16_t mReq){
        return http::init(port, mReq);
    }

    // Останавливает сервер.
    bool stop(){
        return http::stop();
    }

    // Выполняет удалённый поиск решения.
    std::string webSearch(const std::string& ip, int32_t port,
                          const std::string &facelets, int8_t maxDepth,
                          int32_t probeMax, int32_t probeMin,
                          int8_t verbose, uint8_t* usedMoves,
                          std::string *time){

        return http::webSolver(ip, port, facelets, maxDepth, probeMax, probeMin, verbose, usedMoves, time);
    }
}
