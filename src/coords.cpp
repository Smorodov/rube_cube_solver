/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 */

#include <min2phase/min2phase.h>
#include <chrono>
#include "coords.h"

namespace min2phase { namespace coords {
    typedef enum : uint8_t {
        MCPP_IDX,
        PCPP_IDX,
        STP_IDX,
        SFP_IDX,
        TFP_IDX,
        FLIP_TYPE,
        TWIST_TYPE,
        EPERM_TYPE
    }CoordType;

    /**
     * Классы симметрии перестановок рёбер и углов имеют одинаковую структуру.
     * Индекс представляется парой: номер представителя класса и номер симметрии.
     * Для рёбер используется код y * 16 + k. Для углов требуется поправка
     * e2c[k], поэтому соответствующий код имеет вид y * 16 + (k XOR e2c[k]).
     * Константа ниже компактно кодирует эту таблицу поправок.
     */
    static const int32_t SYM_E2C_MAGIC = 0x00DDDD00;

    /// Временные данные, принадлежащие одной операции построения таблиц координат.
    struct CoordinateBuildContext {
        CoordinateTables& tables;
        const info::InfoTables& infoTables;
        uint16_t FlipS2R[info::N_FLIP_SYM]{};
        uint16_t TwistS2R[info::N_TWIST_SYM]{};
        uint16_t EPermS2R[info::N_PERM_SYM]{};
        uint16_t SymStateTwist[info::N_TWIST_SYM]{};
        uint16_t SymStateFlip[info::N_FLIP_SYM]{};
        uint16_t SymStatePerm[info::N_PERM_SYM]{};

        CoordinateBuildContext(CoordinateTables& destination, const info::InfoTables& info)
            : tables(destination), infoTables(info) {}
    };

    /**
     * Строит и сохраняет состояния, соответствующие 18 стандартным ходам.
     */
    void initMove(CoordinateBuildContext& context);

    /**
     * Строит элементы группы симметрий из генераторов S_F2, S_U4
     * и S_LR2.
     */
    void initSym(CoordinateBuildContext& context);

    /**
     * Инициализирует преобразование из симметричного представления в обычную
     * координату перестановки. Обычное значение восстанавливается по таблице.
     */
    void initPermSym2Raw(CoordinateBuildContext& context);

    /**
     * Инициализирует таблицы взаимного преобразования обычных координат
     * и их классов симметрии.
     *
     * @param N_RAW    : число обычных координат.
     * @param Sym2Raw  : таблица восстановления обычной координаты по симметричному классу.
     * @param Raw2Sym  : таблица отображения обычной координаты в симметричное представление.
     * @param SymState : маски симметрий, сохраняющих соответствующую координату.
     * @param coord    : тип координаты: Flip, Twist или перестановка рёбер.
     */
    void initSym2Raw(CoordinateBuildContext& context, uint16_t N_RAW, uint16_t Sym2Raw[], uint16_t Raw2Sym[], uint16_t SymState[], const CoordType& coord);

    /**
     * Строит таблицы переходов перестановок углов и рёбер,
     * ускоряющие применение ходов во время поиска.
     */
    void initPermsMove(CoordinateBuildContext& context);

    /**
     * Строит таблицу переходов для упорядоченной перестановки среднего слоя.
     */
    void initMPermMoveConj(CoordinateBuildContext& context);

    /**
     * Строит таблицу переходов для комбинации углов.
     */
    void initCombPMoveConj(CoordinateBuildContext& context);

    /**
     * Строит таблицу переходов для ориентации рёбер.
     */
    void initFlipMove(CoordinateBuildContext& context);

    /**
     * Строит таблицу переходов для ориентации углов.
     */
    void initTwistMove(CoordinateBuildContext& context);

    /**
     * Строит таблицу переходов и симметрий координаты UDSlice.
     */
    void initUDSliceMoveConj(CoordinateBuildContext& context);

    /**
     * Подготавливает и запускает построение таблиц отсечения.
     */
    void initAllPrun(CoordinateBuildContext& context, CoordinateBuildProfile* profile);

    /**
     * Строит таблицу нижних оценок для выбранной комбинации координат.
     *
     * @param PrunTable     : массив для таблицы нижних оценок.
     * @param RawMove1      : таблица переходов обычных координат второй фазы.
     * @param RawConj1      : таблица сопряжения симметриями для второй фазы.
     * @param SymMoveVect1  : переходы симметричных координат второй фазы.
     * @param RawMove2      : таблица переходов обычных координат первой фазы.
     * @param RawConj2      : таблица сопряжения симметриями для первой фазы.
     * @param SymMoveVect2  : переходы симметричных координат первой фазы.
     * @param SymState      : маски симметрий координат.
     * @param PrunFlag      : флаги режима построения таблицы.
     * @param PrunTableSize : размер таблицы отсечения.
     * @param type          : тип таблицы и соответствующая ей комбинация координат.
     */
    // Таблица строится обходом графа координат от целевого множества по слоям
    // расстояния. Все состояния, впервые обнаруженные на очередном слое,
    // получают одинаковое значение расстояния. Сжатие по симметриям уменьшает
    // число хранимых состояний, не меняя получаемую нижнюю оценку.
    void initRawSymPrun(CoordinateBuildContext& context, int32_t PrunTable[],
                        uint8_t RawMove1[][info::N_MOVES2], uint8_t RawConj1[][info::SYM], uint16_t SymMoveVect1[][info::N_MOVES2],
                        uint16_t RawMove2[][info::N_MOVES], uint16_t RawConj2[][info::SYM_CLASSES], uint16_t SymMoveVect2[][info::N_MOVES],
                        const uint16_t SymState[], int32_t PrunFlag, int32_t PrunTableSize, const CoordType& type,
                        PruningTableBuildProfile* profile);

    /**
     * Проверяет, содержит ли упакованное слово хотя бы одно нулевое значение отсечения.
     *
     * @param val : упакованное слово со значениями отсечения.
     * @return    : true, если найден нулевой элемент; иначе false.
     */
    bool hasZero(uint32_t val);

    void init(CoordinateTables& destination, const info::InfoTables& infoTables,
              CoordinateBuildProfile* profile) {
        // Построение разделено на независимые группы: базовые преобразования
        // и симметрии, таблицы ходов для перестановок, таблицы ходов для
        // ориентаций и, наконец, таблицы нижних оценок. Такой порядок важен:
        // каждая следующая группа использует данные предыдущих.

        typedef std::chrono::steady_clock Clock;
        const auto elapsedMs = [](const Clock::time_point& start) {
            return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
        };
        MIN2PHASE_OUTPUT("Coordinate table initialization.")
        CoordinateBuildContext context(destination, infoTables);
        destination.urf.setCoords(2531, 1373, 67026819, 1367);
        destination.urfInv.setCoords(2089, 1906, 322752913, 2040);

        Clock::time_point start = Clock::now();
        initMove(context);
        initSym(context);
        initPermSym2Raw(context);
        if (profile) profile->baseTablesMs = elapsedMs(start);

        start = Clock::now();
        initPermsMove(context);
        initMPermMoveConj(context);
        initCombPMoveConj(context);
        if (profile) profile->permutationMoveTablesMs = elapsedMs(start);

        start = Clock::now();
        initFlipMove(context);
        initTwistMove(context);
        initUDSliceMoveConj(context);
        if (profile) profile->orientationMoveTablesMs = elapsedMs(start);

        start = Clock::now();
        initAllPrun(context, profile);
        if (profile) profile->pruningTablesMs = elapsedMs(start);
    }

    // Сопряжение только угловой части: b = S_idx^-1 * a * S_idx.
    void cornConjugate(const CoordinateTables& tables, const CubieCube &a, int8_t idx, CubieCube &b) {
        int8_t oriA, oriB, corn, ori;
        CubieCube sinv, s;

        sinv.copy(tables.CubeSym[tables.SymMultInv[0][idx]]);
        s.copy(tables.CubeSym[idx]);

        for (corn = 0; corn < info::NUMBER_CORNER; corn++) {
            oriA = sinv.corners[a.corners[s.corners[corn] & 7] & 7] >> info::CORNE_ORI_CASES;
            oriB = a.corners[s.corners[corn] & 7] >> info::CORNE_ORI_CASES;
            ori = (oriA < info::CORNE_ORI_CASES) ? oriB : (info::CORNE_ORI_CASES - oriB) %
                                                          info::CORNE_ORI_CASES;
            b.corners[corn] = sinv.corners[a.corners[s.corners[corn] & 7] & 7] & 7 | ori << info::CORNE_ORI_CASES;
        }
    }

    // Сопряжение только рёберной части: b = S_idx^-1 * a * S_idx.
    void edgeConjugate(const CoordinateTables& tables, const CubieCube &a, int8_t idx, CubieCube &b) {
        uint8_t ed;
        CubieCube sinv, s;

        sinv.copy(tables.CubeSym[tables.SymMultInv[0][idx]]);
        s.copy(tables.CubeSym[idx]);

        for (ed = 0; ed < info::NUMBER_EDGES; ed++)
            b.edges[ed] =
                    sinv.edges[a.edges[s.edges[ed] >> 1] >> 1] ^ (a.edges[s.edges[ed] >> 1] & 1) ^ (s.edges[ed] & 1);
    }

    // Получение перестановки из симметричного представления.
    uint16_t getPermSymInv(const CoordinateTables& tables, uint16_t idx, int8_t sym, bool isCorner) {
        uint16_t idxi = tables.PermInvEdgeSym[idx];

        if (isCorner)
            idxi = ESym2CSym(idxi);

        return idxi & 0xfff0 | tables.SymMult[idxi & 0xf][sym];
    }

    // Проверяет совпадение двух наборов элементов.
    bool isSameCube(const int8_t cube1[], const int8_t cube2[], bool isEdge) {
        const int8_t len = isEdge ? info::NUMBER_EDGES : info::NUMBER_CORNER;
        int8_t i;

        for (i = 0; i < len; i++)
            if (cube1[i] != cube2[i])
                return false;

        return true;
    }

    // Упаковка индекса класса и симметрии; для углов применяется преобразование E2C.
    int32_t ESym2CSym(uint16_t idx) {
        return idx ^ (SYM_E2C_MAGIC >> ((idx & 0xf) << 1) & 3);
    }

    // В одном 32-битном слове упакованы восемь значений по 4 бита.
    // XOR безопасен здесь, поскольку при построении каждая ячейка получает
    // значение один раз из начального нулевого состояния.
    // Записывает четырёхбитное значение в таблицу отсечения.
    void setPruning(int32_t table[], int32_t index, int8_t value) {
        table[index >> 3] ^= value << ((index << 2)%(sizeof(int32_t)*8)); // index << 2 эквивалентно (index & 7) << 2: в одном слове хранятся 8 значений.
    }

    // Извлекает четырёхбитное значение из таблицы отсечения.
    int8_t getPruning(const int32_t table[], int32_t index) {
        return table[index >> 3] >> ((index << 2)%(sizeof(int32_t)*8)) & 0xf; // index << 2 эквивалентно (index & 7) << 2: в одном слове хранятся 8 значений.
    }

    bool hasZero(uint32_t val) {
        return ((val - UINT32_C(0x11111111)) & ~val & UINT32_C(0x88888888)) != 0;
    }

    // Построение преобразований для 18 стандартных ходов.
    void initMove(CoordinateBuildContext& context) {
        const int16_t cPermSon[info::N_BASIC_MOVES] = {15120, 21021, 8064, 9, 1230, 224};
        const int16_t cOriSon[info::N_BASIC_MOVES] = {0, 1494, 1236, 0, 412, 137};
        const int32_t ePermSon[info::N_BASIC_MOVES] = {119750400, 323403417, 29441808, 5880, 2949660, 328552};
        const int16_t eOriSon[info::N_BASIC_MOVES] = {0, 0, 550, 0, 0, 137};
        uint8_t i, j;

        for (i = 0; i < info::N_MOVES; i += info::N_GROUP_MOVES)
            context.tables.moveCube[i].setCoords(cPermSon[i / 3], cOriSon[i / 3], ePermSon[i / 3], eOriSon[i / 3]);

        for (i = 0; i < info::N_MOVES; i += info::N_GROUP_MOVES) {
            for (j = 0; j < info::N_GROUP_MOVES - 1; j++) {
                CubieCube::edgeMult(context.tables.moveCube[i + j], context.tables.moveCube[i], context.tables.moveCube[i + j + 1]);
                CubieCube::cornMult(context.tables.moveCube[i + j], context.tables.moveCube[i], context.tables.moveCube[i + j + 1]);
            }
        }
    }

    // Построение группы симметрий и таблиц их композиции.
    void initSym(CoordinateBuildContext& context) {
        uint16_t i;
        uint8_t j, k;

        CubieCube t, c, d, f2, u4, lr2;

        f2.setCoords(28783, 0, 259268407, 0);
        u4.setCoords(15138, 0, 119765538, 7);
        lr2.setCoords(5167, 0, 83473207, 0);

        for (i = 0; i < info::NUMBER_CORNER; i++)
            lr2.corners[i] |= info::CORNE_ORI_CASES << info::CORNE_ORI_CASES;

        for (i = 0; i < info::SYM; i++) {
            context.tables.CubeSym[i].copy(c);

            CubieCube::cornMultFull(c, u4, d);
            CubieCube::edgeMult(c, u4, d);
            t = d; d = c; c = t;

            if (i % 4 == 3) {
                CubieCube::cornMultFull(c, lr2, d);
                CubieCube::edgeMult(c, lr2, d);
                t = d; d = c; c = t;
            }

            if (i % 8 == 7) {
                CubieCube::cornMultFull(c, f2, d);
                CubieCube::edgeMult(c, f2, d);
                t = d; d = c; c = t;
            }
        }

        for (i = 0; i < info::SYM; i++) {
            for (j = 0; j < info::SYM; j++) {
                CubieCube::cornMultFull(context.tables.CubeSym[i], context.tables.CubeSym[j], c);

                for (k = 0; k < info::SYM; k++) {
                    if (isSameCube(context.tables.CubeSym[k].corners, c.corners, false)) {
                        context.tables.SymMult[i][j] = (int8_t)k;
                        context.tables.SymMultInv[k][j] = (int8_t)i;
                        break;
                    }
                }
            }
        }

        for (i = 0; i < info::N_MOVES; i++) {
            for (j = 0; j < info::SYM; j++) {
                cornConjugate(context.tables, context.tables.moveCube[i], context.tables.SymMultInv[0][j], c);

                for (k = 0; k < info::N_MOVES; k++) {
                    if (isSameCube(context.tables.moveCube[k].corners, c.corners, false)) {
                        context.tables.SymMove[j][i] = k;
                        context.tables.SymMoveUD[j][context.infoTables.std2ud[i]] = context.infoTables.std2ud[k];
                        break;
                    }
                }

                if (j % 2 == 0)
                    context.tables.Sym8Move[i << 3 | j >> 1] = context.tables.SymMove[j][i];
            }

            context.tables.moveCubeSym[i] = context.tables.moveCube[i].selfSym(context.tables);
            j = (uint8_t)i;

            for (int s = 0; s < info::FULL_SYM; s++) {
                if (context.tables.SymMove[s % info::SYM][j] < i)
                    context.tables.firstMoveSym[s] |= 1 << i;

                if (s % info::SYM == 15) {
                    j = info::urfMove[2][j];
                }
            }
        }
    }

    //Обычная координата получается по таблице преобразования и индексу симметрии.
    void initPermSym2Raw(CoordinateBuildContext& context) {
        int16_t i;
        CubieCube cc;

        initSym2Raw(context, info::N_PERM, context.EPermS2R, context.tables.EPermR2S, context.SymStatePerm, EPERM_TYPE);

        for (i = 0; i < info::N_PERM_SYM; i++) {
            cc.setEPerm(context.EPermS2R[i]);
            context.tables.Perm2CombP[i] = CubieCube::getComb(cc.edges, 0, true, context.infoTables) +
                            CubieCube::getNParity(context.EPermS2R[i], info::NUMBER_CORNER) * 70;
            cc.inv();
            context.tables.PermInvEdgeSym[i] = cc.getEPermSym(context.tables);
        }

        for (i = 0; i < info::N_MPERM; i++) {
            cc.setMPerm(i);
            cc.inv();
            context.tables.MPermInv[i] = cc.getMPerm();
        }

        initSym2Raw(context, info::N_FLIP, context.FlipS2R, context.tables.FlipR2S, context.SymStateFlip, FLIP_TYPE);

        initSym2Raw(context, info::N_TWIST, context.TwistS2R, context.tables.TwistR2S, context.SymStateTwist, TWIST_TYPE);
    }

    //Обычная координата получается по таблице преобразования и индексу симметрии..
    // Для каждой обычной координаты строится её орбита под действием группы
    // симметрий. Sym2Raw хранит представителя орбиты, Raw2Sym — обратное
    // отображение, а SymState отмечает симметрии, которые оставляют представителя
    // неизменным. Это позволяет хранить и обходить только классы эквивалентности.
    void initSym2Raw(CoordinateBuildContext& context, const uint16_t N_RAW, uint16_t Sym2Raw[], uint16_t Raw2Sym[],
                                            uint16_t SymState[], const CoordType &coord) {
        CubieCube c, d;
        const uint8_t symInc = coord == EPERM_TYPE ? 1 : 2;
        const bool isEdge = coord != TWIST_TYPE;
        uint16_t i, symIdx, idx, count;
        uint8_t j;

        idx = 0;
        count = 0;

        for (i = 0; i < N_RAW; i++)
            Raw2Sym[i] = 0;

        for (i = 0; i < N_RAW; i++) {
            if (Raw2Sym[i] != 0)
                continue;

            switch (coord) {
                case FLIP_TYPE:
                    c.setFlip(i);
                    break;
                case TWIST_TYPE:
                    c.setTwist(i);
                    break;
                case EPERM_TYPE:
                    c.setEPerm(i);
                    break;
                default:
                    break;
            }

            for (j = 0; j < info::SYM; j += symInc) {
                if (isEdge)
                    edgeConjugate(context.tables, c, j, d);
                else
                    cornConjugate(context.tables, c, j, d);

                switch (coord) {
                    case FLIP_TYPE:
                        idx = d.getFlip();
                        context.tables.FlipS2RF[count << 3 | j >> 1] = idx;
                        break;
                    case TWIST_TYPE:
                        idx = d.getTwist();
                        break;
                    case EPERM_TYPE:
                        idx = d.getEPerm();
                        break;
                    default:
                        break;
                }

                if (idx == i)
                    SymState[count] |= 1 << (j / symInc);

                symIdx = (count << 4 | j) / symInc;
                Raw2Sym[idx] = symIdx;
            }
            Sym2Raw[count++] = i;
        }
    }

    // Таблицы переходов перестановок углов и рёбер.
    void initPermsMove(CoordinateBuildContext& context) {
        uint16_t i;
        uint8_t j;
        CubieCube c, d;

        for (i = 0; i < info::N_PERM_SYM; i++) {
            c.setCPerm(context.EPermS2R[i]);
            c.setEPerm(context.EPermS2R[i]);

            for (j = 0; j < info::N_MOVES2; j++) {
                CubieCube::cornMult(c, context.tables.moveCube[info::ud2std[j]], d);
                context.tables.CPermMove[i][j] = d.getCPermSym(context.tables);

                CubieCube::edgeMult(c, context.tables.moveCube[info::ud2std[j]], d);
                context.tables.EPermMove[i][j] = d.getEPermSym(context.tables);
            }
        }
    }

    // Таблица переходов перестановки среднего слоя.
    void initMPermMoveConj(CoordinateBuildContext& context) {
        uint8_t i, j;
        CubieCube c, d;

        for (i = 0; i < info::N_MPERM; i++) {
            c.setMPerm(i);

            for (j = 0; j < info::N_MOVES2; j++) {
                CubieCube::edgeMult(c, context.tables.moveCube[info::ud2std[j]], d);
                context.tables.MPermMove[i][j] = d.getMPerm();
            }

            for (j = 0; j < info::SYM; j++) {
                edgeConjugate(context.tables, c, context.tables.SymMultInv[0][j], d);
                context.tables.MPermConj[i][j] = d.getMPerm();
            }
        }
    }

    // Таблица переходов комбинации углов.
    void initCombPMoveConj(CoordinateBuildContext& context) {
        uint8_t i, j;
        CubieCube c, d;

        for (i = 0; i < info::N_COMB; i++) {
            c.setCComb(i % 70, context.infoTables);

            for (j = 0; j < info::N_MOVES2; j++) {
                CubieCube::cornMult(c, context.tables.moveCube[info::ud2std[j]], d);
                context.tables.CCombPMove[i][j] = d.getCComb(context.infoTables) + 70 * (info::P2_PARITY_MOVE >> j & 1 ^ (i / 70));
            }

            for (j = 0; j < 16; j++) {
                cornConjugate(context.tables, c, context.tables.SymMultInv[0][j], d);
                context.tables.CCombPConj[i][j] = d.getCComb(context.infoTables) + 70 * (i / 70);
            }
        }
    }

    // Таблица переходов ориентации рёбер.
    void initFlipMove(CoordinateBuildContext& context) {
        uint16_t i;
        uint8_t j;
        CubieCube c, d;

        for (i = 0; i < info::N_FLIP_SYM; i++) {
            c.setFlip(context.FlipS2R[i]);

            for (j = 0; j < info::N_MOVES; j++) {
                CubieCube::edgeMult(c, context.tables.moveCube[j], d);
                context.tables.FlipMove[i][j] = d.getFlipSym(context.tables);
            }
        }
    }

    // Таблица переходов ориентации углов.
    void initTwistMove(CoordinateBuildContext& context) {
        uint16_t i;
        uint8_t j;
        CubieCube c, d;

        for (i = 0; i < info::N_TWIST_SYM; i++) {
            c.setTwist(context.TwistS2R[i]);

            for (j = 0; j < info::N_MOVES; j++) {
                CubieCube::cornMult(c, context.tables.moveCube[j], d);
                context.tables.TwistMove[i][j] = d.getTwistSym(context.tables);
            }
        }
    }

    //UDSLice move table
    void initUDSliceMoveConj(CoordinateBuildContext& context) {
        uint16_t i, udslice;
        uint8_t j, k;
        CubieCube c, d;

        for (i = 0; i < info::N_SLICE; i++) {
            c.setUDSlice(i, context.infoTables);

            for (j = 0; j < info::N_MOVES; j += 3) {
                CubieCube::edgeMult(c, context.tables.moveCube[j], d);
                context.tables.UDSliceMove[i][j] = d.getUDSlice(context.infoTables);
            }

            for (j = 0; j < info::SYM; j += 2) {
                edgeConjugate(context.tables, c, context.tables.SymMultInv[0][j], d);
                context.tables.UDSliceConj[i][j >> 1] = d.getUDSlice(context.infoTables);
            }
        }

        for (i = 0; i < info::N_SLICE; i++) {
            for (j = 0; j < info::N_MOVES; j += 3) {
                udslice = context.tables.UDSliceMove[i][j];

                for (k = 1; k < 3; k++) {
                    udslice = context.tables.UDSliceMove[udslice][j];
                    context.tables.UDSliceMove[i][j + k] = udslice;
                }
            }
        }
    }

    // Построение таблиц нижних оценок для поиска.
    void initAllPrun(CoordinateBuildContext& context, CoordinateBuildProfile* profile) {
        // MCPermPrun.
        initRawSymPrun(context,
                context.tables.MCPermPrun,
                context.tables.MPermMove, context.tables.MPermConj, context.tables.CPermMove,
                nullptr, nullptr, nullptr,
                context.SymStatePerm, 0x8ea34,
                info::N_MPERM * info::N_PERM_SYM / 8 + 1,
                MCPP_IDX, profile ? &profile->pruning[0] : nullptr);

        // PermCombPPrun.
        initRawSymPrun(context,
                context.tables.EPermCCombPPrun,
                context.tables.CCombPMove, context.tables.CCombPConj, context.tables.EPermMove,
                nullptr, nullptr, nullptr,
                context.SymStatePerm, 0x7d824,
                info::N_COMB * info::N_PERM_SYM / 8 + 1,
                PCPP_IDX, profile ? &profile->pruning[1] : nullptr);

        // SliceTwistPrun.
        initRawSymPrun(context,
                context.tables.UDSliceTwistPrun,
                nullptr, nullptr, nullptr,
                context.tables.UDSliceMove, context.tables.UDSliceConj, context.tables.TwistMove,
                context.SymStateTwist, 0x69603,
                info::N_SLICE * info::N_TWIST_SYM / 8 + 1,
                STP_IDX, profile ? &profile->pruning[2] : nullptr);

        // SliceFlipPrun.
        initRawSymPrun(context,
                context.tables.UDSliceFlipPrun,
                nullptr, nullptr, nullptr,
                context.tables.UDSliceMove, context.tables.UDSliceConj, context.tables.FlipMove,
                context.SymStateFlip, 0x69603,
                info::N_SLICE * info::N_FLIP_SYM / 8 + 1,
                SFP_IDX, profile ? &profile->pruning[3] : nullptr);

        //context.tables.TwistFlipPrun
        initRawSymPrun(context,
                context.tables.TwistFlipPrun,
                nullptr, nullptr, nullptr,
                nullptr, nullptr, context.tables.TwistMove,
                context.SymStateTwist, 0x19603,
                info::N_FLIP * info::N_TWIST_SYM / 8 + 1,
                TFP_IDX, profile ? &profile->pruning[4] : nullptr);
    }

    // 0: MCPermPrun.
    //[N_MPERM][N_MOVES2] [N_MPERM][SYM] [N_PERM_SYM][N_MOVES2] u8 u8 u16 RawMove1, RawConj1, SymMoveVect1
    // 1: PermCombPPrun.
    //[N_COMB][N_MOVES2] [N_COMB][SYM] [N_PERM_SYM[N_MOVES2] u8 u8 u16 RawMove1, RawConj1, SymMoveVect1
    // 2: SliceTwistPrun.
    //[N_SLICE][N_MOVES] [N_SLICE][SYM_CLASSES] [N_TWIST_SYM][N_MOVES] u16 u16 u16 RawMove2, RawConj2, SymMoveVect2
    // 3: SliceFlipPrun.
    //[N_SLICE][N_MOVES] [N_SLICE][SYM_CLASSES] [N_PERM_SYM][N_MOVES] u16 u16 u16 RawMove2, RawConj2, SymMoveVect2
    // 4: TwistFlipPrun.
    //NO NO [N_TWIST_SYM][N_MOVES] u16 SymMoveVect2
    template<bool CollectProfile>
    void initRawSymPrunImpl(CoordinateBuildContext& context, int32_t PrunTable[],
                                               uint8_t RawMove1[][info::N_MOVES2],
                                               uint8_t RawConj1[][info::SYM],
                                               uint16_t SymMoveVect1[][info::N_MOVES2],
                                               uint16_t RawMove2[][info::N_MOVES],
                                               uint16_t RawConj2[][info::SYM_CLASSES],
                                               uint16_t SymMoveVect2[][info::N_MOVES],
                                               const uint16_t SymState[], int32_t PrunFlag, int32_t PrunTableSize,
                                               const CoordType &type,
                                               PruningTableBuildProfile* profile) {
        typedef std::chrono::steady_clock Clock;
        const Clock::time_point profileStart = CollectProfile ? Clock::now() : Clock::time_point();

        const bool IS_TYPE_A = type < STP_IDX;
        const int8_t SYM_SHIFT = PrunFlag & 0xf;
        const int32_t SYM_E2C_MAGIC_P = ((PrunFlag >> 4) & 1) == 1 ? SYM_E2C_MAGIC : 0x00000000;
        const bool IS_PHASE2 = ((PrunFlag >> 5) & 1) == 1;
        const int8_t INV_DEPTH = PrunFlag >> 8 & 0xf;
        const int8_t MAX_DEPTH = PrunFlag >> 12 & 0xf;

        const int8_t SYM_MASK = (1 << SYM_SHIFT) - 1;
        const bool ISTFP = type == TFP_IDX;
        const uint16_t N_RAW = ISTFP ? info::N_FLIP : (type == MCPP_IDX ? info::N_MPERM : (type == PCPP_IDX
                                                                                                  ? info::N_COMB
                                                                                                  : info::N_SLICE));
        const int32_t N_SIZE = N_RAW * (type == MCPP_IDX || type == PCPP_IDX ? info::N_PERM_SYM : type == SFP_IDX
                                                                                                      ? info::N_FLIP_SYM
                                                                                                      : info::N_TWIST_SYM);
        const int8_t N_MOVES = IS_PHASE2 ? info::N_MOVES2 : info::N_MOVES;
        const int32_t NEXT_AXIS_MAGIC = IS_PHASE2 ? 0x42 : 0x92492;

        uint32_t mask, val, selArrMask;
        int32_t idx, idxx, i, m, done;
        int8_t check, xorVal, select, fsym, depth, prun;
        uint16_t flip, rawx, symx, symState;
        int16_t raw, symmetry;
        uint8_t j;
        bool inv;


        for (i = 0; i < N_SIZE / 8 + 1; i++)
            PrunTable[i] = 0x11111111;

        setPruning(PrunTable, 0, 0 ^ 1);

        depth = 0;
        done = 1;

        while (depth < MAX_DEPTH) {
            if (CollectProfile) ++profile->depthPasses;
            mask = uint32_t(depth + 1) * UINT32_C(0x11111111) ^ UINT32_C(0xffffffff);

            for (i = 0; i < PrunTableSize; i++) {
                val = PrunTable[i] ^ mask;
                val &= val >> 1;
                PrunTable[i] += val & (val >> 2) & 0x11111111;
            }

            inv = depth > INV_DEPTH;
            select = inv ? (depth + 2) : depth;
            selArrMask = uint32_t(select) * UINT32_C(0x11111111);
            check = inv ? depth : (depth + 2);
            depth++;
            xorVal = depth ^ (depth + 1);
            val = 0;

            for (i = 0; i < N_SIZE; i++, val >>= 4) {
                if (CollectProfile) ++profile->scannedEntries;
                if ((i & 7) == 0) {
                    val = PrunTable[i >> 3];

                    if (!hasZero(val ^ selArrMask)) {
                        i += 7;
                        continue;
                    }
                }

                if ((val & 0xfU) != static_cast<uint32_t>(select))
                    continue;
                if (CollectProfile) ++profile->selectedEntries;

                raw = i % N_RAW;
                symmetry = i / N_RAW;
                flip = 0;
                fsym = 0;

                if (ISTFP) {
                    flip = context.tables.FlipR2S[raw];
                    fsym = flip & 7;
                    flip >>= 3;
                }

                for (m = 0; m < N_MOVES; m++) {
                    if (CollectProfile) ++profile->moveAttempts;
                    symx = IS_TYPE_A ? SymMoveVect1[symmetry][m] : SymMoveVect2[symmetry][m];

                    if (ISTFP)
                        rawx = context.tables.FlipS2RF[
                                context.tables.FlipMove[flip][context.tables.Sym8Move[m << 3 | fsym]] ^
                                fsym ^ (symx & SYM_MASK)];
                    else
                        rawx = IS_TYPE_A ?
                               RawConj1[RawMove1[raw][m]][symx & SYM_MASK] :
                               RawConj2[RawMove2[raw][m]][symx & SYM_MASK];

                    symx >>= SYM_SHIFT;
                    idx = symx * N_RAW + rawx;
                    prun = getPruning(PrunTable, idx);

                    if (prun != check) {
                        if (prun < depth - 1)
                            m += NEXT_AXIS_MAGIC >> m & 3;
                        continue;
                    }

                    done++;
                    if (CollectProfile) ++profile->discoveredEntries;

                    if (inv) {
                        setPruning(PrunTable, i, xorVal);
                        break;
                    }

                    setPruning(PrunTable, idx, xorVal);

                    for (j = 1, symState = SymState[symx]; (symState >>= 1) != 0; j++) {
                        if (CollectProfile) ++profile->symmetryChecks;
                        if ((symState & 1) != 1)
                            continue;

                        idxx = symx * N_RAW;

                        if (ISTFP)
                            idxx += context.tables.FlipS2RF[context.tables.FlipR2S[rawx] ^ j];
                        else
                            idxx += IS_TYPE_A ? RawConj1[rawx][j ^ (SYM_E2C_MAGIC_P >> (j << 1) & 3)] :
                                    RawConj2[rawx][j ^ (SYM_E2C_MAGIC_P >> (j << 1) & 3)];

                        if (getPruning(PrunTable, idxx) == check) {
                            setPruning(PrunTable, idxx, xorVal);
                            done++;
                            if (CollectProfile) ++profile->discoveredEntries;
                        }
                    }
                }
            }
        }
        if (CollectProfile) {
            profile->elapsedMs = std::chrono::duration<double, std::milli>(Clock::now() - profileStart).count();
        }
    }

    // Таблица строится обходом графа координат от целевого множества по слоям
    // расстояния. Все состояния, впервые обнаруженные на очередном слое,
    // получают одинаковое значение расстояния. Сжатие по симметриям уменьшает
    // число хранимых состояний, не меняя получаемую нижнюю оценку.
    void initRawSymPrun(CoordinateBuildContext& context, int32_t PrunTable[],
                        uint8_t RawMove1[][info::N_MOVES2], uint8_t RawConj1[][info::SYM],
                        uint16_t SymMoveVect1[][info::N_MOVES2], uint16_t RawMove2[][info::N_MOVES],
                        uint16_t RawConj2[][info::SYM_CLASSES], uint16_t SymMoveVect2[][info::N_MOVES],
                        const uint16_t SymState[], int32_t PrunFlag, int32_t PrunTableSize,
                        const CoordType& type, PruningTableBuildProfile* profile) {
        if (profile) {
            initRawSymPrunImpl<true>(context, PrunTable, RawMove1, RawConj1, SymMoveVect1,
                                    RawMove2, RawConj2, SymMoveVect2, SymState, PrunFlag,
                                    PrunTableSize, type, profile);
        } else {
            initRawSymPrunImpl<false>(context, PrunTable, RawMove1, RawConj1, SymMoveVect1,
                                     RawMove2, RawConj2, SymMoveVect2, SymState, PrunFlag,
                                     PrunTableSize, type, nullptr);
        }
    }

    void CoordCube::calcPrun(const CoordinateTables& tables) {
        prun = std::max(
                std::max(
                        getPruning(tables.UDSliceTwistPrun,
                                   twist * info::N_SLICE + tables.UDSliceConj[slice][tsym]),
                        getPruning(tables.UDSliceFlipPrun,
                                   flip * info::N_SLICE + tables.UDSliceConj[slice][fsym])),
                std::max(
                         getPruning(tables.TwistFlipPrun,
                                                          (twistc >> 3) << 11 | tables.FlipS2RF[flipc ^ (twistc & 7)]),
                        getPruning(tables.TwistFlipPrun,
                                                                twist << 11 | tables.FlipS2RF[flip << 3 | (fsym ^ tsym)])));
    }

    bool CoordCube::setWithPrun(const CubieCube &cc, int8_t depth, const CoordinateTables& tables, const info::InfoTables& infoTables) {
        CubieCube pc;
        twist = cc.getTwistSym(tables);
        flip = cc.getFlipSym(tables);
        tsym = twist & 7;
        twist = twist >> 3;

        prun = getPruning(tables.TwistFlipPrun, twist << 11 | tables.FlipS2RF[flip ^ tsym]);

        if (prun > depth)
            return false;

        fsym = flip & 7;
        flip = flip >> 3;

        slice = cc.getUDSlice(infoTables);
        prun = std::max(prun, std::max(
                getPruning(tables.UDSliceTwistPrun, twist * info::N_SLICE + tables.UDSliceConj[slice][tsym]),
                getPruning(tables.UDSliceFlipPrun, flip * info::N_SLICE + tables.UDSliceConj[slice][fsym])));

        if (prun > depth)
            return false;

        cornConjugate(tables, cc, 1, pc);
        edgeConjugate(tables, cc, 1, pc);
        twistc = pc.getTwistSym(tables);
        flipc = pc.getFlipSym(tables);

        prun = std::max(prun,
                        getPruning(tables.TwistFlipPrun, (twistc >> 3) << 11 | tables.FlipS2RF[flipc ^ (twistc & 7)]));

        return prun <= depth;
    }

    // Применяет ход к координатам состояния и обновляет оценку отсечения.
    int8_t CoordCube::doMovePrun(const CoordCube &cc, int8_t m, const CoordinateTables& tables) {
        slice = tables.UDSliceMove[cc.slice][m];

        flip = tables.FlipMove[cc.flip][tables.Sym8Move[m << 3 | cc.fsym]];
        fsym = (flip & 7) ^ cc.fsym;
        flip >>= 3;

        twist = tables.TwistMove[cc.twist][tables.Sym8Move[m << 3 | cc.tsym]];
        tsym = (twist & 7) ^ cc.tsym;
        twist >>= 3;

        prun = std::max(
                std::max(
                        getPruning(tables.UDSliceTwistPrun, twist * info::N_SLICE + tables.UDSliceConj[slice][tsym]),
                        getPruning(tables.UDSliceFlipPrun, flip * info::N_SLICE + tables.UDSliceConj[slice][fsym])),
                getPruning(tables.TwistFlipPrun, twist << 11 | tables.FlipS2RF[flip << 3 | (fsym ^ tsym)]));

        return prun;
    }

    // Применяет ход к координате упорядоченной перестановки среднего слоя.
    int8_t CoordCube::doMovePrunConj(const CoordCube &cc, int8_t m, const CoordinateTables& tables) {
        m = tables.SymMove[3][m];
        flipc = tables.FlipMove[cc.flipc >> 3][tables.Sym8Move[m << 3 | cc.flipc & 7]] ^ (cc.flipc & 7);
        twistc = tables.TwistMove[cc.twistc >> 3][tables.Sym8Move[m << 3 | cc.twistc & 7]] ^ (cc.twistc & 7);

        return getPruning(tables.TwistFlipPrun, (twistc >> 3) << 11 | tables.FlipS2RF[flipc ^ (twistc & 7)]);
    }
} }