package structures_test

import (
	"encoding/json"
	"os"
	"path/filepath"
	"testing"

	"github.com/stretchr/testify/require"

	"lab2_go/lab2_tasks"
	"lab2_go/structures"
)

func TestSnapshotPreservesStringValuesInFile(t *testing.T) {
	source := structures.NewArray()
	source.InsertEnd("")
	source.InsertEnd("строка \"в кавычках\"\tдальше\n\\")
	source.InsertEnd("a\x00b")
	snapshot, err := structures.MarshalTextSnapshot(source)
	require.NoError(t, err)
	file := filepath.Join(t.TempDir(), "array.json")
	require.NoError(t, os.WriteFile(file, snapshot, 0o600))
	data, err := os.ReadFile(file)
	require.NoError(t, err)
	var restored structures.Array
	require.NoError(t, structures.UnmarshalTextSnapshot(data, &restored))
	require.Equal(t, 3, restored.Length())
	for index := 0; index < source.Length(); index++ {
		require.Equal(t, source.Get(index), restored.Get(index))
	}
}

func TestInvalidSnapshotsPreserveExistingContents(t *testing.T) {
	a := structures.NewArray()
	require.NoError(t, structures.UnmarshalTextSnapshot([]byte(`"2 abc def"`), a))
	for _, invalid := range []string{`null`, `"2 one"`, `""`, `"-1"`, `"[not a string]"`} {
		require.Error(t, structures.UnmarshalTextSnapshot([]byte(invalid), a))
		require.Equal(t, "def", a.Get(1))
	}
	tree := structures.NewCompleteTree()
	tree.Insert(7)
	require.Error(t, structures.UnmarshalTextSnapshot([]byte(`"1 invalid"`), tree))
	require.True(t, tree.Search(7))
}

func TestNativeHashSnapshotKeepsBothStrategiesAndOverflow(t *testing.T) {
	h := lab2_tasks.NewHashTable(8)
	for _, key := range []string{"a", "A", "!", ":", "%3A"} {
		h.ChainPut(key, key)
		require.True(t, h.CuckooPut(key, key))
	}
	h.ChainDel("A")
	require.True(t, h.CuckooPut("!", "updated"))
	data, err := structures.MarshalTextSnapshot(h)
	require.NoError(t, err)
	restored := lab2_tasks.NewHashTable(16)
	restored.ChainPut("old", "previous")
	require.NoError(t, structures.UnmarshalTextSnapshot(data, restored))
	require.Equal(t, "EMPTY", restored.ChainGet("old"))
	require.Equal(t, "EMPTY", restored.ChainGet("A"))
	require.Equal(t, "A", restored.CuckooGet("A"))
	require.Equal(t, "updated", restored.CuckooGet("!"))
	require.Equal(t, ":", restored.ChainGet(":"))
	require.Equal(t, "%3A", restored.CuckooGet("%3A"))

	for _, invalid := range []string{
		`{`,
		`{"version":2,"chain_capacity":8,"cuckoo_capacity":0}`,
		`{"version":2,"chain_capacity":8,"cuckoo_capacity":32,"chains":["bad"]}`,
		`{"version":2,"chain_capacity":8,"cuckoo_capacity":32,"chains":["a:x","a:y"]}`,
		`{"version":2,"chain_capacity":8,"cuckoo_capacity":32,"slots":{"-1":"a:x"}}`,
		`{"version":2,"chain_capacity":8,"cuckoo_capacity":32,"overflow":["a:x","a:y"]}`,
	} {
		encoded, err := json.Marshal(invalid)
		require.NoError(t, err)
		require.Error(t, structures.UnmarshalTextSnapshot(encoded, restored))
		require.Equal(t, "a", restored.ChainGet("a"))
	}
}
