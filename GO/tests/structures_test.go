package structures_test

import (
	"fmt"
	"lab2_go/lab2_tasks"
	"lab2_go/structures"
	"testing"
)

func TestArrayOperations(t *testing.T) {
	a := structures.Array{}
	a.InsertEnd("a")
	a.InsertAt(0, "b")
	if a.Length() != 2 || a.Get(0) != "b" {
		t.Fatal("insert/get")
	}
	a.Set(1, "c")
	if a.Get(1) != "c" {
		t.Fatal("set")
	}
	a.RemoveAt(0)
	if a.Length() != 1 || a.Get(0) != "c" {
		t.Fatal("remove")
	}
	a.Resize(0)
	a.InsertEnd("d")
	a.RemoveAt(1)
	a.InsertEnd("e")
	if a.Length() != 2 || a.Get(0) != "c" || a.Get(1) != "e" {
		t.Fatal("append after remove")
	}
}
func TestArrayTextSerialization(t *testing.T) {
	a := structures.Array{}
	a.InsertEnd("hello")
	bts, e := structures.MarshalTextSnapshot(&a)
	if e != nil {
		t.Fatal(e)
	}
	var b structures.Array
	if e = structures.UnmarshalTextSnapshot(bts, &b); e != nil {
		t.Fatal(e)
	}
	if a.Save() != b.Save() {
		t.Fatal("round trip")
	}
}
func TestSListOperationsAndSerialization(t *testing.T) {
	a := structures.SList{}
	a.InsertHead("b")
	a.InsertHead("a")
	a.InsertTail("d")
	a.InsertAfter("b", "c")
	a.InsertBefore("d", "x")
	a.RemoveAfter("b")
	a.RemoveBefore("d")
	a.Remove("a")
	var b structures.SList
	b.Load(a.Save())
	if a.Save() != b.Save() {
		t.Fatal("round trip")
	}
}
func TestDListOperations(t *testing.T) {
	a := structures.DList{}
	a.InsertHead("b")
	a.InsertHead("a")
	a.InsertTail("d")
	a.InsertAfter("b", "c")
	a.InsertBefore("d", "x")
	if !a.Contains("x") || a.GetSize() != 5 {
		t.Fatal("insert/contains/size")
	}
	a.RemoveAfter("b")
	a.RemoveBefore("d")
	a.Remove("a")
	if a.Contains("a") {
		t.Fatal("remove")
	}
	a.Clear()
	if a.GetSize() != 0 {
		t.Fatal("clear")
	}
}
func TestDListTextSerialization(t *testing.T) {
	a := structures.DList{}
	a.InsertTail("one")
	bts, e := structures.MarshalTextSnapshot(&a)
	if e != nil {
		t.Fatal(e)
	}
	var b structures.DList
	if e = structures.UnmarshalTextSnapshot(bts, &b); e != nil {
		t.Fatal(e)
	}
	if a.Save() != b.Save() {
		t.Fatal("round trip")
	}
}
func TestQueueFIFO(t *testing.T) {
	q := structures.Queue{}
	q.Insert("first")
	q.Insert("second")
	if q.Remove() != "first" || q.Remove() != "second" {
		t.Fatal("FIFO order")
	}
	if q.Remove() != "EMPTY" {
		t.Fatal("empty queue")
	}
}
func TestQueueTextSerialization(t *testing.T) {
	q := structures.Queue{}
	q.Insert("q")
	data, e := structures.MarshalTextSnapshot(&q)
	if e != nil {
		t.Fatal(e)
	}
	var copy structures.Queue
	if e = structures.UnmarshalTextSnapshot(data, &copy); e != nil {
		t.Fatal(e)
	}
	if q.Save() != copy.Save() {
		t.Fatal("round trip")
	}
}
func TestStackLIFO(t *testing.T) {
	s := structures.Stack{}
	s.Insert("bottom")
	s.Insert("top")
	if s.Remove() != "top" || s.Remove() != "bottom" {
		t.Fatal("LIFO order")
	}
	if s.Remove() != "EMPTY" {
		t.Fatal("empty stack")
	}
}
func TestStackTextSerialization(t *testing.T) {
	s := structures.Stack{}
	s.Insert("s")
	data, e := structures.MarshalTextSnapshot(&s)
	if e != nil {
		t.Fatal(e)
	}
	var copy structures.Stack
	if e = structures.UnmarshalTextSnapshot(data, &copy); e != nil {
		t.Fatal(e)
	}
	if s.Save() != copy.Save() {
		t.Fatal("round trip")
	}
}
func TestCompleteTree(t *testing.T) {
	tr := structures.NewCompleteTree()
	tr.Insert(10)
	tr.Insert(20)
	tr.Insert(30)
	if !tr.Search(10) || !tr.Search(30) || tr.Search(99) {
		t.Fatal("search")
	}
	data, e := structures.MarshalTextSnapshot(tr)
	if e != nil {
		t.Fatal(e)
	}
	copy := structures.NewCompleteTree()
	if e = structures.UnmarshalTextSnapshot(data, copy); e != nil {
		t.Fatal(e)
	}
	if tr.Save() != copy.Save() {
		t.Fatal("tree round trip")
	}
}
func TestInvalidTextSnapshot(t *testing.T) {
	var a structures.Array
	if structures.UnmarshalTextSnapshot([]byte("not-json"), &a) == nil {
		t.Fatal("expected decoding error")
	}
}

func TestCommandInterfacesAndTypes(t *testing.T) {
	a := structures.NewArray()
	a.Execute("MPUSH", structures.TokenList{"MPUSH", "", "one"})
	a.Execute("MPUSH", structures.TokenList{"MPUSH", "", "0", "zero"})
	a.Execute("MSET", structures.TokenList{"MSET", "", "1", "updated"})
	a.Execute("MGET", structures.TokenList{"MGET", "", "1"})
	a.Execute("MLEN", structures.TokenList{"MLEN"})
	a.Execute("MDEL", structures.TokenList{"MDEL", "", "0"})
	a.Execute("MGET", structures.TokenList{"MGET"})
	a.Print()
	if a.GetType() != 'M' {
		t.Fatal("array type")
	}
	s := structures.NewSList()
	s.Execute("FPUSH", structures.TokenList{"FPUSH", "", "HEAD", "a"})
	s.Execute("FPUSH", structures.TokenList{"FPUSH", "", "TAIL", "b"})
	s.Execute("FPUSH", structures.TokenList{"FPUSH", "", "AFTER", "a", "c"})
	s.Execute("FPUSH", structures.TokenList{"FPUSH", "", "BEFORE", "b", "x"})
	s.Execute("FDEL", structures.TokenList{"FDEL", "", "AFTER", "a"})
	s.Execute("FDEL", structures.TokenList{"FDEL", "", "BEFORE", "b"})
	s.Execute("FDEL", structures.TokenList{"FDEL", "", "a"})
	s.Execute("FGET", nil)
	s.Print()
	if s.GetType() != 'F' {
		t.Fatal("slist type")
	}
	d := structures.NewDList()
	d.Execute("LPUSH", structures.TokenList{"LPUSH", "", "HEAD", "a"})
	d.Execute("LPUSH", structures.TokenList{"LPUSH", "", "TAIL", "b"})
	d.Execute("LPUSH", structures.TokenList{"LPUSH", "", "AFTER", "a", "c"})
	d.Execute("LPUSH", structures.TokenList{"LPUSH", "", "BEFORE", "b", "x"})
	d.Execute("LDEL", structures.TokenList{"LDEL", "", "AFTER", "a"})
	d.Execute("LDEL", structures.TokenList{"LDEL", "", "BEFORE", "b"})
	d.Execute("LDEL", structures.TokenList{"LDEL", "", "a"})
	d.Print()
	if d.GetType() != 'L' {
		t.Fatal("dlist type")
	}
	q := structures.NewQueue()
	q.Execute("QPUSH", structures.TokenList{"QPUSH", "", "q"})
	q.Execute("QPOP", structures.TokenList{"QPOP"})
	q.Print()
	if q.GetType() != 'Q' {
		t.Fatal("queue type")
	}
	st := structures.NewStack()
	st.Execute("SPUSH", structures.TokenList{"SPUSH", "", "s"})
	st.Execute("SPOP", structures.TokenList{"SPOP"})
	st.Print()
	if st.GetType() != 'S' {
		t.Fatal("stack type")
	}
	tr := structures.NewCompleteTree()
	tr.Execute("TINSERT", structures.TokenList{"TINSERT", "", "7"})
	tr.Execute("TGET", structures.TokenList{"TGET", "", "7"})
	tr.Execute("TCHECK", structures.TokenList{"TCHECK"})
	tr.Print()
	if tr.GetType() != 'T' {
		t.Fatal("tree type")
	}
}
func TestListEdgeCasesAndDListHelpers(t *testing.T) {
	s := structures.NewSList()
	s.Remove("missing")
	s.RemoveAfter("missing")
	s.RemoveBefore("missing")
	s.InsertAfter("missing", "x")
	s.InsertBefore("missing", "x")
	s.RemoveBefore("x")
	s.RemoveAfter("x")
	s.Load("")
	if s.Save() != "[]" {
		t.Fatalf("empty slist: %q", s.Save())
	}
	d := structures.NewDList()
	if d.RemoveTail() != "EMPTY" {
		t.Fatal("empty tail")
	}
	d.InsertTail("aa")
	d.InsertTail("ab")
	d.InsertHead("z")
	if d.FindNodeByPrefix("a") == nil || d.FindNodeByPrefix("no") == nil && d.Contains("no") {
		t.Fatal("prefix lookup")
	}
	out := structures.NewDList()
	d.CollectByPrefix("a", out)
	if out.GetSize() != 2 {
		t.Fatal("collect prefix")
	}
	if d.GetHead() == nil || d.GetTail() == nil {
		t.Fatal("head/tail")
	}
	if d.RemoveTail() != "ab" {
		t.Fatal("remove tail")
	}
	d.Load("0")
	if d.GetSize() != 0 {
		t.Fatal("load empty")
	}
}
func TestEmptyAndLoadEdgeCases(t *testing.T) {
	var a structures.Array
	a.Load("")
	a.InsertAt(-1, "x")
	a.InsertAt(2, "x")
	a.RemoveAt(-1)
	a.RemoveAt(0)
	a.Set(0, "x")
	if a.Get(-1) != "ERROR" || a.Get(0) != "ERROR" {
		t.Fatal("array bounds")
	}
	var q structures.Queue
	q.Load("")
	if q.GetType() != 'Q' {
		t.Fatal("queue type")
	}
	var st structures.Stack
	st.Load("0")
	if st.GetType() != 'S' {
		t.Fatal("stack type")
	}
	tr := structures.NewCompleteTree()
	tr.Load("")
	tr.Check()
	if tr.Search(1) {
		t.Fatal("empty tree")
	}
}

func TestLab2HashTable(t *testing.T) {
	h := lab2_tasks.NewHashTable(8)
	h.ChainPut("name", "alice")
	if got := h.ChainGet("name"); got != "alice" {
		t.Fatalf("chain get: %s", got)
	}
	h.ChainPut("name", "bob")
	if got := h.ChainGet("name"); got != "bob" {
		t.Fatalf("chain update: %s", got)
	}
	if got := h.ChainGet("missing"); got != "EMPTY" {
		t.Fatalf("missing: %s", got)
	}
	h.ChainDel("name")
	if got := h.ChainGet("name"); got != "EMPTY" {
		t.Fatalf("delete: %s", got)
	}
	if !h.CuckooPut("city", "Moscow") {
		t.Fatal("cuckoo insert")
	}
	if got := h.CuckooGet("city"); got != "Moscow" {
		t.Fatalf("cuckoo get: %s", got)
	}
	if got := h.CuckooGet("absent"); got != "EMPTY" {
		t.Fatalf("cuckoo missing: %s", got)
	}
}

func TestLab2HashTableExtendedAPI(t *testing.T) {
	h := lab2_tasks.NewHashTable(8)
	for i := 0; i < 100; i++ {
		key := fmt.Sprintf("many-%d", i)
		h.ChainPut(key, "v")
		h.CuckooPut(key, "v")
	}
	if h.ChainGet("many-50") != "v" || h.CuckooGet("many-50") != "v" {
		t.Fatal("rehash lookup")
	}
	out := structures.NewDList()
	h.CollectEdges("many-", out)
	if out.GetSize() == 0 {
		t.Fatal("collect edges")
	}
	h.Execute("HT_PUT", structures.TokenList{"HT_PUT", "exec", "value"})
	if h.ChainGet("exec") != "value" {
		t.Fatal("execute put")
	}
	h.Execute("HT_GET", structures.TokenList{"HT_GET", "exec"})
	h.Execute("CK_PUT", structures.TokenList{"CK_PUT", "exec", "cv"})
	h.Execute("CK_GET", structures.TokenList{"CK_GET", "exec"})
	h.Execute("HT_DEL", structures.TokenList{"HT_DEL", "exec"})
	h.Execute("HT_PUT", nil)
	h.Execute("HT_GET", nil)
	h.Execute("CK_PUT", nil)
	h.Execute("CK_GET", nil)
	h.Execute("HT_DEL", nil)
	h.Print()
	if h.GetType() != '6' {
		t.Fatal("hash type")
	}
	before := h.Save()
	h.Load(before)
	h.Analyze()
}
