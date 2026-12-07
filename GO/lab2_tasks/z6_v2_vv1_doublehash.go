package lab2_tasks

import (
	"encoding/json"
	"fmt"
	"strings"
	"time"

	"lab2_go/structures"
)

const initialCuckooCapacity = 32
const MaxCapacity = 1 << 20

type HashTable struct {
	buckets []*structures.DList
	cap     int

	chainCollisions int
	chainCount      int

	cuckoo           []string
	overflow         []string
	cuckooCount      int
	cuckooCollisions int
}

func NewHashTable(capacity int) *HashTable {
	if capacity < 8 {
		capacity = 8
	}

	if capacity > MaxCapacity {
		panic("invalid hash table capacity")
	}

	h := &HashTable{
		cap:     capacity,
		buckets: make([]*structures.DList, capacity),
		cuckoo:  make([]string, initialCuckooCapacity),
	}

	for i := range h.buckets {
		h.buckets[i] = structures.NewDList()
	}

	return h
}

func (h *HashTable) h1(key string, size int) int {
	hash := 0

	for i := 0; i < len(key); i++ {
		hash = (hash*31 + int(key[i])) % size
	}

	return hash
}

func (h *HashTable) h2(key string, size int) int {
	hash := 0

	for i := 0; i < len(key); i++ {
		hash = (hash*131 + int(key[i])) % size
	}

	return hash
}

// Метод цепочек: вставка.
func (h *HashTable) ChainPut(rawKey, value string) {
	key := encodeKey(rawKey)
	index := h.h1(key, h.cap)

	old := h.buckets[index].FindNodeByPrefix(key + ":")

	if old != nil {
		h.buckets[index].RemoveNode(old)
	} else {
		if h.buckets[index].GetSize() > 0 {
			h.chainCollisions++
		}

		h.chainCount++
	}

	h.buckets[index].InsertTail(key + ":" + value)
}

// Метод цепочек: получение.
func (h *HashTable) ChainGet(rawKey string) string {
	key := encodeKey(rawKey)
	index := h.h1(key, h.cap)

	node := h.buckets[index].FindNodeByPrefix(key + ":")

	if node == nil {
		return "EMPTY"
	}

	return strings.TrimPrefix(node.Data, key+":")
}

// Метод цепочек: удаление.
func (h *HashTable) ChainDel(rawKey string) {
	key := encodeKey(rawKey)
	index := h.h1(key, h.cap)

	node := h.buckets[index].FindNodeByPrefix(key + ":")

	if node != nil {
		h.buckets[index].RemoveNode(node)
		h.chainCount--
	}
}

var keyEscaper = strings.NewReplacer("%", "%25", ":", "%3A")

func encodeKey(key string) string {
	return keyEscaper.Replace(key)
}

func (h *HashTable) placeCuckoo(entry string) {
	key, _, _ := strings.Cut(entry, ":")
	pos := h.h1(key, len(h.cuckoo))
	for kick := 0; kick < 32; kick++ {
		h.cuckoo[pos], entry = entry, h.cuckoo[pos]
		if entry == "" {
			return
		}
		h.cuckooCollisions++
		key, _, _ = strings.Cut(entry, ":")
		first, second := h.h1(key, len(h.cuckoo)), h.h2(key, len(h.cuckoo))
		if pos == first {
			pos = second
		} else {
			pos = first
		}
	}
	h.overflow = append(h.overflow, entry)
}

func (h *HashTable) cuckooRehash() {
	old, pending := h.cuckoo, h.overflow
	h.cuckoo = make([]string, len(old)*2)
	h.overflow = nil
	for _, entry := range old {
		if entry != "" {
			h.placeCuckoo(entry)
		}
	}
	for _, entry := range pending {
		h.placeCuckoo(entry)
	}
}

func (h *HashTable) findCuckoo(key string) *string {
	prefix := key + ":"
	for _, index := range []int{h.h1(key, len(h.cuckoo)), h.h2(key, len(h.cuckoo))} {
		if strings.HasPrefix(h.cuckoo[index], prefix) {
			return &h.cuckoo[index]
		}
	}
	for i := range h.overflow {
		if strings.HasPrefix(h.overflow[i], prefix) {
			return &h.overflow[i]
		}
	}
	return nil
}

func (h *HashTable) CuckooPut(rawKey, value string) bool {
	key := encodeKey(rawKey)
	entry := key + ":" + value
	if existing := h.findCuckoo(key); existing != nil {
		*existing = entry
		return true
	}
	if h.cuckooCount >= len(h.cuckoo)/2 && len(h.cuckoo) < MaxCapacity {
		h.cuckooRehash()
	}
	h.placeCuckoo(entry)
	h.cuckooCount++
	return true
}

func (h *HashTable) CuckooGet(rawKey string) string {
	key := encodeKey(rawKey)
	if entry := h.findCuckoo(key); entry != nil {
		return (*entry)[len(key)+1:]
	}
	return "EMPTY"
}

// Эмпирический анализ.
func (h *HashTable) Analyze() {
	fmt.Println("=== Chains ===")

	fmt.Printf(
		"Count=%d Collisions=%d\n",
		h.chainCount,
		h.chainCollisions,
	)

	fmt.Println(
		"Method: separate chaining (each bucket stores a DList).",
	)

	fmt.Println("Average: O(1 + load factor), worst: O(n).")

	fmt.Println(
		"Pros: simple insertion/deletion, load factor can exceed 1.",
	)

	fmt.Println(
		"Cons: extra memory for nodes, linear search inside a bucket.",
	)

	fmt.Println("=== Cuckoo ===")

	fmt.Printf(
		"Count=%d Collisions=%d\n",
		h.cuckooCount,
		h.cuckooCollisions,
	)

	fmt.Println(
		"Method: cuckoo hashing (a key can occupy one of two hash positions).",
	)

	fmt.Println(
		"Lookup checks two positions and the collision overflow.",
	)

	fmt.Println(
		"Rehash redistributes entries when the table grows.",
	)

	fmt.Println(
		"Overflow stores entries left after the displacement limit.",
	)

	const testCount = 1000

	chainTest := NewHashTable(64)
	cuckooTest := NewHashTable(64)

	startChain := time.Now()

	for i := 0; i < testCount; i++ {
		key := fmt.Sprintf("test_key_%d", i)
		chainTest.ChainPut(key, "value")
	}

	for i := 0; i < testCount; i++ {
		key := fmt.Sprintf("test_key_%d", i)
		chainTest.ChainGet(key)
	}

	chainTime := time.Since(startChain).Microseconds()

	startCuckoo := time.Now()

	for i := 0; i < testCount; i++ {
		key := fmt.Sprintf("test_key_%d", i)
		cuckooTest.CuckooPut(key, "value")
	}

	for i := 0; i < testCount; i++ {
		key := fmt.Sprintf("test_key_%d", i)
		cuckooTest.CuckooGet(key)
	}

	cuckooTime := time.Since(startCuckoo).Microseconds()

	fmt.Printf(
		"=== Empirical test (%d insertions + %d lookups) ===\n",
		testCount,
		testCount,
	)

	fmt.Printf(
		"Chains: %d us, collisions=%d\n",
		chainTime,
		chainTest.chainCollisions,
	)

	fmt.Printf(
		"Cuckoo: %d us, collisions=%d\n",
		cuckooTime,
		cuckooTest.cuckooCollisions,
	)

	fmt.Println(
		"Note: time depends on the computer and current system load.",
	)
}

// Сбор элементов по префиксу.
func (h *HashTable) CollectEdges(
	prefix string,
	out *structures.DList,
) {
	for i := 0; i < h.cap; i++ {
		h.buckets[i].CollectByPrefix(encodeKey(prefix), out)
	}
}

func (h *HashTable) Print() {
	fmt.Println("HashTable ready")
}

func (h *HashTable) Execute(
	cmd string,
	tokens structures.TokenList,
) {
	switch cmd {
	case "HT_PUT":
		if len(tokens) < 3 {
			return
		}

		h.ChainPut(tokens[1], tokens[2])

	case "HT_GET":
		if len(tokens) < 2 {
			return
		}

		fmt.Println(h.ChainGet(tokens[1]))

	case "HT_DEL":
		if len(tokens) < 2 {
			return
		}

		h.ChainDel(tokens[1])

	case "CK_PUT":
		if len(tokens) < 3 {
			return
		}

		h.CuckooPut(tokens[1], tokens[2])

	case "CK_GET":
		if len(tokens) < 2 {
			return
		}

		fmt.Println(h.CuckooGet(tokens[1]))

	case "HT_ANALYZE":
		h.Analyze()
	}
}

type hashState struct {
	Version          int            `json:"version"`
	ChainCapacity    int            `json:"chain_capacity"`
	CuckooCapacity   int            `json:"cuckoo_capacity"`
	ChainCollisions  int            `json:"chain_collisions"`
	CuckooCollisions int            `json:"cuckoo_collisions"`
	Chains           []string       `json:"chains"`
	Slots            map[int]string `json:"slots"`
	Overflow         []string       `json:"overflow"`
}

func (h *HashTable) Save() string {
	state := hashState{
		Version: 2, ChainCapacity: h.cap, CuckooCapacity: len(h.cuckoo),
		ChainCollisions: h.chainCollisions, CuckooCollisions: h.cuckooCollisions,
		Slots: make(map[int]string), Overflow: h.overflow,
	}
	for _, bucket := range h.buckets {
		for node := bucket.GetHead(); node != nil; node = node.Next {
			state.Chains = append(state.Chains, node.Data)
		}
	}
	for index, entry := range h.cuckoo {
		if entry != "" {
			state.Slots[index] = entry
		}
	}
	data, _ := json.Marshal(state)
	return string(data)
}

func (h *HashTable) Load(data string) {
	_ = h.LoadSnapshot(data)
}

func (h *HashTable) LoadSnapshot(data string) error {
	var state hashState
	if err := json.Unmarshal([]byte(data), &state); err != nil {
		return fmt.Errorf("decode hash snapshot: %w", err)
	}
	if state.Version != 2 || state.ChainCapacity < 8 || state.ChainCapacity > MaxCapacity ||
		state.CuckooCapacity < initialCuckooCapacity || state.CuckooCapacity > MaxCapacity ||
		state.ChainCollisions < 0 || state.CuckooCollisions < 0 {
		return fmt.Errorf("invalid hash snapshot header")
	}

	restored := NewHashTable(state.ChainCapacity)
	restored.cuckoo = make([]string, state.CuckooCapacity)
	for _, entry := range state.Chains {
		key, _, found := strings.Cut(entry, ":")
		if !found {
			return fmt.Errorf("missing chain entry separator")
		}
		bucket := restored.buckets[restored.h1(key, restored.cap)]
		if bucket.FindNodeByPrefix(key+":") != nil {
			return fmt.Errorf("duplicate chain key")
		}
		bucket.InsertTail(entry)
		restored.chainCount++
	}
	for index, entry := range state.Slots {
		key, _, found := strings.Cut(entry, ":")
		if !found || (index != restored.h1(key, len(restored.cuckoo)) &&
			index != restored.h2(key, len(restored.cuckoo))) || restored.findCuckoo(key) != nil {
			return fmt.Errorf("invalid cuckoo snapshot position")
		}
		restored.cuckoo[index] = entry
		restored.cuckooCount++
	}
	for _, entry := range state.Overflow {
		key, _, found := strings.Cut(entry, ":")
		if !found || restored.findCuckoo(key) != nil {
			return fmt.Errorf("invalid cuckoo overflow entry")
		}
		restored.overflow = append(restored.overflow, entry)
		restored.cuckooCount++
	}
	restored.chainCollisions = state.ChainCollisions
	restored.cuckooCollisions = state.CuckooCollisions
	*h = *restored
	return nil
}

func (h *HashTable) GetType() byte {
	return '6'
}
