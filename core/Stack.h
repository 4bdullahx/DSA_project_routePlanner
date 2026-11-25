// Stack.h - our own stack (LIFO), built from linked nodes (replaces std::stack).
// push puts a node on top, pop removes the top node. Both are O(1).
// Used to: rebuild a Dijkstra path from previous[] (pop gives start -> end order),
// run DFS without recursion, and undo the last added stop.
#ifndef STACK_H
#define STACK_H

template <class T>
struct StackNode {
    T data;
    StackNode<T>* below;
};

template <class T>
class Stack {
public:
    Stack();
    ~Stack();
    Stack(const Stack& other) = delete;             // stacks are never copied
    Stack& operator=(const Stack& other) = delete;

    void push(const T& value);   // put value on top
    T pop();                     // remove and return the top value (stack must not be empty)
    T& top();                    // look at the top value without removing it
    bool isEmpty() const;        // true when the stack has no items
    int size() const;            // number of items
    void clear();                // remove everything
    const StackNode<T>* topNode() const;  // used only to print the stack in trace mode

private:
    StackNode<T>* topPtr;
    int count;
};

// Empty stack.
template <class T>
Stack<T>::Stack() {
    topPtr = 0;
    count = 0;
}

// Delete all nodes.
template <class T>
Stack<T>::~Stack() {
    clear();
}

// New node goes on top and points to the old top.
template <class T>
void Stack<T>::push(const T& value) {
    StackNode<T>* node = new StackNode<T>;
    node->data = value;
    node->below = topPtr;
    topPtr = node;
    count++;
}

// Take the top node off, return its value.
template <class T>
T Stack<T>::pop() {
    StackNode<T>* old = topPtr;
    T value = old->data;
    topPtr = old->below;
    delete old;
    count--;
    return value;
}

// Value on top of the stack.
template <class T>
T& Stack<T>::top() {
    return topPtr->data;
}

// True when there is nothing on the stack.
template <class T>
bool Stack<T>::isEmpty() const {
    return topPtr == 0;
}

// Number of items on the stack.
template <class T>
int Stack<T>::size() const {
    return count;
}

// Pop until empty.
template <class T>
void Stack<T>::clear() {
    while (!isEmpty()) {
        pop();
    }
}

// Pointer to the top node (for printing only).
template <class T>
const StackNode<T>* Stack<T>::topNode() const {
    return topPtr;
}

#endif
