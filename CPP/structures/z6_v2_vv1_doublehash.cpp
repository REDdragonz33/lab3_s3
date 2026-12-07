#include "z6_v2_vv1_doublehash.h"
#include <iostream>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <stdexcept>
#include <utility>

namespace {
constexpr int initialCuckooCapacity = 32;
constexpr int maxCapacity = 1 << 20;

std::size_t checkedCapacity(int capacity) {
    if (capacity <= 0 || capacity > maxCapacity) {
        throw std::invalid_argument("invalid hash table capacity");
    }
    return static_cast<std::size_t>(capacity);
}

// Экранируем разделитель ключа и значения внутри корзин ЛР2.
string encodeKey(const string& key) {
    string encoded;
    for (char byte : key) {
        if (byte == '%') encoded += "%25";
        else if (byte == ':') encoded += "%3A";
        else encoded += byte;
    }
    return encoded;
}
}

HashTable::HashTable(int capacity)
    : buckets(checkedCapacity(capacity)), cap(capacity), cuckoo(initialCuckooCapacity) {
    for (auto& bucket : buckets) bucket = std::make_unique<DList>();
}

HashTable::HashTable(const HashTable& other)
    : HashTable(other.cap) {
    for (int i = 0; i < cap; ++i) {
        for (auto* node = other.buckets[i]->getHead(); node; node = node->next) {
            buckets[i]->insertTail(node->data);
        }
    }
    cuckoo = other.cuckoo;
    overflow = other.overflow;
    chainCollisions = other.chainCollisions;
    chainCount = other.chainCount;
    cuckooCollisions = other.cuckooCollisions;
    cuckooCount = other.cuckooCount;
}

HashTable& HashTable::operator=(const HashTable& other) {
    if (this != &other) {
        HashTable copy(other);
        swap(copy);
    }
    return *this;
}

void HashTable::swap(HashTable& other) noexcept {
    buckets.swap(other.buckets);
    cuckoo.swap(other.cuckoo);
    overflow.swap(other.overflow);
    std::swap(cap, other.cap);
    std::swap(chainCollisions, other.chainCollisions);
    std::swap(chainCount, other.chainCount);
    std::swap(cuckooCollisions, other.cuckooCollisions);
    std::swap(cuckooCount, other.cuckooCount);
}

// хеш 1 (метод деления)
int HashTable::h1(const string& key, int size) const {
    int h = 0;
    for (unsigned char c : key) {
        h = (h * 31 + c) % size;
    }
    return h;
}

// хеш 2 (метод умножения)
int HashTable::h2(const string& key, int size) const {
    int h = 0;
    for (unsigned char c : key) {
        h = (h * 131 + c) % size;
    }
    return h;
}

// цепочки: вставка
void HashTable::chainPut(const string& rawKey, const string& val) {
    const auto key = encodeKey(rawKey);
    int idx = h1(key, cap);
    DNode* old = buckets[idx]->findNodeByPrefix(key + ":");
    if (old) {
        buckets[idx]->removeNode(old);
    } else {
        if (buckets[idx]->getSize() > 0) chainCollisions++;
        chainCount++;
    }
    buckets[idx]->insertTail(key + ":" + val);
}

// цепочки: чтение
string HashTable::chainGet(const string& rawKey) {
    const auto key = encodeKey(rawKey);
    int idx = h1(key, cap);
    DNode* n = buckets[idx]->findNodeByPrefix(key + ":");
    if (!n) {
        return "EMPTY";
    }
    return n->data.substr(key.length() + 1);
}

// цепочки: удаление
void HashTable::chainDel(const string& rawKey) {
    const auto key = encodeKey(rawKey);
    int idx = h1(key, cap);
    DNode* n = buckets[idx]->findNodeByPrefix(key + ":");
    if (n) {
        buckets[idx]->removeNode(n);
        chainCount--;
    }
}

// Перемещаем элемент между двумя допустимыми позициями.
void HashTable::placeCuckoo(string entry) {
    int pos = h1(entry.substr(0, entry.find(':')), cuckoo.size());
    for (int kick = 0; kick < 32; ++kick) {
        entry.swap(cuckoo[pos]);
        if (entry.empty()) return;
        ++cuckooCollisions;
        const string key = entry.substr(0, entry.find(':'));
        const int first = h1(key, cuckoo.size());
        const int second = h2(key, cuckoo.size());
        pos = pos == first ? second : first;
    }
    overflow.push_back(std::move(entry));
}

void HashTable::cuckooRehash() {
    std::vector<string> larger(cuckoo.size() * 2);
    larger.swap(cuckoo);
    auto pending = std::move(overflow);
    overflow.clear();
    for (auto& entry : larger) {
        if (!entry.empty()) placeCuckoo(std::move(entry));
    }
    for (auto& entry : pending) placeCuckoo(std::move(entry));
}

string* HashTable::findCuckoo(const string& key) {
    const string prefix = key + ":";
    for (const auto pos : {h1(key, cuckoo.size()), h2(key, cuckoo.size())}) {
        if (cuckoo[pos].compare(0, prefix.size(), prefix) == 0) return &cuckoo[pos];
    }
    for (auto& entry : overflow) {
        if (entry.compare(0, prefix.size(), prefix) == 0) return &entry;
    }
    return nullptr;
}

bool HashTable::cuckooPut(const string& rawKey, const string& val) {
    const auto key = encodeKey(rawKey);
    const string entry = key + ":" + val;
    if (auto* existing = findCuckoo(key)) {
        *existing = entry;
        return true;
    }
    if (static_cast<std::size_t>(cuckooCount) >= cuckoo.size() / 2 &&
        cuckoo.size() < maxCapacity) {
        cuckooRehash();
    }
    placeCuckoo(entry);
    ++cuckooCount;
    return true;
}

string HashTable::cuckooGet(const string& rawKey) {
    const auto key = encodeKey(rawKey);
    const auto* entry = findCuckoo(key);
    return entry ? entry->substr(key.size() + 1) : "EMPTY";
}

// эмпирический анализ
void HashTable::analyze() {
    cout << "=== Chains ===" << endl;
    cout << "Count=" << chainCount << " Collisions=" << chainCollisions << endl;
    cout << "Method: separate chaining (each bucket stores a DList)." << endl;
    cout << "Average: O(1 + load factor), worst: O(n)." << endl;
    cout << "Pros: simple insertion/deletion, load factor can exceed 1." << endl;
    cout << "Cons: extra memory for nodes, linear search inside a bucket." << endl;
    cout << "=== Cuckoo ===" << endl;
    cout << "Count=" << cuckooCount << " Collisions=" << cuckooCollisions << endl;
    cout << "Method: cuckoo hashing (a key can occupy one of two hash positions)." << endl;
    cout << "Lookup checks two positions and the collision overflow." << endl;
    cout << "Rehash redistributes entries when the table grows." << endl;
    cout << "Overflow stores entries left after the displacement limit." << endl;

    // Небольшой эмпирический тест на одинаковом наборе ключей.
    const int testCount = 1000;
    HashTable chainTest(64);
    HashTable cuckooTest(64);
    auto startChain = chrono::steady_clock::now();
    for (int i = 0; i < testCount; ++i) {
        string key = "test_key_" + to_string(i);
        chainTest.chainPut(key, "value");
    }
    for (int i = 0; i < testCount; ++i) {
        chainTest.chainGet("test_key_" + to_string(i));
    }
    auto endChain = chrono::steady_clock::now();

    auto startCuckoo = chrono::steady_clock::now();
    for (int i = 0; i < testCount; ++i) {
        string key = "test_key_" + to_string(i);
        cuckooTest.cuckooPut(key, "value");
    }
    for (int i = 0; i < testCount; ++i) {
        cuckooTest.cuckooGet("test_key_" + to_string(i));
    }
    auto endCuckoo = chrono::steady_clock::now();

    long long chainTime = chrono::duration_cast<chrono::microseconds>(endChain - startChain).count();
    long long cuckooTime = chrono::duration_cast<chrono::microseconds>(endCuckoo - startCuckoo).count();
    cout << "=== Empirical test (" << testCount << " insertions + " << testCount << " lookups) ===" << endl;
    cout << "Chains: " << chainTime << " us, collisions=" << chainTest.chainCollisions << endl;
    cout << "Cuckoo: " << cuckooTime << " us, collisions=" << cuckooTest.cuckooCollisions << endl;
    cout << "Note: time depends on the computer and current system load." << endl;
}

// собрать рёбра с префиксом
void HashTable::collectEdges(const string& prefix, DList& out) {
    for (int i = 0; i < cap; ++i) {
        buckets[i]->collectByPrefix(encodeKey(prefix), out);
    }
}

// выводим
void HashTable::print() {
    cout << "HashTable ready" << endl;
}

// команди
void HashTable::execute(const string& cmd, const TokenList& tokens) {
    if (cmd == "HT_PUT") {
        if (tokens.size() < 3) return;
        chainPut(tokens[1], tokens[2]);
    } else if (cmd == "HT_GET") {
        if (tokens.size() < 2) return;
        cout << chainGet(tokens[1]) << endl;
    } else if (cmd == "HT_DEL") {
        if (tokens.size() < 2) return;
        chainDel(tokens[1]);
    } else if (cmd == "CK_PUT") {
        if (tokens.size() < 3) return;
        cuckooPut(tokens[1], tokens[2]);
    } else if (cmd == "CK_GET") {
        if (tokens.size() < 2) return;
        cout << cuckooGet(tokens[1]) << endl;
    } else if (cmd == "HT_ANALYZE") {
        analyze();
    }
}

void HashTable::save(ostream& out) const {
    out << "HT2 " << cap << ' ' << cuckoo.size() << ' '
        << chainCollisions << ' ' << cuckooCollisions << '\n';
    for (const auto& bucket : buckets) {
        for (const auto* node = bucket->getHead(); node; node = node->next) {
            out << 'C' << ' ' << std::quoted(node->data) << '\n';
        }
    }
    for (std::size_t i = 0; i < cuckoo.size(); ++i) {
        if (!cuckoo[i].empty()) out << 'K' << ' ' << i << ' ' << std::quoted(cuckoo[i]) << '\n';
    }
    for (const auto& entry : overflow) out << 'O' << ' ' << std::quoted(entry) << '\n';
}

void HashTable::load(istream& in) {
    string magic;
    int capacity, slots, chains, kicks;
    if (!(in >> magic >> capacity >> slots >> chains >> kicks) || magic != "HT2" ||
        slots < initialCuckooCapacity || slots > maxCapacity || chains < 0 || kicks < 0) {
        throw std::runtime_error("invalid hash snapshot header");
    }
    HashTable restored(capacity);
    restored.cuckoo.resize(slots);
    char section;
    while (in >> section) {
        int pos = 0;
        string entry;
        if ((section == 'K' && !(in >> pos)) || !(in >> std::quoted(entry))) {
            throw std::runtime_error("invalid hash snapshot entry");
        }
        const auto separator = entry.find(':');
        if (separator == string::npos) throw std::runtime_error("missing hash entry separator");
        const auto key = entry.substr(0, separator);
        if (section == 'C') {
            auto& bucket = restored.buckets[h1(key, capacity)];
            if (bucket->findNodeByPrefix(key + ":")) throw std::runtime_error("duplicate chain key");
            bucket->insertTail(entry);
            ++restored.chainCount;
        } else if (section == 'O' && !restored.findCuckoo(key)) {
            restored.overflow.push_back(entry);
            ++restored.cuckooCount;
        } else if (section == 'K' && (pos == h1(key, slots) || pos == h2(key, slots)) &&
                   restored.cuckoo[pos].empty() && !restored.findCuckoo(key)) {
            restored.cuckoo[pos] = entry;
            ++restored.cuckooCount;
        } else {
            throw std::runtime_error("invalid hash snapshot position");
        }
    }
    if (in.bad() || !in.eof()) throw std::runtime_error("failed to read hash snapshot");
    restored.chainCollisions = chains;
    restored.cuckooCollisions = kicks;
    swap(restored);
}

// тип
char HashTable::getType() const {
    return '6';
}