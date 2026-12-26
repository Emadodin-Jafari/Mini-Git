#include <iostream>
#include <string>
#include "../src/core/Queue.h"
#include "../src/core/Stack.h"
#include "../src/core/Commit.h"
#include "../src/core/CommitList.h"
#include "../src/core/Branch.h"
#include "../src/storage/Storage.h"

int passed = 0;
int failed = 0;

void check(bool ok, const std::string& name) {
    if (ok) {
        ++passed;
        std::cout << "PASS: " << name << "\n";
    } else {
        ++failed;
        std::cout << "FAIL: " << name << "\n";
    }
}

void testQueue() {
    Queue<int> q;
    check(q.isEmpty(), "queue starts empty");
    check(q.size() == 0, "queue size starts at 0");
    int out = 0;
    check(!q.dequeue(out), "dequeue on empty queue returns false");

    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);
    check(!q.isEmpty(), "queue is not empty after enqueue");
    check(q.size() == 3, "queue size is 3 after three enqueues");

    Queue<int>::Iterator it = q.iterator();
    int expected[3] = {10, 20, 30};
    int index = 0;
    bool orderOk = true;
    while (it.hasNext()) {
        if (it.next() != expected[index]) orderOk = false;
        ++index;
    }
    check(orderOk && index == 3, "queue iterator visits items in order");

    check(q.dequeue(out) && out == 10, "dequeue returns first item");
    check(q.dequeue(out) && out == 20, "dequeue returns second item");
    check(q.size() == 1, "queue size is 1 after two dequeues");

    check(q.removeLast(out) && out == 30, "removeLast returns last item");
    check(q.isEmpty() && q.size() == 0, "queue is empty after removing all items");
    check(!q.removeLast(out), "removeLast on empty queue returns false");

    q.enqueue(1);
    q.enqueue(2);
    q.enqueue(3);
    check(q.removeLast(out) && out == 3, "removeLast removes tail item");
    check(q.dequeue(out) && out == 1, "dequeue still returns head item after removeLast");
    check(q.dequeue(out) && out == 2, "removeLast keeps remaining order");
    check(q.isEmpty(), "queue is empty at end");
}

void testStack() {
    Stack<int> s;
    check(s.isEmpty(), "stack starts empty");
    check(s.size() == 0, "stack size starts at 0");
    int out = 0;
    check(!s.pop(out), "pop on empty stack returns false");
    check(!s.top(out), "top on empty stack returns false");

    s.push(1);
    s.push(2);
    s.push(3);
    check(!s.isEmpty(), "stack is not empty after push");
    check(s.size() == 3, "stack size is 3 after three pushes");
    check(s.top(out) && out == 3, "top returns last pushed item");

    Stack<int>::Iterator it = s.iterator();
    int expected[3] = {3, 2, 1};
    int index = 0;
    bool orderOk = true;
    while (it.hasNext()) {
        if (it.next() != expected[index]) orderOk = false;
        ++index;
    }
    check(orderOk && index == 3, "stack iterator visits items from top");

    check(s.pop(out) && out == 3, "pop returns last pushed item");
    check(s.pop(out) && out == 2, "pop returns second pushed item");
    check(s.top(out) && out == 1, "top returns remaining item");
    check(s.pop(out) && out == 1, "pop returns last remaining item");
    check(s.isEmpty() && s.size() == 0, "stack is empty after removing all items");
}

void testCommitList() {
    CommitList list;
    check(list.isEmpty(), "commit list starts empty");
    check(list.allocateId() == 1, "first allocated commit id is 1");
    check(list.allocateId() == 2, "second allocated commit id is 2");

    CommitNode* c1 = new CommitNode();
    c1->id = 1;
    c1->message = "first";
    FileEntry f;
    f.name = "a.txt";
    f.size = 4;
    f.hash = "abcd";
    c1->addFile(f);
    CommitNode* c2 = new CommitNode();
    c2->id = 2;
    c2->message = "second";
    CommitNode* c3 = new CommitNode();
    c3->id = 3;
    c3->message = "third";

    list.append(c1);
    list.append(c2);
    list.append(c3);
    check(list.size() == 3, "commit list size is 3 after appends");
    check(list.head() == c1 && list.tail() == c3, "commit list head and tail are correct");
    check(list.allocateId() == 4, "allocateId continues after appended commits");

    check(list.find(2) == c2, "find returns commit by id");
    check(list.find(99) == nullptr, "find returns nullptr for missing commit");
    check(c1->fileCount == 1 && c1->files != nullptr, "commit stores its files");
    check(c1->files->data.name == "a.txt", "commit file data is correct");

    CommitList::Iterator it = list.iterator();
    int ids[3] = {1, 2, 3};
    int index = 0;
    bool orderOk = true;
    while (it.hasNext()) {
        if (it.next()->id != ids[index]) orderOk = false;
        ++index;
    }
    check(orderOk && index == 3, "commit iterator visits commits in order");

    check(list.remove(2), "remove middle commit returns true");
    check(list.size() == 2 && list.find(2) == nullptr, "middle commit is removed");
    check(list.remove(1), "remove head commit returns true");
    check(list.head() == c3, "head updates after removing head");
    check(list.remove(3), "remove tail commit returns true");
    check(list.isEmpty() && list.tail() == nullptr, "commit list is empty after removing all");
    check(list.allocateId() == 1, "allocateId resets after list is cleared");
    check(!list.remove(1), "remove missing commit returns false");
}

void testBranchList() {
    BranchList list;
    check(list.isEmpty(), "branch list starts empty");

    BranchNode* b1 = new BranchNode("master", 1);
    BranchNode* b2 = new BranchNode("dev", 2);
    BranchNode* b3 = new BranchNode("feature", 3);
    list.append(b1);
    list.append(b2);
    list.append(b3);
    check(list.size() == 3, "branch list size is 3 after appends");
    check(list.head() == b1, "branch list head is correct");
    check(list.find("dev") == b2, "find returns branch by name");
    check(list.find("missing") == nullptr, "find returns nullptr for missing branch");

    BranchList::Iterator it = list.iterator();
    int index = 0;
    bool orderOk = true;
    while (it.hasNext()) {
        BranchNode* node = it.next();
        if (index == 0 && node->name != "master") orderOk = false;
        if (index == 1 && node->name != "dev") orderOk = false;
        if (index == 2 && node->name != "feature") orderOk = false;
        ++index;
    }
    check(orderOk && index == 3, "branch iterator visits branches in order");

    check(list.remove("dev"), "remove middle branch returns true");
    check(list.size() == 2 && list.find("dev") == nullptr, "middle branch is removed");
    check(list.remove("master"), "remove head branch returns true");
    check(list.head() == b3, "head updates after removing head branch");
    check(list.remove("feature"), "remove tail branch returns true");
    check(list.isEmpty(), "branch list is empty after removing all");
    check(!list.remove("feature"), "remove missing branch returns false");
}

void testStorageHelpers() {
    long long value = 0;
    check(parseNumber("123", value) && value == 123, "parseNumber reads 123");
    check(parseNumber("0", value) && value == 0, "parseNumber reads 0");
    check(!parseNumber("abc", value), "parseNumber rejects letters");
    check(!parseNumber("12a", value), "parseNumber rejects mixed text");
    check(!parseNumber("", value), "parseNumber rejects empty text");
}

int main() {
    testQueue();
    testStack();
    testCommitList();
    testBranchList();
    testStorageHelpers();
    std::cout << "\nPassed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";
    return failed == 0 ? 0 : 1;
}
