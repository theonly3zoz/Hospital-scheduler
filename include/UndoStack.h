#ifndef UNDOSTACK_H
#define UNDOSTACK_H

#include "models.h"

class UndoStack {
private:
    struct StackNode {
        Action action;
        StackNode* next;
    };

    StackNode* top;

public:
    UndoStack();
    ~UndoStack();

    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;

    void push(const Action& a);
    bool pop(Action& outAction);
    bool isEmpty() const;
};

#endif