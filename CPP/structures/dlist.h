#ifndef DLIST_H
#define DLIST_H

#include "istructure.h"
#include <iostream>
#include <string>
using namespace std;

struct DNode {
    string data;
    DNode* prev;
    DNode* next;
    DNode(const string& val, DNode* p = nullptr, DNode* n = nullptr);
};

class DList : public IStructure {
private:
    DNode* head;
    DNode* tail;

public:
    DList();
    ~DList() override;
    DList(const DList&) = delete;
    DList& operator=(const DList&) = delete;

    void insertHead(const string& val);
    void insertTail(const string& val);
    void insertAfter(const string& target, const string& val);
    void insertBefore(const string& target, const string& val);
    void remove(const string& val);
    
    void print() override;
    void execute(const string& cmd, const TokenList& tokens) override;
    void save(ostream& out) const override;
    void load(istream& in) override;
    char getType() const override;
    void removeAfter(const string& target);
    void removeBefore(const string& target);
    bool contains(const string& val);
    string removeTail();
    int getSize() const;
    void clear();
    DNode* findNodeByPrefix(const string& prefix);
    void removeNode(DNode* node);
    void collectByPrefix(const string& prefix, DList& out);
    DNode* getHead() const;
};

#endif