#include "TableCache.h"

#include <array>
#include <istream>
#include <ostream>
#include <limits>
#include <type_traits>
#include <cstring>
#include <algorithm>

namespace min2phase { namespace detail {
namespace {

const uint8_t kMagic[8] = {'M','2','P','C','A','C','H','E'};
const uint32_t kFormatVersion = 1;
const uint32_t kHeaderSize = 32;
const uint64_t kFnvOffset = UINT64_C(14695981039346656037);
const uint64_t kFnvPrime = UINT64_C(1099511628211);
const size_t kIoBufferSize = 64 * 1024;

class ByteWriter {
public:
    explicit ByteWriter(std::ostream* output) : output_(output), used_(0), hash_(kFnvOffset), count_(0), good_(true) {}

    void put(uint8_t value) {
        if (!good_) return;
        hash_ ^= value;
        hash_ *= kFnvPrime;
        ++count_;
        if (!output_) return;
        buffer_[used_++] = value;
        if (used_ == buffer_.size()) flush();
    }

    bool finish() {
        if (output_) flush();
        return good_;
    }
    uint64_t hash() const { return hash_; }
    uint64_t count() const { return count_; }

private:
    void flush() {
        if (!good_ || used_ == 0) return;
        output_->write(reinterpret_cast<const char*>(buffer_.data()), static_cast<std::streamsize>(used_));
        good_ = static_cast<bool>(*output_);
        used_ = 0;
    }

    std::ostream* output_;
    std::array<uint8_t, kIoBufferSize> buffer_;
    size_t used_;
    uint64_t hash_;
    uint64_t count_;
    bool good_;
};

class ByteReader {
public:
    ByteReader(std::istream& input, uint64_t size)
        : input_(input), remaining_(size), offset_(0), available_(0), hash_(kFnvOffset), good_(true) {}

    bool get(uint8_t& value) {
        if (!good_ || remaining_ == 0) return false;
        if (offset_ == available_ && !refill()) return false;
        value = buffer_[offset_++];
        --remaining_;
        hash_ ^= value;
        hash_ *= kFnvPrime;
        return true;
    }
    uint64_t hash() const { return hash_; }
    uint64_t remaining() const { return remaining_; }

private:
    bool refill() {
        const size_t wanted = static_cast<size_t>(std::min<uint64_t>(remaining_, buffer_.size()));
        input_.read(reinterpret_cast<char*>(buffer_.data()), static_cast<std::streamsize>(wanted));
        const std::streamsize received = input_.gcount();
        if (received != static_cast<std::streamsize>(wanted)) {
            good_ = false;
            return false;
        }
        offset_ = 0;
        available_ = wanted;
        return true;
    }

    std::istream& input_;
    uint64_t remaining_;
    std::array<uint8_t, kIoBufferSize> buffer_;
    size_t offset_;
    size_t available_;
    uint64_t hash_;
    bool good_;
};

template<typename T>
void writeInteger(ByteWriter& out, T value) {
    static_assert(std::is_integral<T>::value, "integer required");
    typedef typename std::make_unsigned<T>::type U;
    const U bits = static_cast<U>(value);
    for (size_t i = 0; i < sizeof(T); ++i)
        out.put(static_cast<uint8_t>((bits >> (i * 8)) & static_cast<U>(0xff)));
}

template<typename T>
void writeValue(ByteWriter& out, T value) { writeInteger(out, value); }

template<typename T, size_t N>
void writeValue(ByteWriter& out, const T (&values)[N]) {
    for (size_t i = 0; i < N; ++i) writeValue(out, values[i]);
}

void writeValue(ByteWriter& out, const CubieCube& cube) {
    writeValue(out, cube.edges);
    writeValue(out, cube.corners);
}

template<typename T>
bool readInteger(ByteReader& in, T& value) {
    static_assert(std::is_integral<T>::value, "integer required");
    typedef typename std::make_unsigned<T>::type U;
    U bits = 0;
    for (size_t i = 0; i < sizeof(T); ++i) {
        uint8_t byte = 0;
        if (!in.get(byte)) return false;
        bits |= static_cast<U>(byte) << (i * 8);
    }
    value = static_cast<T>(bits);
    return true;
}

template<typename T>
bool readValue(ByteReader& in, T& value) { return readInteger(in, value); }

template<typename T, size_t N>
bool readValue(ByteReader& in, T (&values)[N]) {
    for (size_t i = 0; i < N; ++i) if (!readValue(in, values[i])) return false;
    return true;
}

bool readValue(ByteReader& in, CubieCube& cube) {
    return readValue(in, cube.edges) && readValue(in, cube.corners);
}

void serializePayload(ByteWriter& out, const coords::CoordinateTables& t) {
#define FIELD(name) writeValue(out, t.name)
    FIELD(moveCube); FIELD(CubeSym); FIELD(firstMoveSym); FIELD(SymMove); FIELD(Sym8Move);
    FIELD(PermInvEdgeSym); FIELD(moveCubeSym); FIELD(SymMult); FIELD(SymMultInv); FIELD(SymMoveUD);
    FIELD(MPermInv); FIELD(Perm2CombP); FIELD(FlipS2RF); FIELD(EPermR2S); FIELD(FlipR2S); FIELD(TwistR2S);
    FIELD(FlipMove); FIELD(TwistMove); FIELD(UDSliceMove); FIELD(UDSliceConj);
    FIELD(UDSliceTwistPrun); FIELD(UDSliceFlipPrun); FIELD(TwistFlipPrun);
    FIELD(CPermMove); FIELD(EPermMove); FIELD(MPermMove); FIELD(MPermConj); FIELD(CCombPConj);
    FIELD(MCPermPrun); FIELD(EPermCCombPPrun); FIELD(CCombPMove); FIELD(urf); FIELD(urfInv);
#undef FIELD
}

uint64_t expectedPayloadSize() {
    uint64_t size = 0;
#define FIELD_SIZE(name) size += static_cast<uint64_t>(sizeof(((coords::CoordinateTables*)0)->name))
    FIELD_SIZE(moveCube); FIELD_SIZE(CubeSym); FIELD_SIZE(firstMoveSym); FIELD_SIZE(SymMove); FIELD_SIZE(Sym8Move);
    FIELD_SIZE(PermInvEdgeSym); FIELD_SIZE(moveCubeSym); FIELD_SIZE(SymMult); FIELD_SIZE(SymMultInv); FIELD_SIZE(SymMoveUD);
    FIELD_SIZE(MPermInv); FIELD_SIZE(Perm2CombP); FIELD_SIZE(FlipS2RF); FIELD_SIZE(EPermR2S); FIELD_SIZE(FlipR2S); FIELD_SIZE(TwistR2S);
    FIELD_SIZE(FlipMove); FIELD_SIZE(TwistMove); FIELD_SIZE(UDSliceMove); FIELD_SIZE(UDSliceConj);
    FIELD_SIZE(UDSliceTwistPrun); FIELD_SIZE(UDSliceFlipPrun); FIELD_SIZE(TwistFlipPrun);
    FIELD_SIZE(CPermMove); FIELD_SIZE(EPermMove); FIELD_SIZE(MPermMove); FIELD_SIZE(MPermConj); FIELD_SIZE(CCombPConj);
    FIELD_SIZE(MCPermPrun); FIELD_SIZE(EPermCCombPPrun); FIELD_SIZE(CCombPMove); FIELD_SIZE(urf); FIELD_SIZE(urfInv);
#undef FIELD_SIZE
    return size;
}

bool deserializePayload(ByteReader& in, coords::CoordinateTables& t) {
#define FIELD(name) if (!readValue(in, t.name)) return false
    FIELD(moveCube); FIELD(CubeSym); FIELD(firstMoveSym); FIELD(SymMove); FIELD(Sym8Move);
    FIELD(PermInvEdgeSym); FIELD(moveCubeSym); FIELD(SymMult); FIELD(SymMultInv); FIELD(SymMoveUD);
    FIELD(MPermInv); FIELD(Perm2CombP); FIELD(FlipS2RF); FIELD(EPermR2S); FIELD(FlipR2S); FIELD(TwistR2S);
    FIELD(FlipMove); FIELD(TwistMove); FIELD(UDSliceMove); FIELD(UDSliceConj);
    FIELD(UDSliceTwistPrun); FIELD(UDSliceFlipPrun); FIELD(TwistFlipPrun);
    FIELD(CPermMove); FIELD(EPermMove); FIELD(MPermMove); FIELD(MPermConj); FIELD(CCombPConj);
    FIELD(MCPermPrun); FIELD(EPermCCombPPrun); FIELD(CCombPMove); FIELD(urf); FIELD(urfInv);
#undef FIELD
    return in.remaining() == 0;
}

void putU32(uint8_t* p, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) p[i] = static_cast<uint8_t>(value >> (i * 8));
}
void putU64(uint8_t* p, uint64_t value) {
    for (unsigned i = 0; i < 8; ++i) p[i] = static_cast<uint8_t>(value >> (i * 8));
}
uint32_t getU32(const uint8_t* p) {
    uint32_t v = 0; for (unsigned i = 0; i < 4; ++i) v |= static_cast<uint32_t>(p[i]) << (i * 8); return v;
}
uint64_t getU64(const uint8_t* p) {
    uint64_t v = 0; for (unsigned i = 0; i < 8; ++i) v |= static_cast<uint64_t>(p[i]) << (i * 8); return v;
}

} // namespace

bool writeTableCache(std::ostream& output, const coords::CoordinateTables& tables) {
    // Первый проход вычисляет контрольную сумму, не сохраняя вторую копию таблиц.
    // Временный буфер ограниченного размера освобождается до начала записи.
    uint64_t payloadCount = 0;
    uint64_t payloadChecksum = 0;
    {
        ByteWriter checksumPass(nullptr);
        serializePayload(checksumPass, tables);
        if (!checksumPass.finish() || checksumPass.count() != expectedPayloadSize()) return false;
        payloadCount = checksumPass.count();
        payloadChecksum = checksumPass.hash();
    }

    uint8_t header[kHeaderSize] = {};
    std::memcpy(header, kMagic, sizeof(kMagic));
    putU32(header + 8, kFormatVersion);
    putU32(header + 12, kHeaderSize);
    putU64(header + 16, payloadCount);
    putU64(header + 24, payloadChecksum);
    output.write(reinterpret_cast<const char*>(header), sizeof(header));
    if (!output) return false;

    // Второй проход последовательно записывает ту же схему через буфер размером 64 КиБ.
    ByteWriter outputPass(&output);
    serializePayload(outputPass, tables);
    return outputPass.finish() && outputPass.count() == payloadCount;
}

bool readTableCache(std::istream& input, coords::CoordinateTables& tables) {
    uint8_t header[kHeaderSize] = {};
    input.read(reinterpret_cast<char*>(header), sizeof(header));
    if (input.gcount() != static_cast<std::streamsize>(sizeof(header))) return false;
    if (std::memcmp(header, kMagic, sizeof(kMagic)) != 0) return false;
    if (getU32(header + 8) != kFormatVersion || getU32(header + 12) != kHeaderSize) return false;

    const uint64_t payloadSize = getU64(header + 16);
    if (payloadSize != expectedPayloadSize()) return false;

    // Декодирование выполняется непосредственно во временный объект таблиц, переданный вызывающей стороной. Solver::loadFile
    // всегда передаёт сюда новый экземпляр SolverTables, ещё не опубликованный другим потокам.
    // Поэтому ошибка чтения не может изменить снимок, доступный параллельным операциям.
    // Так удаётся избежать создания второй полной временной копии CoordinateTables.
    ByteReader reader(input, payloadSize);
    if (!deserializePayload(reader, tables)) return false;
    if (reader.hash() != getU64(header + 24)) return false;

    char trailing = 0;
    if (input.get(trailing)) return false;
    if (!input.eof()) return false;
    return true;
}

} }
