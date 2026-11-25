// LinkedList.h - our own singly linked list (replaces std::list).
// Each node holds one value and a pointer to the next node. We keep a head
// pointer (first node) and a tail pointer (last node) so adding at either end is O(1).
// Used for the adjacency lists of both graphs and for the list of route legs.
#ifndef LINKEDLIST_H
#define LINKEDLIST_H

template <class T>
struct ListNode {
    T data;
    ListNode<T>* next;
};

template <class T>
class LinkedList {
public:
    LinkedList();
    ~LinkedList();
    LinkedList(const LinkedList& other);
    LinkedList& operator=(const LinkedList& other);

    void addFront(const T& value);   // new node becomes the head
    void addBack(const T& value);    // new node becomes the tail
    bool removeFront();              // delete the head node; false if empty
    T& front();                      // value in the head node (list must not be empty)
    ListNode<T>* first() const;      // head pointer, used to walk the list
    int size() const;                // number of nodes
    bool isEmpty() const;            // true when there are no nodes
    void clear();                    // delete every node

private:
    ListNode<T>* head;
    ListNode<T>* tail;
    int count;
    void copyFrom(const LinkedList& other);  // deep copy, node by node
};

// Empty list: no nodes.
template <class T>
LinkedList<T>::LinkedList() {
    head = 0;
    tail = 0;
    count = 0;
}

// Delete all nodes.
template <class T>
LinkedList<T>::~LinkedList() {
    clear();
}

// Copy constructor: build our own copy of every node.
template <class T>
LinkedList<T>::LinkedList(const LinkedList& other) {
    head = 0;
    tail = 0;
    count = 0;
    copyFrom(other);
}

// Assignment: delete our nodes, then copy other's nodes.
template <class T>
LinkedList<T>& LinkedList<T>::operator=(const LinkedList& other) {
    if (this != &other) {
        clear();
        copyFrom(other);
    }
    return *this;
}

// Walk other's nodes and add each value at our back.
template <class T>
void LinkedList<T>::copyFrom(const LinkedList& other) {
    for (ListNode<T>* node = other.head; node != 0; node = node->next) {
        addBack(node->data);
    }
}

// Insert a new node before the current head.
template <class T>
void LinkedList<T>::addFront(const T& value) {
    ListNode<T>* node = new ListNode<T>;
    node->data = value;
    node->next = head;
    head = node;
    if (tail == 0) {
        tail = node;
    }
    count++;
}

// Insert a new node after the current tail.
template <class T>
void LinkedList<T>::addBack(const T& value) {
    ListNode<T>* node = new ListNode<T>;
    node->data = value;
    node->next = 0;
    if (tail == 0) {
        head = node;
    } else {
        tail->next = node;
    }
    tail = node;
    count++;
}

// Delete the head node and move head to the next node.
template <class T>
bool LinkedList<T>::removeFront() {
    if (head == 0) {
        return false;
    }
    ListNode<T>* old = head;
    head = head->next;
    if (head == 0) {
        tail = 0;
    }
    delete old;
    count--;
    return true;
}

// Value stored in the head node.
template <class T>
T& LinkedList<T>::front() {
    return head->data;
}

// Pointer to the head node (0 if empty).
template <class T>
ListNode<T>* LinkedList<T>::first() const {
    return head;
}

// Number of nodes.
template <class T>
int LinkedList<T>::size() const {
    return count;
}

// True when the list has no nodes.
template <class T>
bool LinkedList<T>::isEmpty() const {
    return head == 0;
}

// Delete nodes one by one from the front.
template <class T>
void LinkedList<T>::clear() {
    while (removeFront()) {
    }
}

#endif
