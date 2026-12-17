#ifndef DOUBLY_LINKED_H
#define DOUBLY_LINKED_H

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
    public:
        DoublyLinkedList();
        Node* PushFront(std::string, std::string);
        Node* PushBack(std::string, std::string);
        Node * Front() const;
        Node * Back() const;
        void moveToFront(Node* n);
        void Delete(Node *);
        void clear();
        std::size_t size() const;
        ~DoublyLinkedList();

}; 

#endif // DOUBLY_LINKED_H
