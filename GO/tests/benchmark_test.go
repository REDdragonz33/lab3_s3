package structures_test

import (
	"lab2_go/structures"
	"strconv"
	"testing"
)

func BenchmarkArrayAppendGet(b *testing.B) {
	for n := 0; n < b.N; n++ {
		var a structures.Array
		for i := 0; i < 1000; i++ {
			a.InsertEnd(strconv.Itoa(i))
		}
		for i := 0; i < a.Length(); i++ {
			_ = a.Get(i)
		}
	}
}
func BenchmarkStackPushPop(b *testing.B) {
	for n := 0; n < b.N; n++ {
		var s structures.Stack
		for i := 0; i < 1000; i++ {
			s.Insert(strconv.Itoa(i))
		}
		for i := 0; i < 1000; i++ {
			_ = s.Remove()
		}
	}
}
func BenchmarkQueueInsertRemove(b *testing.B) {
	for n := 0; n < b.N; n++ {
		var q structures.Queue
		for i := 0; i < 1000; i++ {
			q.Insert(strconv.Itoa(i))
		}
		for i := 0; i < 1000; i++ {
			_ = q.Remove()
		}
	}
}
