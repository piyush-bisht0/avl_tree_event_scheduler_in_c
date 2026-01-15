#include <iostream>
#include <algorithm>
#include <memory>
#include <vector>

struct Event {
    int start;
    int end;
    std::string name;
};

struct Node {
    Event event;
    int height;
    int max_end;
    std::unique_ptr<Node> left, right;

    Node(Event e) : event(e), height(1), max_end(e.end), left(nullptr), right(nullptr) {}
};

class EventScheduler {
private:
    std::unique_ptr<Node> root;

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
        if (!node) return std::make_unique<Node>(e);

        if (e.start < node->event.start)
            node->left = insert(std::move(node->left), e);
        else
            node->right = insert(std::move(node->right), e);

        update(node.get());

        int balance = getBalance(node.get());

        if (balance > 1 && e.start < node->left->event.start)
            return rotateRight(std::move(node));
        if (balance < -1 && e.start > node->right->event.start)
            return rotateLeft(std::move(node));
        if (balance > 1 && e.start > node->left->event.start) {
            node->left = rotateLeft(std::move(node->left));
            return rotateRight(std::move(node));
        }
        if (balance < -1 && e.start < node->right->event.start) {
            node->right = rotateRight(std::move(node->right));
            return rotateLeft(std::move(node));
        }

        return node;
    }

    bool hasConflict(Node* n, Event e) {
        if (!n) return false;

        if (e.start < n->event.end && n->event.start < e.end) return true;

        if (n->left && n->left->max_end > e.start)
            return hasConflict(n->left.get(), e);

        return hasConflict(n->right.get(), e);
    }

public:
    void scheduleEvent(int s, int e, std::string name) {
        if (s == e) {
            std::cout << "Invalid event: " << name << " has zero duration.\n";
            return;
        }
        if (s > e) {
            std::cout << "Invalid event: " << name << " has start time greater than end time.\n";
            return;
        }
        if (s < 0 || e < 0) {
            std::cout << "Invalid event: " << name << " has negative time values.\n";
            return;
        }

        Event newEvent = {s, e, name};
        if (hasConflict(root.get(), newEvent)) {
            std::cout << "Conflict detected for: " << name << " [" << s << "," << e << "]\n";
        } else {
            root = insert(std::move(root), newEvent);
            std::cout << "Successfully scheduled: " << name << "\n";
        }
    }
};

int main() {
    EventScheduler scheduler;

    
    scheduler.scheduleEvent(10, 20, "Algo Lecture");
    scheduler.scheduleEvent(25, 35, "Economics Seminar");
    scheduler.scheduleEvent(15, 25, "Conflicting Workshop");
    scheduler.scheduleEvent(18, 22, "Partial Overlap"); 
    scheduler.scheduleEvent(10, 20, "Exact Overlap");   
    scheduler.scheduleEvent(20, 25, "Boundary Start");  
    scheduler.scheduleEvent(5, 10, "Boundary End");     
    scheduler.scheduleEvent(1, 2, "First Event");       
    scheduler.scheduleEvent(30, 40, "Single Event");    

    
    for (int i = 0; i < 50; ++i) {
        scheduler.scheduleEvent(i * 10, i * 10 + 5, "Event " + std::to_string(i));
    }

    
    for (int i = 50; i < 100; ++i) {
        scheduler.scheduleEvent(i * 10, i * 10 + 5, "Event " + std::to_string(i));
    }

    
    scheduler.scheduleEvent(50, 60, "Same Start 1");
    scheduler.scheduleEvent(50, 55, "Same Start 2"); 
    scheduler.scheduleEvent(70, 70, "Zero Duration"); 
    scheduler.scheduleEvent(-10, -5, "Negative Time"); 
    scheduler.scheduleEvent(30, 20, "Reverse Time");  

    return 0;
}