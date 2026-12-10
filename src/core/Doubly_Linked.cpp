#include "core/Doubly_Linked.h"
using namespace std;


DoublyLinkedList :: DoublyLinkedList(){
    head = new Node;
    tail = new Node;

    head->after = tail;
    tail->before = head;
};

