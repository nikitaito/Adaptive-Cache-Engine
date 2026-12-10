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

void DoublyLinkedList ::PushBack(string key , string value){
    Node* n = new Node;
    n->key = key;
    n->value = value;
    n->before = tail->before;
    n->after = tail;
    tail->before->after = n;
    tail->before = n;
}

Node* DoublyLinkedList :: Front() const{
    return head->after;
};

Node* DoublyLinkedList :: Back() const{
    return tail->before;
};


void DoublyLinkedList :: erase_between(Node * before , Node * After){
    Node * temp = before->after;
    After->before = before;
    before->after = After;
    delete temp;
};

void DoublyLinkedList :: Delete(Node * n){
    Node * check = head;
    while (check->after != tail){
        check = check->after;
        if(check == n)
            erase_between(check->before , check->after);
    }
};

