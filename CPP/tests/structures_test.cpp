#include <gtest/gtest.h>
#include <iostream>
#include <sstream>
#include <string>

#include "binary_serialization.h"
#include "structures/array.h"
#include "structures/dlist.h"
#include "structures/queue.h"
#include "structures/slist.h"
#include "structures/stack.h"
#include "structures/tree.h"
#include "structures/z6_v2_vv1_doublehash.h"

namespace {
// получение обычного представления структуры
template <class T>
std::string snap(const T& value) {
    std::ostringstream stream;
    value.save(stream);
    return stream.str();
}

// проверка сохранения и загрузки структуры
void roundTrip(IStructure& source, IStructure& destination) {
    std::stringstream stream(std::ios::in | std::ios::out | std::ios::binary);

    saveBinary(source, stream);
    stream.seekg(0);
    loadBinary(destination, stream);
}



} // namespace

TEST(Structures, ArrayOperationsAndBounds) {
        Array array;
        array.insertEnd("a");
        array.insertAt(0, "b");

        ASSERT_TRUE(array.length() == 2);
        ASSERT_TRUE(array.get(0) == "b");

        array.set(1, "c");
        ASSERT_TRUE(array.get(1) == "c");

        array.removeAt(0);
        ASSERT_TRUE(array.length() == 1);
        ASSERT_TRUE(array.get(9) == "ERROR");
    }

TEST(Structures, ArrayBinaryRoundTrip) {
        Array source;
        Array destination;

        source.insertEnd("alpha");
        source.insertEnd("beta");
        roundTrip(source, destination);

        ASSERT_TRUE(snap(source) == snap(destination));
    }

TEST(Structures, SinglyLinkedListOperations) {
        SList list;
        list.insertHead("b");
        list.insertHead("a");
        list.insertTail("d");
        list.insertAfter("b", "c");
        list.insertBefore("d", "x");
        list.removeAfter("b");
        list.removeBefore("d");
        list.remove("a");

        std::stringstream stream;
        list.save(stream);

        SList copy;
        copy.load(stream);
        ASSERT_TRUE(snap(list) == snap(copy));
    }

TEST(Structures, DoublyLinkedListOperations) {
        DList list;
        list.insertHead("b");
        list.insertHead("a");
        list.insertTail("d");
        list.insertAfter("b", "c");
        list.insertBefore("d", "x");

        ASSERT_TRUE(list.contains("x"));
        ASSERT_TRUE(list.getSize() == 5);

        list.removeAfter("b");
        list.removeBefore("d");
        list.remove("a");

        ASSERT_TRUE(!list.contains("a"));
        list.clear();
        ASSERT_TRUE(list.getSize() == 0);
    }

TEST(Structures, DoublyLinkedListBinaryRoundTrip) {
        DList source;
        DList destination;

        source.insertTail("one");
        source.insertTail("two");
        roundTrip(source, destination);

        ASSERT_TRUE(snap(source) == snap(destination));
    }

TEST(Structures, QueueFIFOAndEmpty) {
        Queue queue;
        queue.insert("first");
        queue.insert("second");

        ASSERT_TRUE(queue.remove() == "first");
        ASSERT_TRUE(queue.remove() == "second");
        ASSERT_TRUE(queue.remove() == "EMPTY");
    }

TEST(Structures, QueueBinaryRoundTrip) {
        Queue source;
        Queue destination;

        source.insert("x");
        source.insert("y");
        roundTrip(source, destination);

        ASSERT_TRUE(snap(source) == snap(destination));
    }

TEST(Structures, StackLIFOAndEmpty) {
        Stack stack;
        stack.insert("bottom");
        stack.insert("top");

        ASSERT_TRUE(stack.remove() == "top");
        ASSERT_TRUE(stack.remove() == "bottom");
        ASSERT_TRUE(stack.remove() == "EMPTY");
    }

TEST(Structures, StackBinaryRoundTrip) {
        Stack source;
        Stack destination;

        source.insert("x");
        source.insert("y");
        roundTrip(source, destination);

        ASSERT_TRUE(snap(source) == snap(destination));
    }

TEST(Structures, CompleteTreeSearchAndInsert) {
        CompleteTree tree;
        tree.insert(10);
        tree.insert(20);
        tree.insert(30);
        tree.insert(40);

        ASSERT_TRUE(tree.search(10));
        ASSERT_TRUE(tree.search(40));
        ASSERT_TRUE(!tree.search(99));
    }

TEST(Structures, CompleteTreeBinaryRoundTrip) {
        CompleteTree source;
        CompleteTree destination;

        source.insert(5);
        source.insert(3);
        source.insert(8);
        roundTrip(source, destination);

        ASSERT_TRUE(snap(source) == snap(destination));
    }

TEST(Structures, StructureCommandAPIsAndTypeTags) {
        Array array;
        TokenList arrayTokens;
        arrayTokens.push_back("MPUSH");
        arrayTokens.push_back("unused");
        arrayTokens.push_back("a");
        array.execute("MPUSH", arrayTokens);

        ASSERT_TRUE(array.length() == 1);
        ASSERT_TRUE(array.getType() == 'M');

        std::stringstream arrayStream;
        array.save(arrayStream);
        Array arrayCopy;
        arrayCopy.load(arrayStream);
        ASSERT_TRUE(snap(array) == snap(arrayCopy));
        array.print();

        SList slist;
        TokenList slistTokens;
        slistTokens.push_back("FPUSH");
        slistTokens.push_back("unused");
        slistTokens.push_back("TAIL");
        slistTokens.push_back("x");
        slist.execute("FPUSH", slistTokens);

        ASSERT_TRUE(slist.getType() == 'F');

        std::stringstream slistStream;
        slist.save(slistStream);
        SList slistCopy;
        slistCopy.load(slistStream);
        ASSERT_TRUE(snap(slist) == snap(slistCopy));
        slist.print();

        DList dlist;
        dlist.insertTail("edge");
        ASSERT_TRUE(dlist.getHead() != nullptr);
        ASSERT_TRUE(dlist.findNodeByPrefix("ed") != nullptr);

        DList collected;
        dlist.collectByPrefix("e", collected);
        ASSERT_TRUE(collected.getSize() == 1);
        ASSERT_TRUE(dlist.removeTail() == "edge");
        ASSERT_TRUE(dlist.removeTail() == "EMPTY");
        ASSERT_TRUE(dlist.getType() == 'L');

        Queue queue;
        TokenList queueTokens;
        queueTokens.push_back("QPUSH");
        queueTokens.push_back("unused");
        queueTokens.push_back("q");
        queue.execute("QPUSH", queueTokens);
        ASSERT_TRUE(queue.getType() == 'Q');

        std::stringstream queueStream;
        queue.save(queueStream);
        Queue queueCopy;
        queueCopy.load(queueStream);
        ASSERT_TRUE(snap(queue) == snap(queueCopy));
        queue.print();

        Stack stack;
        TokenList stackTokens;
        stackTokens.push_back("SPUSH");
        stackTokens.push_back("unused");
        stackTokens.push_back("k");
        stack.execute("SPUSH", stackTokens);
        ASSERT_TRUE(stack.getType() == 'S');

        std::stringstream stackStream;
        stack.save(stackStream);
        Stack stackCopy;
        stackCopy.load(stackStream);
        ASSERT_TRUE(snap(stack) == snap(stackCopy));
        stack.print();

        CompleteTree tree;
        TokenList treeTokens;
        treeTokens.push_back("TINSERT");
        treeTokens.push_back("unused");
        treeTokens.push_back("9");
        tree.execute("TINSERT", treeTokens);
        ASSERT_TRUE(tree.getType() == 'T');
        tree.check();

        std::stringstream treeStream;
        tree.save(treeStream);
        CompleteTree treeCopy;
        treeCopy.load(treeStream);
        ASSERT_TRUE(snap(tree) == snap(treeCopy));
        tree.print();
    }

TEST(Structures, TokenListGrowthCopyAndAssignment) {
        TokenList source;

        for (int i = 0; i < 20; ++i) {
            source.push_back(std::to_string(i));
        }

        ASSERT_TRUE(source.size() == 20);

        TokenList copy = source;
        ASSERT_TRUE(copy[19] == "19");

        TokenList assigned;
        assigned = copy;
        ASSERT_TRUE(assigned[0] == "0");
        ASSERT_TRUE(!assigned.empty());
    }

TEST(Structures, LinkedListCommandDeletionAndEdgeCases) {
        SList slist;
        slist.insertTail("a");
        slist.insertTail("b");
        slist.removeAfter("a");
        slist.removeBefore("b");
        slist.remove("b");
        slist.removeAfter("missing");
        slist.removeBefore("missing");
        ASSERT_TRUE(slist.getType() == 'F');

        DList dlist;
        dlist.insertTail("a");
        dlist.insertTail("b");
        dlist.removeAfter("a");
        dlist.removeBefore("b");
        dlist.remove("b");
        dlist.removeAfter("missing");
        dlist.removeBefore("missing");
        ASSERT_TRUE(dlist.getSize() == 1);

        DList output;
        dlist.collectByPrefix("z", output);
        ASSERT_TRUE(output.getSize() == 0);
    }

TEST(Structures, AllStructureCommandBranches) {
        Array array;
        TokenList arrayPush;
        arrayPush.push_back("M");
        arrayPush.push_back("unused");
        arrayPush.push_back("v");
        array.execute("MPUSH", arrayPush);

        TokenList arrayIndex;
        arrayIndex.push_back("MDEL");
        arrayIndex.push_back("unused");
        arrayIndex.push_back("0");
        array.execute("MGET", arrayIndex);

        TokenList arraySet;
        arraySet.push_back("MSET");
        arraySet.push_back("unused");
        arraySet.push_back("0");
        arraySet.push_back("w");
        array.execute("MSET", arraySet);
        array.execute("MLEN", arrayIndex);
        array.execute("MDEL", arrayIndex);

        SList slist;
        TokenList slistHead;
        slistHead.push_back("FPUSH");
        slistHead.push_back("unused");
        slistHead.push_back("HEAD");
        slistHead.push_back("a");
        slist.execute("FPUSH", slistHead);

        TokenList slistTail;
        slistTail.push_back("FPUSH");
        slistTail.push_back("unused");
        slistTail.push_back("TAIL");
        slistTail.push_back("b");
        slist.execute("FPUSH", slistTail);

        TokenList slistAfter;
        slistAfter.push_back("FPUSH");
        slistAfter.push_back("unused");
        slistAfter.push_back("AFTER");
        slistAfter.push_back("a");
        slistAfter.push_back("c");
        slist.execute("FPUSH", slistAfter);

        TokenList slistDeleteAfter;
        slistDeleteAfter.push_back("FDEL");
        slistDeleteAfter.push_back("unused");
        slistDeleteAfter.push_back("AFTER");
        slistDeleteAfter.push_back("a");
        slist.execute("FDEL", slistDeleteAfter);

        TokenList slistDeleteBefore;
        slistDeleteBefore.push_back("FDEL");
        slistDeleteBefore.push_back("unused");
        slistDeleteBefore.push_back("BEFORE");
        slistDeleteBefore.push_back("b");
        slist.execute("FDEL", slistDeleteBefore);

        TokenList slistDelete;
        slistDelete.push_back("FDEL");
        slistDelete.push_back("unused");
        slistDelete.push_back("b");
        slist.execute("FDEL", slistDelete);

        DList dlist;
        TokenList dlistHead;
        dlistHead.push_back("LPUSH");
        dlistHead.push_back("unused");
        dlistHead.push_back("HEAD");
        dlistHead.push_back("a");
        dlist.execute("LPUSH", dlistHead);

        TokenList dlistTail;
        dlistTail.push_back("LPUSH");
        dlistTail.push_back("unused");
        dlistTail.push_back("TAIL");
        dlistTail.push_back("b");
        dlist.execute("LPUSH", dlistTail);

        TokenList dlistAfter;
        dlistAfter.push_back("LPUSH");
        dlistAfter.push_back("unused");
        dlistAfter.push_back("AFTER");
        dlistAfter.push_back("a");
        dlistAfter.push_back("c");
        dlist.execute("LPUSH", dlistAfter);

        TokenList dlistDeleteAfter;
        dlistDeleteAfter.push_back("LDEL");
        dlistDeleteAfter.push_back("unused");
        dlistDeleteAfter.push_back("AFTER");
        dlistDeleteAfter.push_back("a");
        dlist.execute("LDEL", dlistDeleteAfter);

        TokenList dlistDeleteBefore;
        dlistDeleteBefore.push_back("LDEL");
        dlistDeleteBefore.push_back("unused");
        dlistDeleteBefore.push_back("BEFORE");
        dlistDeleteBefore.push_back("b");
        dlist.execute("LDEL", dlistDeleteBefore);

        TokenList dlistDelete;
        dlistDelete.push_back("LDEL");
        dlistDelete.push_back("unused");
        dlistDelete.push_back("b");
        dlist.execute("LDEL", dlistDelete);

        Queue queue;
        TokenList queueTokens;
        queueTokens.push_back("QPUSH");
        queueTokens.push_back("unused");
        queueTokens.push_back("x");
        queue.execute("QPUSH", queueTokens);
        queue.execute("QPOP", queueTokens);

        Stack stack;
        TokenList stackTokens;
        stackTokens.push_back("SPUSH");
        stackTokens.push_back("unused");
        stackTokens.push_back("x");
        stack.execute("SPUSH", stackTokens);
        stack.execute("SPOP", stackTokens);

        CompleteTree tree;
        TokenList treeInsert;
        treeInsert.push_back("TINSERT");
        treeInsert.push_back("unused");
        treeInsert.push_back("4");
        tree.execute("TINSERT", treeInsert);

        TokenList treeGet;
        treeGet.push_back("TGET");
        treeGet.push_back("unused");
        treeGet.push_back("4");
        tree.execute("TGET", treeGet);
        tree.execute("TCHECK", treeGet);
    }

TEST(HashTable, HashTableDeepCopyConstructorAndAssignment) {
        HashTable original(8);
        original.chainPut("alpha", "one");
        original.cuckooPut("beta", "two");

        HashTable copied(original);
        ASSERT_TRUE(copied.chainGet("alpha") == "one");
        ASSERT_TRUE(copied.cuckooGet("beta") == "two");

        copied.chainPut("alpha", "changed");
        ASSERT_TRUE(original.chainGet("alpha") == "one");

        HashTable assigned(4);
        assigned = original;
        ASSERT_TRUE(assigned.chainGet("alpha") == "one");

        assigned.chainDel("alpha");
        ASSERT_TRUE(original.chainGet("alpha") == "one");

        assigned = assigned;
        ASSERT_TRUE(assigned.cuckooGet("beta") == "two");
    }

TEST(HashTable, Lab2HashTableChainingAndCuckooHashing) {
        HashTable table(8);
        table.chainPut("name", "alice");
        ASSERT_TRUE(table.chainGet("name") == "alice");

        table.chainPut("name", "bob");
        ASSERT_TRUE(table.chainGet("name") == "bob");
        ASSERT_TRUE(table.chainGet("missing") == "EMPTY");

        table.chainDel("name");
        ASSERT_TRUE(table.chainGet("name") == "EMPTY");
        ASSERT_TRUE(table.cuckooPut("city", "Moscow"));
        ASSERT_TRUE(table.cuckooGet("city") == "Moscow");
        ASSERT_TRUE(table.cuckooGet("absent") == "EMPTY");

        for (int i = 0; i < 80; ++i) {
            std::string key = "key" + std::to_string(i);
            table.chainPut(key, "v");
            table.cuckooPut(key, "v");
        }

        ASSERT_TRUE(table.chainGet("key10") == "v");
        ASSERT_TRUE(table.cuckooGet("key10") == "v");

        DList edges;
        table.collectEdges("key", edges);
        ASSERT_TRUE(edges.getSize() > 0);

        TokenList command;
        command.push_back("HT_PUT");
        command.push_back("cmd");
        command.push_back("value");
        table.execute("HT_PUT", command);
        table.execute("HT_DEL", command);
        table.execute("HT_ANALYZE", command);

        std::stringstream stream;
        table.save(stream);

        HashTable loaded(8);
        loaded.load(stream);
        ASSERT_TRUE(table.getType() == '6');
        table.print();
    }

TEST(Structures, InvalidIndicesAndRemainingListBranches) {
        Array array;
        array.insertEnd("v");
        array.insertAt(-1, "bad");
        array.insertAt(5, "bad");
        array.removeAt(-1);
        array.removeAt(5);
        array.set(-1, "bad");
        array.set(5, "bad");

        TokenList insert;
        insert.push_back("MPUSH");
        insert.push_back("unused");
        insert.push_back("0");
        insert.push_back("inserted");
        array.execute("MPUSH", insert);
        ASSERT_TRUE(array.get(0) == "inserted");

        SList slist;
        slist.insertTail("a");
        slist.insertTail("b");
        slist.removeAfter("a");
        slist.insertBefore("a", "head");
        slist.insertBefore("b", "mid");
        slist.removeBefore("b");
        slist.remove("head");
        slist.print();

        TokenList slistBefore;
        slistBefore.push_back("FPUSH");
        slistBefore.push_back("unused");
        slistBefore.push_back("BEFORE");
        slistBefore.push_back("b");
        slistBefore.push_back("before");
        slist.execute("FPUSH", slistBefore);

        TokenList slistDelete;
        slistDelete.push_back("FDEL");
        slistDelete.push_back("unused");
        slistDelete.push_back("missing");
        slist.execute("FDEL", slistDelete);
        slist.execute("FGET", slistDelete);

        DList dlist;
        dlist.insertHead("a");
        dlist.insertTail("b");
        dlist.insertBefore("a", "start");
        dlist.insertAfter("b", "end");
        dlist.print();

        TokenList dlistBefore;
        dlistBefore.push_back("LPUSH");
        dlistBefore.push_back("unused");
        dlistBefore.push_back("BEFORE");
        dlistBefore.push_back("b");
        dlistBefore.push_back("mid");
        dlist.execute("LPUSH", dlistBefore);

        TokenList dlistDelete;
        dlistDelete.push_back("LDEL");
        dlistDelete.push_back("unused");
        dlistDelete.push_back("missing");
        dlist.execute("LDEL", dlistDelete);
    }

TEST(Structures, SerializationRejectsInvalidBinaryHeader) {
        Array array;
        std::stringstream stream("NOPE");
        bool thrown = false;

        try {
            loadBinary(array, stream);
        } catch (...) {
            thrown = true;
        }

        ASSERT_TRUE(thrown);
    }

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
