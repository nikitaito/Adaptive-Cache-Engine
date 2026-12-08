#ifndef doubly
#define doubly

#include <cstddef>
#include <string>
#include <utility>

struct Node {
    std::string key;
    std::string value; 
    Node* after = nullptr;
    Node* before = nullptr;
};

class DoublyLinkedList {
    private:
        Node * head = nullptr;
        Node * tail = nullptr;
    public:
        DoublyLinkedList();
};

#endif // doubly
