// Queue.h - our own queue (FIFO), built from linked nodes (replaces std::queue).
// enqueue adds at the back, dequeue removes from the front. Both are O(1).
// Used by BFS and to hold the list of stops still to visit.
#ifndef QUEUE_H
#define QUEUE_H

template <class T>
struct QueueNode {
    T data;
    QueueNode<T>* next;
};

template <class T>
class Queue {
public:
    Queue();
    ~Queue();
    Queue(const Queue& other) = delete;             // queues are never copied
    Queue& operator=(const Queue& other) = delete;

    void enqueue(const T& value);  // add at the back
    T dequeue();                   // remove and return the front value (queue must not be empty)
    T& front();                    // look at the front value
    bool isEmpty() const;          // true when the queue has no items
    int size() const;              // number of items
    void clear();                  // remove everything
    const QueueNode<T>* frontNode() const;  // used only to print the queue in trace mode

private:
    QueueNode<T>* frontPtr;
    QueueNode<T>* backPtr;
    int count;
};

// Empty queue.
template <class T>
Queue<T>::Queue() {
    frontPtr = 0;
    backPtr = 0;
    count = 0;
}

// Delete all nodes.
template <class T>
Queue<T>::~Queue() {
    clear();
}

// Link a new node after the back node.
template <class T>
void Queue<T>::enqueue(const T& value) {
    QueueNode<T>* node = new QueueNode<T>;
    node->data = value;
    node->next = 0;
    if (backPtr == 0) {
        frontPtr = node;
    } else {
        backPtr->next = node;
    }
    backPtr = node;
    count++;
}

// Unlink the front node and return its value.
template <class T>
T Queue<T>::dequeue() {
    QueueNode<T>* old = frontPtr;
    T value = old->data;
    frontPtr = old->next;
    if (frontPtr == 0) {
        backPtr = 0;
    }
    delete old;
    count--;
    return value;
}

// Value at the front.
template <class T>
T& Queue<T>::front() {
    return frontPtr->data;
}

// True when the queue is empty.
template <class T>
bool Queue<T>::isEmpty() const {
    return frontPtr == 0;
}

// Number of items waiting.
template <class T>
int Queue<T>::size() const {
    return count;
}

// Dequeue until empty.
template <class T>
void Queue<T>::clear() {
    while (!isEmpty()) {
        dequeue();
    }
}

// Pointer to the front node (for printing only).
template <class T>
const QueueNode<T>* Queue<T>::frontNode() const {
    return frontPtr;
}

#endif
