#ifndef Z6_V2_VV1_DOUBLEHASH_H
#define Z6_V2_VV1_DOUBLEHASH_H
#include "istructure.h"
#include "dlist.h"
#include <memory>
#include <string>
#include <vector>
using namespace std;

class HashTable : public IStructure {
private:
    std::vector<std::unique_ptr<DList>> buckets;
    int cap;
    int chainCollisions = 0;
    int chainCount = 0;
    std::vector<string> cuckoo;
    std::vector<string> overflow;
    int cuckooCount = 0;
    int cuckooCollisions = 0;
    int h1(const string& key, int size) const;
    int h2(const string& key, int size) const;
    void placeCuckoo(string entry);
    string* findCuckoo(const string& key);
    void cuckooRehash();
    void swap(HashTable& other) noexcept;
public:
    explicit HashTable(int cap = 16);
    HashTable(const HashTable& other);
    HashTable& operator=(const HashTable& other);
    void chainPut(const string& key, const string& val);
    string chainGet(const string& key);
    void chainDel(const string& key);
    bool cuckooPut(const string& key, const string& val);
    string cuckooGet(const string& key);
    void analyze();
    void collectEdges(const string& prefix, DList& out);
    void print() override;
    void execute(const string& cmd, const TokenList& tokens) override;
    void save(ostream& out) const override;
    void load(istream& in) override;
    char getType() const override;
};
#endif