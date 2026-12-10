#include "core/Doubly_Linked.h"
using namespace std;


DoublyLinkedList :: DoublyLinkedList(){
    head = new Node;
    tail = new Node;

    head->after = tail;
    tail->before = head;
};

void DoublyLinkedList :: PushFront(string key , string value){
    Node* n = new Node;
    n->key = key;
    n->value = value;
    n->after = head->after;
    n->before = head;
    head->after->before = n;
    head->after = n;
}