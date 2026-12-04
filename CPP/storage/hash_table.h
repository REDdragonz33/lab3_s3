#ifndef LR3_STORAGE_HASH_TABLE_H
#define LR3_STORAGE_HASH_TABLE_H

#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

#include "structures/z6_v2_vv1_doublehash.h"

// Records mutations made through this Lab 3 adapter for round-trip storage.
class PersistentHashTable {
public:
    explicit PersistentHashTable(int capacity = 16);

    void chainPut(const std::string& key, const std::string& value);
    void chainDel(const std::string& key);
    std::string chainGet(const std::string& key) const;
    bool cuckooPut(const std::string& key, const std::string& value);
    std::string cuckooGet(const std::string& key) const;

    void save(std::ostream& out) const;
    void load(std::istream& in);

private:
    enum class Kind : char { ChainPut = 'P', ChainDel = 'D', CuckooPut = 'C' };

    struct Operation {
        Kind kind;
        std::string key;
        std::string value;
    };

    static bool apply(HashTable& table, const Operation& op);

    int capacity_;
    std::unique_ptr<HashTable> table_;
    std::vector<Operation> operations_;
};

#endif
