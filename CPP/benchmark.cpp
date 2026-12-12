#include <chrono>
#include <iostream>
#include <sstream>
#include <string>

#include "structures/array.h"
#include "structures/slist.h"
#include "structures/dlist.h"
#include "structures/stack.h"
#include "structures/queue.h"
#include "structures/tree.h"
#include "structures/z6_v2_vv1_doublehash.h"

namespace {
constexpr int N = 5000;

template <typename Operation>
void runBenchmark(const char* name, Operation operation) {
    auto start = std::chrono::steady_clock::now();

    operation();

    auto finish = std::chrono::steady_clock::now();

    double elapsed =
        std::chrono::duration<double, std::milli>(
            finish - start
        ).count();

    std::cout << name << ": "
              << elapsed << " ms\n";
}
}

int main() {

    // 1. Массив
    runBenchmark("Array append/read", [] {
        Array array;

        for (int i = 0; i < N; ++i)
            array.insertEnd(std::to_string(i));

        for (int i = 0; i < N; ++i)
            (void)array.get(i);
    });

    // 2. Односвязный список
    runBenchmark("Singly linked list insert/remove", [] {
        SList list;

        for (int i = 0; i < N; ++i)
            list.insertTail(std::to_string(i));

        for (int i = 0; i < N; ++i)
            list.remove(std::to_string(i));
    });

    // 3. Двусвязный список
    runBenchmark("Doubly linked list insert/search", [] {
        DList list;

        for (int i = 0; i < N; ++i)
            list.insertTail(std::to_string(i));

        for (int i = 0; i < N; ++i)
            (void)list.contains(std::to_string(i));
    });

    // 4. Стек
    runBenchmark("Stack push/pop", [] {
        Stack stack;

        for (int i = 0; i < N; ++i)
            stack.insert(std::to_string(i));

        for (int i = 0; i < N; ++i)
            (void)stack.remove();
    });

    // 5. Очередь
    runBenchmark("Queue enqueue/dequeue", [] {
        Queue queue;

        for (int i = 0; i < N; ++i)
            queue.insert(std::to_string(i));

        for (int i = 0; i < N; ++i)
            (void)queue.remove();
    });

    // 6. Бинарное дерево
    runBenchmark("Complete binary tree insert/search", [] {
        CompleteTree tree;

        std::ostringstream sink;
        std::streambuf* old = std::cout.rdbuf(sink.rdbuf());

        for (int i = 0; i < N; ++i)
            tree.insert(i);

        std::cout.rdbuf(old);

        for (int i = 0; i < N; ++i)
            (void)tree.search(i);
    });

    // 7. Хеш-таблица: метод цепочек
    runBenchmark("Hash table separate chaining put/get", [] {
        HashTable table(256);

        for (int i = 0; i < N; ++i) {
            std::string key = std::to_string(i);
            table.chainPut(key, key);
        }

        for (int i = 0; i < N; ++i)
            (void)table.chainGet(std::to_string(i));
    });

    // 8. Хеш-таблица: кукушкино хеширование
    runBenchmark("Hash table cuckoo hashing put/get", [] {
        HashTable table(256);

        for (int i = 0; i < N; ++i) {
            std::string key = std::to_string(i);
            (void)table.cuckooPut(key, key);
        }

        for (int i = 0; i < N; ++i)
            (void)table.cuckooGet(std::to_string(i));
    });

    return 0;
}