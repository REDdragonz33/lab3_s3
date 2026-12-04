package structures_test

import (
	"testing"

	"github.com/stretchr/testify/require"

	"lab2_go/storage"
)

func TestHashTableJSONRoundTrip(t *testing.T) {
	original, err := storage.NewHashTable(4)
	require.NoError(t, err)
	original.ChainPut("key", "first")
	original.ChainPut("key", "latest")
	original.ChainPut("removed", "no")
	original.ChainDel("removed")

	const value = "quoted \"value\"\nnext line"
	require.True(t, original.CuckooPut("key", value))
	require.True(t, original.CuckooPut("second", "other"))

	data, err := original.Marshal()
	require.NoError(t, err)

	restored, err := storage.UnmarshalHashTable(data)
	require.NoError(t, err)
	require.Equal(t, "latest", restored.ChainGet("key"))
	require.Equal(t, "EMPTY", restored.ChainGet("removed"))
	require.Equal(t, value, restored.CuckooGet("key"))
	require.Equal(t, "other", restored.CuckooGet("second"))

	restored.ChainPut("new", "after load")
	data, err = restored.Marshal()
	require.NoError(t, err)
	copy, err := storage.UnmarshalHashTable(data)
	require.NoError(t, err)
	require.Equal(t, "after load", copy.ChainGet("new"))
	require.Equal(t, "other", copy.CuckooGet("second"))
}

func TestRejectsInvalidHashTableSnapshot(t *testing.T) {
	for name, data := range map[string]string{
		"invalid JSON":        `{`,
		"unsupported version": `{"version":2,"capacity":16}`,
		"invalid capacity":    `{"version":1,"capacity":0}`,
		"unknown operation":   `{"version":1,"capacity":16,"operations":[{"operation":"unknown"}]}`,
	} {
		t.Run(name, func(t *testing.T) {
			table, err := storage.UnmarshalHashTable([]byte(data))
			require.Error(t, err)
			require.Nil(t, table)
		})
	}
}
