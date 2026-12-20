#pragma once

template <typename T>
class Queue {
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& value) : data(value), next(nullptr) {}
    };

    Node* head_;
    Node* tail_;
    int size_;

public:
    Queue() : head_(nullptr), tail_(nullptr), size_(0) {}
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() { clear(); }

    bool isEmpty() const { return head_ == nullptr; } //Checking queue is empty
    int size() const { return size_; }

    void clear() { //delete queue
        while (head_ != nullptr) {
            Node* old = head_;
            head_ = old->next;
            delete old;
        }
        tail_ = nullptr;
        size_ = 0;
    }

    void enqueue(const T& value) {//add a node to the end of the queue
        Node* node = new Node(value);
        if (tail_ == nullptr) {
            head_ = node;
            tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++size_;
    }

    bool dequeue(T& out) {  //delete the first element of the queue
        if (head_ == nullptr) return false;
        Node* old = head_;
        out = old->data;
        head_ = old->next;
        if (head_ == nullptr) tail_ = nullptr;
        delete old;
        --size_;
        return true;
    }

    bool removeLast(T& out) {
        if (head_ == nullptr) return false;
        if (head_ == tail_) return dequeue(out);
        Node* cur = head_;
        while (cur->next != tail_) {
            cur = cur->next;
        }
        out = tail_->data;
        delete tail_;
        tail_ = cur;
        tail_->next = nullptr;
        --size_;
        return true;
    }

    class Iterator {
        Node* cur_;
    public:
        explicit Iterator(Node* node) : cur_(node) {}
        bool hasNext() const { return cur_ != nullptr; }
        const T& next() {
            const T& value = cur_->data;
            cur_ = cur_->next;
            return value;
        }
    };

    Iterator iterator() const { return Iterator(head_); }
};
