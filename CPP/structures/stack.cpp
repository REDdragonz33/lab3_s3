#include "stack.h"
#include "text_snapshot.h"


// конструктор
Stack::Stack() : head(nullptr) {}


// деструктор
Stack::~Stack() {
    while (head != nullptr) {
        Node* temp = head;
        head = head->next;
        delete temp;
    }
}

// вставка
void Stack::insert(const string& val) {
    Node* newNode = new Node(val, head);
    head = newNode;
}

// удаление
string Stack::remove() {
    if (head == nullptr) {
        return "EMPTY";
    }
    Node* temp = head;
    string val = temp->data;
    head = head->next;
    delete temp;
    return val;
}

// чтение
void Stack::print() {
    Node* current = head;
    cout << "Stack (top -> bottom): ";
    while (current != nullptr) {
        cout << current->data << " ";
        current = current->next;
    }
    cout << endl;
}

void Stack::execute(const string& cmd, const TokenList& tokens) {
    if (cmd == "SPUSH") {
        if (tokens.size() < 3) { cout << "SPUSH: missing value" << endl; return; }
        insert(tokens[2]);
    } else if (cmd == "SPOP") {
        cout << remove() << endl;
    }
}

void Stack::save(ostream& out) const {
    Node* cur = head;
    int count = 0;
    while (cur) { count++; cur = cur->next; }
    out << "Q1 " << count;
    cur = head;
    while (cur) { out << " " << std::quoted(cur->data); cur = cur->next; }
}

void Stack::load(istream& in) {
    auto values = snapshot::readValues<string>(in);
    Stack restored;
    for (auto it = values.rbegin(); it != values.rend(); ++it) restored.insert(*it);
    std::swap(head, restored.head);
}

char Stack::getType() const { 
    return 'S'; 
}