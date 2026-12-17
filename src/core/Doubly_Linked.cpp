#include "core/Doubly_Linked.h"
using namespace std;


DoublyLinkedList :: DoublyLinkedList(){
    head = new Node;
    tail = new Node;

    head->after = tail;
    tail->before = head;
};

Node* DoublyLinkedList :: PushFront(string key , string value){
    Node* n = new Node;
    n->key = key;
    n->value = value;
    n->after = head->after;
    n->before = head;
    head->after->before = n;
    head->after = n;
    ++Size;
    return n;
}

Node* DoublyLinkedList ::PushBack(string key , string value){
    Node* n = new Node;
    n->key = key;
    n->value = value;
    n->before = tail->before;
    n->after = tail;
    tail->before->after = n;
    tail->before = n;
    ++Size;
    return n;
}

Node* DoublyLinkedList::Front() const {
    return head->after == tail ? nullptr : head->after;
}

Node* DoublyLinkedList::Back() const {
    return tail->before == head ? nullptr : tail->before;
}

void DoublyLinkedList::Delete(Node* n) {
    n->before->after = n->after;
    n->after->before = n->before;
    delete n;
    --Size;
}

void DoublyLinkedList::clear() {
    Node* current = head->after;

    while (current != tail) {
        Node* temp = current;
        current = current->after;
        delete temp;
    }

    head->after = tail;
    tail->before = head;
    Size = 0;
}

size_t DoublyLinkedList::size() const{
    return Size;
}

DoublyLinkedList::~DoublyLinkedList(){
    Node* current = head;

    while (current != nullptr) {
        Node* temp = current;
        current = current->after;
        delete temp;
    }

    head = nullptr;
    tail = nullptr; 
}

void DoublyLinkedList::moveToFront(Node* n) {
    if (head->after == n) return;      

    n->before->after = n->after;
    n->after->before = n->before;

    n->before = head;
    n->after = head->after;
    head->after->before = n;
    head->after = n;
}




