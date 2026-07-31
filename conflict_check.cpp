#include "scheduler.h"
int main() {
    EventScheduler s;
    s.scheduleEvent(10, 20, "A");
    s.scheduleEvent(30, 40, "B");
    s.scheduleEvent(50, 60, "C");

    printf("Exact   [10,20]: %s\n", !s.scheduleEvent(10,20,"X") ? "BLOCKED(correct)" : "ACCEPTED(bug)");
    printf("Partial [5,15]:  %s\n", !s.scheduleEvent(5,15,"X")  ? "BLOCKED(correct)" : "ACCEPTED(bug)");
    printf("Partial [15,25]: %s\n", !s.scheduleEvent(15,25,"X") ? "BLOCKED(correct)" : "ACCEPTED(bug)");
    printf("Superset[5,25]:  %s\n", !s.scheduleEvent(5,25,"X")  ? "BLOCKED(correct)" : "ACCEPTED(bug)");
    printf("Subset  [12,18]: %s\n", !s.scheduleEvent(12,18,"X") ? "BLOCKED(correct)" : "ACCEPTED(bug)");
    printf("Adj     [20,30]: %s\n",  s.scheduleEvent(20,30,"D") ? "ACCEPTED(correct)" : "BLOCKED(bug)");
    printf("Gap     [41,49]: %s\n",  s.scheduleEvent(41,49,"E") ? "ACCEPTED(correct)" : "BLOCKED(bug)");
    return 0;
}
