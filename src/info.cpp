/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 */

#include <min2phase/min2phase.h>
#include "info.h"

namespace min2phase { namespace info {

    /**
     * Initialize binomial coefficient.
     *
     * @return : таблица предварительно вычисленных биномиальных коэффициентов.
     */
    void initCnk(InfoTables& tables) {
        uint8_t i, j;

        for (i = 0; i < PRECOMPUTED_CNK; i++) {
            tables.Cnk[i][0] = tables.Cnk[i][i] = 1;

            for (j = 1; j < i; j++)
                tables.Cnk[i][j] = tables.Cnk[i? i-1 : 0][j - 1] + tables.Cnk[i? i-1 : 0][j];
        }
    }

    void initStd2ud(InfoTables& tables) {
        for (int8_t i = 0; i < N_MOVES; i++)
            tables.std2ud[ud2std[i]] = i;

    }

    void initCkmv2bit(InfoTables& tables) {
        uint8_t i, j, ix, jx;

        for (i = 0; i < N_MOVES2; i++) {
            ix = ud2std[i] / 3;
            tables.ckmv2bit[i] = 0;

            for (j = 0; j < N_MOVES2; j++) {
                jx = ud2std[j] / 3;
                tables.ckmv2bit[i] |= ((ix == jx) || ((ix % 3 == jx % 3) && (ix >= jx)) ? 1 : 0) << j;
            }
        }

        tables.ckmv2bit[N_MOVES2] = 0;
    }

    void init(InfoTables& tables){
        MIN2PHASE_OUTPUT("Info initialization.");
        initCnk(tables);
        initStd2ud(tables);
        initCkmv2bit(tables);
    }

} }