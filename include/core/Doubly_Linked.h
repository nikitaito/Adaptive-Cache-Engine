#ifndef doubly
#define doubly

#include <cstddef>
#include <string>
#include <utility>

struct Node {
    std::string key;
    std::string value; 
    Node* prev = nullptr;
    Node* next = nullptr;
};

class DoublyLinkedList {
    private:

    public:
};

#endif // doubly
