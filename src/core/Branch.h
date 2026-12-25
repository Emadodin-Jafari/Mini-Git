#pragma once
#include <string>

struct BranchNode {
    std::string name;
    int commitId = 0;
    BranchNode* next = nullptr;

    BranchNode() = default;
    BranchNode(const std::string& branchName, int id) : name(branchName), commitId(id), next(nullptr) {}
};

class BranchList {
    BranchNode* head_;
    BranchNode* tail_;
    int size_;

public:
    BranchList() : head_(nullptr), tail_(nullptr), size_(0) {}
    BranchList(const BranchList&) = delete;
    BranchList& operator=(const BranchList&) = delete;
    ~BranchList() { clear(); }

    bool isEmpty() const { return head_ == nullptr; }
    int size() const { return size_; }
    BranchNode* head() const { return head_; }

    void clear() { //delete all branches
        while (head_ != nullptr) {
            BranchNode* old = head_;
            head_ = old->next;
            delete old;
        }
        tail_ = nullptr;
        size_ = 0;
    }

    void append(BranchNode* node) { //add a branch to the end of the branch list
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
    }

    BranchNode* find(const std::string& name) const { //find a branch by name
        BranchNode* cur = head_;
        while (cur != nullptr) {
            if (cur->name == name) return cur;
            cur = cur->next;
        }
        return nullptr;
    }

    class Iterator {
        BranchNode* cur_;
    public:
        explicit Iterator(BranchNode* node) : cur_(node) {}
        bool hasNext() const { return cur_ != nullptr; }
        BranchNode* next() {
            BranchNode* value = cur_;
            cur_ = cur_->next;
            return value;
        }
    };

    Iterator iterator() const { return Iterator(head_); }
};
