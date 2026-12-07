// Package storage contains the Lab 3 persistence adapter for the Lab 2 hash table.
package storage

import (
	"encoding/json"
	"fmt"

	"lab2_go/lab2_tasks"
)

const (
	chainPut  = "chain_put"
	chainDel  = "chain_del"
	cuckooPut = "cuckoo_put"
)

type operation struct {
	Kind  string `json:"operation"`
	Key   string `json:"key"`
	Value string `json:"value,omitempty"`
}

type snapshot struct {
	Version    int         `json:"version"`
	Capacity   int         `json:"capacity"`
	Operations []operation `json:"operations"`
}

// HashTable records mutations made through the adapter so its state can be replayed.
type HashTable struct {
	table *lab2_tasks.HashTable
	data  snapshot
}

func NewHashTable(capacity int) (*HashTable, error) {
	if capacity <= 0 || capacity > lab2_tasks.MaxCapacity {
		return nil, fmt.Errorf("invalid hash table capacity")
	}
	return &HashTable{
		table: lab2_tasks.NewHashTable(capacity),
		data:  snapshot{Version: 1, Capacity: capacity, Operations: []operation{}},
	}, nil
}

func (h *HashTable) ChainPut(key, value string) {
	h.table.ChainPut(key, value)
	h.data.Operations = append(h.data.Operations, operation{Kind: chainPut, Key: key, Value: value})
}

func (h *HashTable) ChainDel(key string) {
	h.table.ChainDel(key)
	h.data.Operations = append(h.data.Operations, operation{Kind: chainDel, Key: key})
}

func (h *HashTable) ChainGet(key string) string {
	return h.table.ChainGet(key)
}

func (h *HashTable) CuckooPut(key, value string) bool {
	inserted := h.table.CuckooPut(key, value)
	h.data.Operations = append(h.data.Operations, operation{Kind: cuckooPut, Key: key, Value: value})
	return inserted
}

func (h *HashTable) CuckooGet(key string) string {
	return h.table.CuckooGet(key)
}

func (h *HashTable) Marshal() ([]byte, error) {
	return json.Marshal(h.data)
}

func UnmarshalHashTable(data []byte) (*HashTable, error) {
	var saved snapshot
	if err := json.Unmarshal(data, &saved); err != nil {
		return nil, fmt.Errorf("decode hash table snapshot: %w", err)
	}
	if saved.Version != 1 {
		return nil, fmt.Errorf("unsupported hash table snapshot version %d", saved.Version)
	}
	table, err := NewHashTable(saved.Capacity)
	if err != nil {
		return nil, err
	}
	for _, op := range saved.Operations {
		switch op.Kind {
		case chainPut:
			table.ChainPut(op.Key, op.Value)
		case chainDel:
			table.ChainDel(op.Key)
		case cuckooPut:
			table.CuckooPut(op.Key, op.Value)
		default:
			return nil, fmt.Errorf("unknown hash table operation %q", op.Kind)
		}
	}
	return table, nil
}
