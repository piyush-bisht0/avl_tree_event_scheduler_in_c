#pragma once
#include <iostream>
#include <algorithm>
#include <memory>
#include <vector>
#include <unordered_map>
#include <string>

struct Event { int start, end; std::string name; };

struct Node {
    Event event;
    int height, max_end;
    std::unique_ptr<Node> left, right;
    Node(Event e) : event(e), height(1), max_end(e.end), left(nullptr), right(nullptr) {}
};

class EventScheduler {
public:
    std::unique_ptr<Node> root;
    std::unordered_map<std::string, Event*> eventNameLookup;
    std::unordered_map<int, std::vector<Event*>> timeHashBuckets;

    int getHeight(Node* n) { return n ? n->height : 0; }
    int getMaxEnd(Node* n) { return n ? n->max_end : -1; }

    void update(Node* n) {
        if (n) {
            n->height = 1 + std::max(getHeight(n->left.get()), getHeight(n->right.get()));
            n->max_end = std::max({n->event.end, getMaxEnd(n->left.get()), getMaxEnd(n->right.get())});
        }
    }

    std::unique_ptr<Node> rotateRight(std::unique_ptr<Node> y) {
        auto x = std::move(y->left);
        y->left = std::move(x->right);
        update(y.get());
        x->right = std::move(y);
        update(x.get());
        return x;
    }

    std::unique_ptr<Node> rotateLeft(std::unique_ptr<Node> x) {
        auto y = std::move(x->right);
        x->right = std::move(y->left);
        update(x.get());
        y->left = std::move(x);
        update(y.get());
        return y;
    }

    int getBalance(Node* n) { return n ? getHeight(n->left.get()) - getHeight(n->right.get()) : 0; }

    std::unique_ptr<Node> insert(std::unique_ptr<Node> node, Event e) {
        if (!node) {
            auto newNode = std::make_unique<Node>(e);
            eventNameLookup[e.name] = &(newNode->event);
            timeHashBuckets[e.start / 10].push_back(&(newNode->event));
            return newNode;
        }
        if (e.start < node->event.start) node->left  = insert(std::move(node->left),  e);
        else                              node->right = insert(std::move(node->right), e);
        update(node.get());
        int bal = getBalance(node.get());
        if (bal > 1  && e.start < node->left->event.start)  return rotateRight(std::move(node));
        if (bal < -1 && e.start > node->right->event.start) return rotateLeft(std::move(node));
        if (bal > 1  && e.start > node->left->event.start)  { node->left  = rotateLeft(std::move(node->left));  return rotateRight(std::move(node)); }
        if (bal < -1 && e.start < node->right->event.start) { node->right = rotateRight(std::move(node->right)); return rotateLeft(std::move(node)); }
        return node;
    }

    bool hasConflict(Node* n, Event e) {
        if (!n) return false;
        if (e.start < n->event.end && n->event.start < e.end) return true;
        if (n->left && n->left->max_end > e.start) return hasConflict(n->left.get(), e);
        if (n->event.start < e.end)                return hasConflict(n->right.get(), e);
        return false;
    }

public:
    bool scheduleEvent(int s, int e, std::string name) {
        if (s >= e || s < 0) return false;
        Event ev = {s, e, name};
        if (hasConflict(root.get(), ev)) return false;
        root = insert(std::move(root), ev);
        return true;
    }

    Event* findEventByName(const std::string& name) {
        auto it = eventNameLookup.find(name);
        return it != eventNameLookup.end() ? it->second : nullptr;
    }

    std::vector<Event*> findEventsInTimeRange(int start, int end) {
        std::vector<Event*> results;
        for (int b = start/10; b <= end/10; ++b) {
            auto it = timeHashBuckets.find(b);
            if (it != timeHashBuckets.end())
                for (Event* ev : it->second)
                    if (ev->start < end && ev->end > start)
                        results.push_back(ev);
        }
        return results;
    }

    /* Verification helpers */
    int treeHeight() { return getHeight(root.get()); }

    bool verifyAVL(Node* n, int& count) {
        if (!n) return true;
        count++;
        int bf = getBalance(n);
        if (bf < -1 || bf > 1) return false;
        return verifyAVL(n->left.get(), count) && verifyAVL(n->right.get(), count);
    }
};
