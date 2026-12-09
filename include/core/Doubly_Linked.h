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
        std::size_t size = 0;
    public:
        DoublyLinkedList();
        void PushFront(std::string , std::string);
        void PushBack(std::string , std::string);
        Node * PopFront();
        Node * PopBack();
        void clear();
}; 

#endif // doubly
