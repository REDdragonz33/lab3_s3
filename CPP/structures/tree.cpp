#include "tree.h"
#include "text_snapshot.h"

#include <queue>

void CompleteTree::destroyTree(TNode* node) {
    if (node == nullptr) return;
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

CompleteTree::CompleteTree() : root(nullptr), nodeCount(0) {}

CompleteTree::~CompleteTree() {
    destroyTree(root);
}

char CompleteTree::getType() const { return 'T'; }

//вставка по узлам
void CompleteTree::insert(int val) {
    TNode* newNode = new TNode(val);

    if (root == nullptr) {
        root = newNode;
        nodeCount++;
        cout << "Inserted " << val << endl;
        return;
    }

    nodeCount++;
    int target = nodeCount;
    int bits[32];
    int bitCount = 0;
    while (target > 1) {
        bits[bitCount++] = target % 2;
        target /= 2;
    }

    TNode* current = root;
    for (int i = bitCount - 1; i >= 0; --i) {
        if (i == 0) {
            if (bits[i] == 0) current->left = newNode;
            else current->right = newNode;
        } else {
            if (bits[i] == 0) current = current->left;
            else current = current->right;
        }
    }
    cout << "Inserted " << val << endl;
}

//поиск
static bool searchRec(TNode* node, int val) {
    if (node == nullptr) return false;
    if (node->data == val) return true;
    return searchRec(node->left, val) || searchRec(node->right, val);
}

bool CompleteTree::search(int val) {
    return searchRec(root, val);
}

//проверко
bool CompleteTree::isCompleteRec(TNode* node, int index, int totalNodes) {
    if (node == nullptr) return true;
    if (index >= totalNodes) return false;
    
    return isCompleteRec(node->left, 2 * index + 1, totalNodes) &&
           isCompleteRec(node->right, 2 * index + 2, totalNodes);
}

void CompleteTree::check() {
    cout << (isCompleteRec(root, 0, nodeCount) ? "TRUE" : "FALSE") << endl;
}

// Обход в ширину сохраняет порядок заполнения дерева.
template <class Visit>
static void visitLevels(const TNode* root, Visit visit) {
    if (!root) return;
    std::queue<const TNode*> nodes;
    nodes.push(root);
    while (!nodes.empty()) {
        const auto* node = nodes.front();
        nodes.pop();
        visit(node->data);
        if (node->left) nodes.push(node->left);
        if (node->right) nodes.push(node->right);
    }
}

void CompleteTree::print() {
    cout << "Tree (levels): ";
    visitLevels(root, [](int value) { cout << value << ' '; });
    cout << endl;
}

void CompleteTree::save(ostream& out) const {
    out << nodeCount;
    visitLevels(root, [&out](int value) { out << ' ' << value; });
}

void CompleteTree::load(istream& in) {
    auto values = snapshot::readValues<int>(in);
    CompleteTree restored;
    for (const auto& value : values) restored.insert(value);
    std::swap(root, restored.root);
    std::swap(nodeCount, restored.nodeCount);
}

//команди
void CompleteTree::execute(const string& cmd, const TokenList& tokens) {
    if (cmd == "TINSERT") {
        if (tokens.size() < 3) { cout << "TINSERT: missing value" << endl; return; }
        insert(stoi(tokens[2]));
    } else if (cmd == "TGET") {
        if (tokens.size() < 3) { cout << "TGET: missing value" << endl; return; }
        cout << (search(stoi(tokens[2])) ? "TRUE" : "FALSE") << endl;
    } else if (cmd == "TCHECK") {
        check();
    }
}