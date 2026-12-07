package structures

import (
	"encoding/json"
	"fmt"
	"strconv"
	"strings"
)

func saveValues(values []string) string {
	if len(values) == 0 {
		return "[]"
	}
	// Marshaling strings cannot fail.
	data, _ := json.Marshal(values)
	return string(data)
}

func readValues(data string) ([]string, error) {
	if strings.HasPrefix(strings.TrimSpace(data), "[") {
		var result []string
		if err := json.Unmarshal([]byte(data), &result); err != nil {
			return nil, fmt.Errorf("decode snapshot elements: %w", err)
		}
		return result, nil
	}
	return readLegacyValues(data)
}

func readLegacyValues(data string) ([]string, error) {
	fields := splitFields(data)
	if len(fields) == 0 {
		return nil, fmt.Errorf("missing snapshot count")
	}
	count, err := strconv.Atoi(fields[0])
	if err != nil || count != len(fields)-1 {
		return nil, fmt.Errorf("invalid snapshot count")
	}
	return fields[1:], nil
}

func readTreeValues(data string) ([]int, error) {
	fields, err := readLegacyValues(data)
	if err != nil {
		return nil, err
	}
	values := make([]int, len(fields))
	for i, field := range fields {
		values[i], err = strconv.Atoi(field)
		if err != nil {
			return nil, fmt.Errorf("invalid tree value: %w", err)
		}
	}
	return values, nil
}

// MarshalTextSnapshot stores a structure's textual snapshot as a JSON string.
func MarshalTextSnapshot(v interface{ Save() string }) ([]byte, error) {
	return json.Marshal(v.Save())
}

// UnmarshalTextSnapshot validates the JSON and restores the structure.
func UnmarshalTextSnapshot(data []byte, v interface{ LoadSnapshot(string) error }) error {
	var snapshot *string
	if err := json.Unmarshal(data, &snapshot); err != nil {
		return fmt.Errorf("decode text snapshot: %w", err)
	}
	if snapshot == nil {
		return fmt.Errorf("missing text snapshot")
	}
	return v.LoadSnapshot(*snapshot)
}
