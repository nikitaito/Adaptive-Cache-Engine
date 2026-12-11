#include <catch2/catch_test_macros.hpp>
#include "core/Doubly_Linked.h"

TEST_CASE("empty list") {
    DoublyLinkedList list;
    REQUIRE(list.size() == 0);
    REQUIRE(list.Front() == nullptr);
    REQUIRE(list.Back() == nullptr);
}

TEST_CASE("single element") {
    DoublyLinkedList list;
    list.PushFront("A", "1");
    REQUIRE(list.size() == 1);
    REQUIRE(list.Front()->key == "A");
    REQUIRE(list.Back()->key == "A");
}

TEST_CASE("erase middle node") {
    DoublyLinkedList list;
    list.PushBack("A", "1");
    Node* b = list.PushBack("B", "2");
    list.PushBack("C", "3");

    list.Delete(b);

    REQUIRE(list.size() == 2);
    REQUIRE(list.Front()->key == "A");
    REQUIRE(list.Back()->key == "C");
}