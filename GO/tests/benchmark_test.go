package structures_test

import (
    "os"
    "strconv"
    "testing"

    "lab2_go/storage"
    "lab2_go/structures"
)

const benchmarkSize = 1000

// 1. Массив
func BenchmarkArrayAppendGet(b *testing.B) {
	for n := 0; n < b.N; n++ {
		array := structures.NewArray()

		for i := 0; i < benchmarkSize; i++ {
			array.InsertEnd(strconv.Itoa(i))
		}

		for i := 0; i < benchmarkSize; i++ {
			_ = array.Get(i)
		}
	}
}

// 2. Односвязный список
func BenchmarkSinglyLinkedListInsertRemove(b *testing.B) {
	for n := 0; n < b.N; n++ {
		list := structures.NewSList()

		for i := 0; i < benchmarkSize; i++ {
			list.InsertTail(strconv.Itoa(i))
		}

		for i := 0; i < benchmarkSize; i++ {
			list.Remove(strconv.Itoa(i))
		}
	}
}

// 3. Двусвязный список
func BenchmarkDoublyLinkedListInsertSearch(b *testing.B) {
	for n := 0; n < b.N; n++ {
		list := structures.NewDList()

		for i := 0; i < benchmarkSize; i++ {
			list.InsertTail(strconv.Itoa(i))
		}

		for i := 0; i < benchmarkSize; i++ {
			_ = list.Contains(strconv.Itoa(i))
		}
	}
}

// 4. Стек
func BenchmarkStackPushPop(b *testing.B) {
	for n := 0; n < b.N; n++ {
		stack := structures.NewStack()

		for i := 0; i < benchmarkSize; i++ {
			stack.Insert(strconv.Itoa(i))
		}

		for i := 0; i < benchmarkSize; i++ {
			_ = stack.Remove()
		}
	}
}

// 5. Очередь
func BenchmarkQueueInsertRemove(b *testing.B) {
	for n := 0; n < b.N; n++ {
		queue := structures.NewQueue()

		for i := 0; i < benchmarkSize; i++ {
			queue.Insert(strconv.Itoa(i))
		}

		for i := 0; i < benchmarkSize; i++ {
			_ = queue.Remove()
		}
	}
}

// 6. Бинарное дерево
func BenchmarkCompleteTreeInsertSearch(b *testing.B) {
    oldStdout := os.Stdout

    devNull, err := os.OpenFile(
        os.DevNull,
        os.O_WRONLY,
        0,
    )
    if err != nil {
        b.Fatal(err)
    }

    defer func() {
        os.Stdout = oldStdout
        devNull.Close()
    }()

    os.Stdout = devNull

    for n := 0; n < b.N; n++ {
        tree := structures.NewCompleteTree()

        for i := 0; i < benchmarkSize; i++ {
            tree.Insert(i)
        }

        for i := 0; i < benchmarkSize; i++ {
            _ = tree.Search(i)
        }
    }
}

// 7. Хеш-таблица: метод цепочек
func BenchmarkHashTableSeparateChainingPutGet(b *testing.B) {
	for n := 0; n < b.N; n++ {
		table, err := storage.NewHashTable(256)

		if err != nil {
			b.Fatal(err)
		}

		for i := 0; i < benchmarkSize; i++ {
			key := strconv.Itoa(i)
			table.ChainPut(key, key)
		}

		for i := 0; i < benchmarkSize; i++ {
			_ = table.ChainGet(strconv.Itoa(i))
		}
	}
}

// 8. Хеш-таблица: кукушкино хеширование
func BenchmarkHashTableCuckooPutGet(b *testing.B) {
	for n := 0; n < b.N; n++ {
		table, err := storage.NewHashTable(256)

		if err != nil {
			b.Fatal(err)
		}

		for i := 0; i < benchmarkSize; i++ {
			key := strconv.Itoa(i)
			table.CuckooPut(key, key)
		}

		for i := 0; i < benchmarkSize; i++ {
			_ = table.CuckooGet(strconv.Itoa(i))
		}
	}
}