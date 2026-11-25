// DynArray.h - our own dynamic array (replaces std::vector).
// Stores items in one block of memory made with new[]. When the block is full,
// grow() makes a block twice as big, copies the items across and deletes the old one.
#ifndef DYNARRAY_H
#define DYNARRAY_H

template <class T>
class DynArray {
public:
    DynArray();
    ~DynArray();
    DynArray(const DynArray& other);
    DynArray& operator=(const DynArray& other);

    void add(const T& value);              // append at the end (grows if full)
    T& get(int index);                     // item at index (0 <= index < size())
    const T& get(int index) const;         // read-only version of get
    void set(int index, const T& value);   // overwrite item at index
    void removeLast();                     // drop the last item
    void removeAt(int index);              // remove item at index, shift the rest left
    int indexOf(const T& value) const;     // position of value, or -1 (linear search)
    bool contains(const T& value) const;   // true if value is stored
    int size() const;                      // number of items stored
    int capacity() const;                  // number of slots allocated
    bool isEmpty() const;                  // true when size() == 0
    void clear();                          // forget all items (keeps the memory)

private:
    T* items;
    int count;
    int cap;
    void grow();                           // double the capacity
    void copyFrom(const DynArray& other);  // deep copy used by copy constructor / operator=
};

// Start with room for 4 items.
template <class T>
DynArray<T>::DynArray() {
    cap = 4;
    count = 0;
    items = new T[cap];
}

// Free the memory block.
template <class T>
DynArray<T>::~DynArray() {
    delete[] items;
}

// Copy constructor: make an independent copy of other.
template <class T>
DynArray<T>::DynArray(const DynArray& other) {
    items = 0;
    copyFrom(other);
}

// Assignment: free our block, then copy other.
template <class T>
DynArray<T>& DynArray<T>::operator=(const DynArray& other) {
    if (this != &other) {
        delete[] items;
        copyFrom(other);
    }
    return *this;
}

// Deep copy: new block of the same capacity, copy every item.
template <class T>
void DynArray<T>::copyFrom(const DynArray& other) {
    cap = other.cap;
    count = other.count;
    items = new T[cap];
    for (int i = 0; i < count; i++) {
        items[i] = other.items[i];
    }
}

// Make a block twice as big and move the items into it.
template <class T>
void DynArray<T>::grow() {
    int newCap = cap * 2;
    T* bigger = new T[newCap];
    for (int i = 0; i < count; i++) {
        bigger[i] = items[i];
    }
    delete[] items;
    items = bigger;
    cap = newCap;
}

// Append value at the end; grow first if there is no free slot.
template <class T>
void DynArray<T>::add(const T& value) {
    if (count == cap) {
        grow();
    }
    items[count] = value;
    count++;
}

// Return the item at index.
template <class T>
T& DynArray<T>::get(int index) {
    return items[index];
}

// Return the item at index (read-only).
template <class T>
const T& DynArray<T>::get(int index) const {
    return items[index];
}

// Overwrite the item at index.
template <class T>
void DynArray<T>::set(int index, const T& value) {
    items[index] = value;
}

// Remove the last item (does nothing when empty).
template <class T>
void DynArray<T>::removeLast() {
    if (count > 0) {
        count--;
    }
}

// Remove the item at index and shift later items one place left.
template <class T>
void DynArray<T>::removeAt(int index) {
    if (index < 0 || index >= count) {
        return;
    }
    for (int i = index; i < count - 1; i++) {
        items[i] = items[i + 1];
    }
    count--;
}

// Linear search: first position holding value, or -1.
template <class T>
int DynArray<T>::indexOf(const T& value) const {
    for (int i = 0; i < count; i++) {
        if (items[i] == value) {
            return i;
        }
    }
    return -1;
}

// True if value is somewhere in the array.
template <class T>
bool DynArray<T>::contains(const T& value) const {
    return indexOf(value) != -1;
}

// Number of items stored.
template <class T>
int DynArray<T>::size() const {
    return count;
}

// Number of slots allocated.
template <class T>
int DynArray<T>::capacity() const {
    return cap;
}

// True when nothing is stored.
template <class T>
bool DynArray<T>::isEmpty() const {
    return count == 0;
}

// Forget all items; the memory block is kept for reuse.
template <class T>
void DynArray<T>::clear() {
    count = 0;
}

#endif
