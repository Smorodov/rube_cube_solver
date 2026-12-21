/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 *
 * Этот файл объявляет класс, представляющий состояние кубика.
 * Класс содержит методы вычисления координат, ускоряющих работу алгоритма.
 * Здесь также реализовано форматирование найденного решения.
 */

#ifndef MIN2PHASE_CUBIECUBE_H
#define MIN2PHASE_CUBIECUBE_H 1

#include <string>
#include "info.h"

namespace min2phase {
    namespace coords { struct CoordinateTables; }
    /**
     * Класс хранит состояние кубика: перестановки и ориентации
     * рёбер и углов.
     * Кроме того, он вычисляет координаты, необходимые
     * во время работы решателя.
     * Класс также формирует строку результата.
     * В строке содержится последовательность ходов для решения кубика.
     */
    class CubieCube {
    public:

        /**
         * Перестановка и ориентация рёбер
         * кубика.
         */
        int8_t edges[info::NUMBER_EDGES] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22};

        /**
         * Перестановка и ориентация углов
         * кубика.
         */
        int8_t corners[info::NUMBER_CORNER] = {0, 1, 2, 3, 4, 5, 6, 7};

        /**
         * Создаёт решённый кубик без предварительно вычисленных координат.
         * 
         */
        CubieCube() = default;

        /**
         * Создаёт состояние кубика из координат рёбер и углов
         * 
         */
        CubieCube(uint16_t cPerm, int16_t cOri, int32_t ePerm, int16_t eOri);

        /**
         * Восстанавливает состояние кубика по координатам перестановки
         * и ориентации: преобразует координаты в представление CubieCube.
         *
         * @param cPerm  : перестановка углов.
         * @param cOri   : ориентация углов.
         * @param ePerm  : перестановка рёбер.
         * @param eOri   : ориентация рёбер.
         */
        void setCoords(uint16_t cPerm, int16_t cOri, int32_t ePerm, int16_t eOri);

        /**
         * Копирует состояние существующего кубика, используя таблицы координат.
         * 
         * 
         *
         * @param cube   : исходное состояние кубика.
         */
        void copy(const CubieCube &cube);

        /**
         * Строит обратное состояние кубика.
         * Для этого обращаются перестановки рёбер и углов.
         */
        void inv();

        /**
         * Применяет симметрию S_URF: выполняет сопряжение состояния
         * преобразованием URF и сохраняет результат в текущем объекте.
         * this = S_urf^-1 * this * S_urf.
         */
        void URFConjugate(const coords::CoordinateTables& tables);

        /**
         * Возвращает симметрии текущего состояния.
         *
         * @return : код симметрии.
         */
        int64_t selfSym(const coords::CoordinateTables& tables) const;

        /**
         * Проверяет, соответствует ли состояние физически достижимому кубику.
         * Проверяется состояние, хранящееся в текущем объекте.
         *
         * @return : код ошибки; значения перечислены в info.
         */
        info::Errors check() const;

        /**
         * Преобразует последовательность цветов граней
         * в объект состояния кубика.
         *
         * @param f     : массив цветов граней.
         * @param ccRet : объект, в который записывается результат.
         */
        static void toCubieCube(const int8_t f[], CubieCube &ccRet);

        /**
         * Преобразует состояние кубика в строку цветовой раскладки.
         *
         * @param cc : состояние кубика.
         * @return   : строковое представление кубика.
         */
        static std::string toFaceCube(const CubieCube &cc);

        /**
         * Вычисляет произведение состояний только для рёбер: a * b.
         *
         * @param a    : состояние, задающее перестановку.
         * @param b    : состояние, задающее ориентацию.
         * @param prod : объект для записи результата.
         */
        static void edgeMult(const CubieCube &a, const CubieCube &b, CubieCube &prod);

        /**
         * Вычисляет произведение состояний только для углов: a * b.
         *
         * @param a    : состояние, задающее перестановку.
         * @param b    : состояние, задающее ориентацию.
         * @param prod : объект для записи результата.
         */
        static void cornMult(const CubieCube &a, const CubieCube &b, CubieCube &prod);

        /**
         * Вычисляет произведение для углов с учётом зеркальных случаев.
         *
         * @param a    : состояние, задающее перестановку.
         * @param b    : состояние, задающее ориентацию.
         * @param prod : объект для записи результата.
         */
        static void cornMultFull(const CubieCube &a, const CubieCube &b, CubieCube &prod);

    private:

        /**
         * Извлекает код ребра или угла из упакованного значения.
         *
         * @param val0   : значение, содержащее код элемента.
         * @param isEdge : true для ребра, false для угла.
         * @return       : извлечённый код элемента.
         */
        static int8_t getVal(int8_t val0, bool isEdge);

        /**
         * Записывает код ребра или угла в упакованное значение.
         *
         * @param val0   : значение, в которое записывается код.
         * @param val    : индекс ребра или угла.
         * @param isEdge : true для ребра, false для угла.
         * @return       : значение с записанным кодом элемента.
         */
        static int8_t setVal(int8_t val0, int8_t val, bool isEdge);

        /**
         * Восстанавливает перестановку из факториального кода и записывает её в массив.
         *
         * @param arr    : массив для записи перестановки.
         * @param idx    : код перестановки.
         * @param n      : количество элементов.
         * @param isEdge : true для рёбер, false для углов.
         */
        static void setNPerm(int8_t arr[], int32_t idx, uint8_t n, bool isEdge);

        /**
         * Вычисляет факториальный код перестановки по массиву элементов.
         *
         * @param arr    : массив перестановки.
         * @param n      : количество элементов.
         * @param isEdge : true для рёбер, false для углов.
         * @return       : факториальный код перестановки.
         */
        static int32_t getNPerm(const int8_t arr[], uint8_t n, bool isEdge);

        /**
         * Восстанавливает набор выбранных элементов по координате-комбинации.
         * Для выбора четырёх позиций из двенадцати диапазон координаты — [0, 495).
         *
         * @param arr    : массив для записи результата.
         * @param idxC   : индекс комбинации.
         * @param mask   : маска выбранных позиций.
         * @param isEdge : true для рёбер, false для углов.
         */
        static void setComb(int8_t arr[], int16_t idxC, uint8_t mask, bool isEdge,
                            const info::InfoTables& tables);

    public:

        /**
         * Вычисляет координату-комбинацию выбранных углов или рёбер.
         * Для четырёх элементов из двенадцати диапазон равен [0, 495).
         *
         * @param arr    : массив для записи результата.
         * @param mask   : маска выбранных позиций.
         * @param isEdge : true для рёбер, false для углов.
         * @return       : индекс комбинации.
         */
        static int16_t getComb(const int8_t arr[], uint8_t mask, bool isEdge);
        static int16_t getComb(const int8_t arr[], uint8_t mask, bool isEdge,
                               const info::InfoTables& tables);

        /**
         * Вычисляет чётность перестановки по её факториальному коду.
         * @param idx : код перестановки.
         * @param n   : количество элементов.
         * @return    : 0 для чётной и 1 для нечётной перестановки.
         */
        static int8_t getNParity(uint32_t idx, uint8_t n);

        /// Координаты первой фазы.

        /**
         * Возвращает координату ориентации рёбер Flip.
         * Диапазон значений: [0, 2048).
         * @return : координата Flip текущего состояния.
         */
        int16_t getFlip() const;

        /**
         * Восстанавливает ориентацию рёбер по координате Flip.
         * Допустимый диапазон: [0, 2048).
         * @param eOri : значение координаты Flip.
         */
        void setFlip(int16_t eOri);

        /**
         * Возвращает симметричное представление координаты Flip.
         * Диапазон индекса: [0, 336 × 8).
         * @return : индекс класса и симметрии.
         */
        int16_t getFlipSym(const coords::CoordinateTables& tables) const;


        /**
         * Возвращает координату ориентации углов Twist.
         * Диапазон значений: [0, 2187).
         * @return : координата Twist текущего состояния.
         */
        int16_t getTwist() const;

        /**
         * Восстанавливает ориентацию углов по координате Twist.
         * Допустимый диапазон: [0, 2187).
         * @param cOri : значение координаты Twist.
         */
        void setTwist(int16_t cOri);

        /**
         * Возвращает симметричное представление координаты Twist.
         * Диапазон индекса: [0, 324 × 8).
         * @return : индекс класса и симметрии.
         */
        int16_t getTwistSym(const coords::CoordinateTables& tables) const;

        /**
         * Возвращает координату UDSlice — позиции четырёх рёбер среднего слоя;
         * порядок этих четырёх рёбер не учитывается. Диапазон: [0, 495).
         * @return : индекс комбинации позиций.
         */
        int16_t getUDSlice(const info::InfoTables& tables) const;

        /**
         * Восстанавливает принадлежность рёбер среднего слоя по координате UDSlice.
         * Порядок выбранных рёбер не учитывается. Диапазон: [0, 495).
         * @param udSlice : индекс комбинации позиций.
         */
        void setUDSlice(int16_t udSlice, const info::InfoTables& tables);

        /// Координаты второй фазы.

        /**
         * Возвращает факториальный код перестановки углов.
         * Диапазон: [0, 40320).
         * @return : координата перестановки углов.
         */
        uint16_t getCPerm() const;

        /**
         * Восстанавливает перестановку углов по факториальному коду.
         * Допустимый диапазон: [0, 40320).
         * @param perm : код перестановки углов.
         */
        void setCPerm(uint16_t perm);

        /**
         * Возвращает симметричное представление перестановки углов.
         * @return : упакованный индекс класса и симметрии.
         */
        uint16_t getCPermSym(const coords::CoordinateTables& tables) const;


        /**
         * Возвращает факториальный код перестановки выбранных рёбер.
         * @return : координата перестановки рёбер.
         */
        uint16_t getEPerm() const;

        /**
         * Восстанавливает перестановку рёбер по факториальному коду.
         * @param perm : код перестановки рёбер.
         */
        void setEPerm(uint16_t idx);

        /**
         * Возвращает симметричное представление перестановки рёбер.
         * @return : упакованный индекс класса и симметрии.
         */
        uint16_t getEPermSym(const coords::CoordinateTables& tables) const;


        /**
         * Возвращает перестановку четырёх рёбер среднего слоя.
         * Диапазон: [0, 24).
         * @return : координата перестановки среднего слоя.
         */
        int8_t getMPerm() const;

        /**
         * Восстанавливает перестановку четырёх рёбер среднего слоя.
         * Допустимый диапазон координаты: [0, 24).
         * @param idx : код перестановки рёбер среднего слоя.
         */
        void setMPerm(int8_t idx);

        /**
         * Возвращает координату комбинации и чётности выбранных четырёх углов.
         * Диапазон: [0, 140).
         * @return : координата углов.
         */
        uint8_t getCComb(const info::InfoTables& tables) const;

        /**
         * Восстанавливает выбранную комбинацию углов по координате.
         * Допустимый диапазон: [0, 140).
         * @param idx : значение координаты.
         */
        void setCComb(uint8_t idx, const info::InfoTables& tables);


        /**
         * Класс также формирует строку результата.
         * В строке содержится последовательность ходов для решения кубика.
         */
        class OutputFormat {

        private:

            /**
             * Преобразует числовой код хода в его строковое обозначение.
             */
            static constexpr char move2str[info::N_MOVES][3] = {
                "U ", "U2", "U'", "R ", "R2", "R'", "F ", "F2", "F'",
                        "D ", "D2", "D'", "L ", "L2", "L'", "B ", "B2", "B'"
            };

            /**
             * Число ходов, относящихся к первой фазе.
             */
            int8_t depth1 = 0;

            /**
             * Флаги форматирования итоговой строки.
             */
            int8_t format = 0;

            /**
             * Индекс применённой симметрии.
             */
            int8_t urfIdx = 0;

            /**
             * Массив содержит последовательность ходов найденного решения.
             */
            int8_t moves[info::MAX_LENGTH]{};

        public:

            OutputFormat() = default;

            /**
             * Число ходов в найденном решении.
             */
            int8_t length = 0;

            /**
             * Признак того, что решение найдено.
             */
            bool isFound = false;

            /**
             * Сбрасывает состояние и форматирование выходной строки.
             */
            void reset();

            /**
             * Настраивает параметры, необходимые для формирования выходной строки.
             *
             * @param format : флаги формата выходной строки.
             * @param urfIdx : индекс симметрии.
             * @param depth1 : число ходов первой фазы.
             */
            void setArgs(int8_t format, int8_t urfIdx, int8_t depth1);

            /**
             * Добавляет ход в формируемую строку решения.
             *
             * @param curMove : код добавляемого хода.
             */
            void appendSolMove(int8_t curMove);

            /**
             * Преобразует накопленные данные решения в строку.
             *
             * @return : строка с ходами решения; освободите её после использования.
             *           
             */
            std::string toString();
        };
    };
}

#endif //MIN2PHASE_CUBIECUBE_H