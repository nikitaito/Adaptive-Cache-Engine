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
        std::size_t Size = 0;
        void erase_between(Node * before , Node * After);
    public:
        DoublyLinkedList();
        void PushFront(std::string , std::string);
        void PushBack(std::string , std::string);
        Node * Front() const;
        Node * Back() const;
        void Delete(Node *);
        void clear();
        std::size_t size() const;
        ~DoublyLinkedList();

}; 

#endif // doubly
