#ifndef SLIST_H
#define SLIST_H

#include "node.h"
#include "istructure.h"
#include <iostream>
using namespace std;

class SList : public IStructure {
private:
    Node* head;
    Node* tail;

public:
    SList();
    ~SList() override;
    SList(const SList&) = delete;
    SList& operator=(const SList&) = delete;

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
};

#endif