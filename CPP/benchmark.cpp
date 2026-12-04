#include <chrono>
#include <iostream>
#include <string>

#include "structures/array.h"
#include "structures/queue.h"
#include "structures/stack.h"

int main() {
    constexpr int N = 100000;

    // замер времени выполнения
    auto run = [](const char* name, auto operation) {
        auto start = std::chrono::steady_clock::now();
        operation();
        auto finish = std::chrono::steady_clock::now();

        double elapsed = std::chrono::duration<double, std::milli>(
            finish - start
        ).count();

        std::cout << name << ": " << elapsed << " ms" << std::endl;
    };

    // проверка массива
    run("Array append/read", [] {
        Array array;

        for (int i = 0; i < N; ++i) {
            array.insertEnd(std::to_string(i));
        }

        for (int i = 0; i < N; ++i) {
            (void)array.get(i);
        }
    });

    // проверка стека
    run("Stack push/pop", [] {
        Stack stack;

        for (int i = 0; i < N; ++i) {
            stack.insert(std::to_string(i));
        }

        for (int i = 0; i < N; ++i) {
            (void)stack.remove();
        }
    });

    // проверка очереди
    run("Queue enqueue/dequeue", [] {
        Queue queue;

        for (int i = 0; i < N; ++i) {
            queue.insert(std::to_string(i));
        }

        for (int i = 0; i < N; ++i) {
            (void)queue.remove();
        }
    });

    return 0;
}
