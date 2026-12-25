#pragma once
#include "Commit.h"

class CommitList {
    CommitNode* head_;
    CommitNode* tail_;
    int size_;
    int nextId_;

public:
    CommitList() : head_(nullptr), tail_(nullptr), size_(0), nextId_(1) {}
    CommitList(const CommitList&) = delete;
    CommitList& operator=(const CommitList&) = delete;
    ~CommitList() { clear(); }

    bool isEmpty() const { return head_ == nullptr; }
    int size() const { return size_; }
    CommitNode* head() const { return head_; }
    CommitNode* tail() const { return tail_; }

    int allocateId() { return nextId_++; }

    void clear() { //delete all commits
        while (head_ != nullptr) {
            CommitNode* old = head_;
            head_ = old->next;
            delete old;
        }
        tail_ = nullptr;
        size_ = 0;
        nextId_ = 1;
    }

    void append(CommitNode* node) { //add a commit to the end of the history list
        if (node == nullptr) return;
        node->next = nullptr;
        if (tail_ == nullptr) {
            head_ = node;
            tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++size_;
        if (node->id >= nextId_) nextId_ = node->id + 1; //keep ids unique after loading
    }

    bool remove(int id) { //find and delete a commit by id
        CommitNode* prev = nullptr;
        CommitNode* cur = head_;
        while (cur != nullptr && cur->id != id) {
            prev = cur;
            cur = cur->next;
        }
        if (cur == nullptr) return false;
        if (prev == nullptr) {
            head_ = cur->next;
        } else {
            prev->next = cur->next;
        }
        if (cur == tail_) tail_ = prev;
        delete cur;
        --size_;
        nextId_ = 1; //count again so new ids stay unique
        CommitNode* scan = head_;
        while (scan != nullptr) {
            if (scan->id >= nextId_) nextId_ = scan->id + 1;
            scan = scan->next;
        }
        return true;
    }

    CommitNode* find(int id) const { //find a commit by id
        CommitNode* cur = head_;
        while (cur != nullptr) {
            if (cur->id == id) return cur;
            cur = cur->next;
        }
        return nullptr;
    }

    class Iterator {
        CommitNode* cur_;
    public:
        explicit Iterator(CommitNode* node) : cur_(node) {}
        bool hasNext() const { return cur_ != nullptr; }
        CommitNode* next() {
            CommitNode* value = cur_;
            cur_ = cur_->next;
            return value;
        }
    };

    Iterator iterator() const { return Iterator(head_); }
};
