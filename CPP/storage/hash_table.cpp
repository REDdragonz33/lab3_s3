#include "storage/hash_table.h"

#include <iomanip>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <utility>

PersistentHashTable::PersistentHashTable(int capacity) : capacity_(capacity) {
    if (capacity <= 0) {
        throw std::invalid_argument("hash table capacity must be positive");
    }
    table_ = std::make_unique<HashTable>(capacity);
}

bool PersistentHashTable::apply(HashTable& table, const Operation& op) {
    switch (op.kind) {
        case Kind::ChainPut:
            table.chainPut(op.key, op.value);
            return true;
        case Kind::ChainDel:
            table.chainDel(op.key);
            return true;
        case Kind::CuckooPut:
            return table.cuckooPut(op.key, op.value);
    }
    throw std::logic_error("invalid hash table operation");
}

void PersistentHashTable::chainPut(const std::string& key, const std::string& value) {
    operations_.push_back({Kind::ChainPut, key, value});
    apply(*table_, operations_.back());
}

void PersistentHashTable::chainDel(const std::string& key) {
    operations_.push_back({Kind::ChainDel, key, {}});
    apply(*table_, operations_.back());
}

std::string PersistentHashTable::chainGet(const std::string& key) const {
    return table_->chainGet(key);
}

bool PersistentHashTable::cuckooPut(const std::string& key, const std::string& value) {
    operations_.push_back({Kind::CuckooPut, key, value});
    return apply(*table_, operations_.back());
}

std::string PersistentHashTable::cuckooGet(const std::string& key) const {
    return table_->cuckooGet(key);
}

void PersistentHashTable::save(std::ostream& out) const {
    out << "HTJ1 " << capacity_ << '\n';
    for (const auto& op : operations_) {
        out << static_cast<char>(op.kind) << ' '
            << std::quoted(op.key) << ' ' << std::quoted(op.value) << '\n';
    }
}

void PersistentHashTable::load(std::istream& in) {
    std::string magic;
    int capacity = 0;
    if (!(in >> magic >> capacity) || magic != "HTJ1" || capacity <= 0) {
        throw std::runtime_error("invalid hash table snapshot header");
    }

    std::vector<Operation> operations;
    char kind = 0;
    while (in >> kind) {
        Operation op{static_cast<Kind>(kind), {}, {}};
        if (op.kind != Kind::ChainPut && op.kind != Kind::ChainDel && op.kind != Kind::CuckooPut) {
            throw std::runtime_error("invalid hash table snapshot operation");
        }
        if (!(in >> std::quoted(op.key) >> std::quoted(op.value))) {
            throw std::runtime_error("truncated hash table snapshot operation");
        }
        operations.push_back(std::move(op));
    }
    if (in.bad() || !in.eof()) {
        throw std::runtime_error("failed to read hash table snapshot");
    }

    auto restored = std::make_unique<HashTable>(capacity);
    for (const auto& op : operations) {
        apply(*restored, op);
    }
    capacity_ = capacity;
    operations_ = std::move(operations);
    table_ = std::move(restored);
}
