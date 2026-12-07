#ifndef TEXT_SNAPSHOT_H
#define TEXT_SNAPSHOT_H

#include <charconv>
#include <iomanip>
#include <istream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace snapshot {

template <class T>
std::vector<T> readValues(std::istream& in) {
    std::string header;
    in >> header;
    const bool quoted = header == "Q1";
    if (quoted) in >> header;
    std::size_t count = 0;
    const auto end = header.data() + header.size();
    const auto parsed = std::from_chars(header.data(), end, count);
    if (parsed.ec != std::errc{} || parsed.ptr != end) {
        throw std::runtime_error("invalid snapshot count");
    }

    std::vector<T> values;
    for (std::size_t i = 0; i < count; ++i) {
        T value;
        if constexpr (std::is_same_v<T, std::string>) {
            if (quoted) in >> std::quoted(value);
            else in >> value;
        } else {
            in >> value;
        }
        if (!in) throw std::runtime_error("invalid snapshot element");
        values.push_back(std::move(value));
    }
    in >> std::ws;
    if (in.bad() || !in.eof()) throw std::runtime_error("unexpected snapshot data");
    return values;
}

} // namespace snapshot
#endif
