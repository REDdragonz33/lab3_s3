#ifndef QUEUE_H
#define QUEUE_H

#include "node.h"
#include "istructure.h"
#include <iostream>
using namespace std;

class Queue : public IStructure {
private:
    Node* head;
    Node* tail;

public:
    Queue();
    ~Queue() override;
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    void insert(const string& val);
    string remove();
    void print() override;
    void execute(const string& cmd, const TokenList& tokens) override;
    void save(ostream& out) const override;
    void load(istream& in) override;
    char getType() const override;
};

#endif