#include "binary_serialization.h"

#include <cstdint>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "storage/hash_table.h"
#include "structures/istructure.h"

namespace {
constexpr char magic[] = "LR3B";
constexpr std::uint64_t maxPayload = 64ULL * 1024 * 1024;

void writePayload(const std::string& bytes, std::ostream& out) {
    const std::uint64_t size = bytes.size();
    if (size > maxPayload) {
        throw std::runtime_error("payload too large");
    }

    out.write(magic, 4);
    for (unsigned i = 0; i < 8; ++i) {
        out.put(static_cast<char>((size >> (8 * i)) & 0xff));
    }
    out.write(bytes.data(), static_cast<std::streamsize>(size));
    if (!out) {
        throw std::runtime_error("binary write failed");
    }
}

std::string readPayload(std::istream& in) {
    char header[4]{};
    if (!in.read(header, 4) || std::string(header, 4) != magic) {
        throw std::runtime_error("invalid binary header");
    }

    std::uint64_t size = 0;
    for (unsigned i = 0; i < 8; ++i) {
        const int byte = in.get();
        if (byte == std::char_traits<char>::eof()) {
            throw std::runtime_error("truncated length");
        }
        size |= std::uint64_t(static_cast<unsigned char>(byte)) << (8 * i);
    }
    if (size > maxPayload) {
        throw std::runtime_error("payload too large");
    }

    std::string bytes(static_cast<std::size_t>(size), '\0');
    if (!in.read(bytes.data(), static_cast<std::streamsize>(size))) {
        throw std::runtime_error("truncated payload");
    }
    return bytes;
}
} // namespace

void saveBinary(const IStructure& value, std::ostream& out) {
    std::ostringstream payload;
    value.save(payload);
    writePayload(payload.str(), out);
}

void loadBinary(IStructure& value, std::istream& in) {
    std::istringstream payload(readPayload(in));
    value.load(payload);
}

void saveBinary(const PersistentHashTable& value, std::ostream& out) {
    std::ostringstream payload;
    value.save(payload);
    writePayload(payload.str(), out);
}

void loadBinary(PersistentHashTable& value, std::istream& in) {
    std::istringstream payload(readPayload(in));
    value.load(payload);
}
