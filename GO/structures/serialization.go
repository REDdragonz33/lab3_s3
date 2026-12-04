package structures

import (
	"encoding/json"
	"fmt"
)

// MarshalTextSnapshot stores the Lab 2 Save() representation as a JSON string.
func MarshalTextSnapshot(v interface{ Save() string }) ([]byte, error) { return json.Marshal(v.Save()) }

// UnmarshalTextSnapshot restores a structure from a JSON-encoded Save() string.
func UnmarshalTextSnapshot(data []byte, v interface{ Load(string) }) error {
	var snapshot string
	if err := json.Unmarshal(data, &snapshot); err != nil {
		return fmt.Errorf("decode text snapshot: %w", err)
	}
	v.Load(snapshot)
	return nil
}
