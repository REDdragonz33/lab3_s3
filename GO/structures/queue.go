package structures

import "fmt"

type Queue struct {
	head *Node
	tail *Node
}

func NewQueue() *Queue {
	return &Queue{}
}

func (q *Queue) Insert(value string) {
	newNode := NewNode(value, nil)

	if q.tail != nil {
		q.tail.Next = newNode
	} else {
		q.head = newNode
	}

	q.tail = newNode
}

func (q *Queue) Remove() string {
	if q.head == nil {
		return "EMPTY"
	}

	value := q.head.Data

	q.head = q.head.Next

	if q.head == nil {
		q.tail = nil
	}

	return value
}

func (q *Queue) Print() {
	current := q.head

	fmt.Print("Queue (front -> back): ")

	for current != nil {
		fmt.Print(current.Data, " ")
		current = current.Next
	}

	fmt.Println()
}

func (q *Queue) Execute(cmd string, tokens TokenList) {
	if cmd == "QPUSH" {
		if len(tokens) < 3 {
			fmt.Println("QPUSH: missing value")
			return
		}

		q.Insert(tokens[2])

	} else if cmd == "QPOP" {
		fmt.Println(q.Remove())
	}
}

func (q *Queue) Save() string {
	var values []string
	for current := q.head; current != nil; current = current.Next {
		values = append(values, current.Data)
	}
	return saveValues(values)
}

func (q *Queue) Load(data string) {
	_ = q.LoadSnapshot(data)
}

func (q *Queue) LoadSnapshot(data string) error {
	values, err := readValues(data)
	if err != nil {
		return err
	}
	var restored Queue
	for _, value := range values {
		restored.Insert(value)
	}
	*q = restored
	return nil
}

func (q *Queue) GetType() byte {
	return 'Q'
}
