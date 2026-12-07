package structures

import "fmt"

type Stack struct {
	head *Node
}

func NewStack() *Stack {
	return &Stack{
		head: nil,
	}
}

func (s *Stack) Insert(value string) {
	newNode := NewNode(value, s.head)
	s.head = newNode
}

func (s *Stack) Remove() string {
	if s.head == nil {
		return "EMPTY"
	}

	value := s.head.Data
	s.head = s.head.Next

	return value
}

func (s *Stack) Print() {
	current := s.head

	fmt.Print("Stack (top -> bottom): ")

	for current != nil {
		fmt.Print(current.Data, " ")
		current = current.Next
	}

	fmt.Println()
}

func (s *Stack) Execute(cmd string, tokens TokenList) {
	if cmd == "SPUSH" {
		if len(tokens) < 3 {
			fmt.Println("SPUSH: missing value")
			return
		}

		s.Insert(tokens[2])

	} else if cmd == "SPOP" {
		fmt.Println(s.Remove())
	}
}

func (s *Stack) Save() string {
	var values []string
	for current := s.head; current != nil; current = current.Next {
		values = append(values, current.Data)
	}
	return saveValues(values)
}

func (s *Stack) Load(data string) {
	_ = s.LoadSnapshot(data)
}

func (s *Stack) LoadSnapshot(data string) error {
	values, err := readValues(data)
	if err != nil {
		return err
	}
	var restored Stack
	for i := len(values) - 1; i >= 0; i-- {
		restored.Insert(values[i])
	}
	*s = restored
	return nil
}

func (s *Stack) GetType() byte {
	return 'S'
}
