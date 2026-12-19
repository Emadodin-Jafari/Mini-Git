#pragma once

template <typename T>
class Stack {
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& value) : data(value), next(nullptr) {}
    };

    Node* top_;
    int size_;

public:
    Stack() : top_(nullptr), size_(0) {}
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { clear(); }

    bool isEmpty() const { return top_ == nullptr; }
    int size() const { return size_; }

    void clear() {
        while (top_ != nullptr) {
            Node* old = top_;
            top_ = old->next;
            delete old;
        }
        size_ = 0;
    }

    void push(const T& value) {
        Node* node = new Node(value);
        node->next = top_;
        top_ = node;
        ++size_;
    }

    bool pop(T& out) {
        if (top_ == nullptr) return false;
        Node* old = top_;
        out = old->data;
        top_ = old->next;
        delete old;
        --size_;
        return true;
    }

    bool top(T& out) const {
        if (top_ == nullptr) return false;
        out = top_->data;
        return true;
    }
};
