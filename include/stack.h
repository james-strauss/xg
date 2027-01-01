/* stack.h
 *
 * Simple implementation of a stack.
 * A stack is a last-in/first-out (LIFO) list.
 *
 * By Philip Hagen
 * hagenp01@csse.uwa.edu.au
 * Sunday 19 September 2004
 */


/* header files to include */

#include <stdlib.h>
#include <stdio.h>


/* structs */

typedef struct Stack Stack;

struct Stack
{
    int             capacity;
    int             position;
    unsigned int*   items;
};



/* functions */

Stack*          NewStack();
Stack*          InitStack(Stack* stack, unsigned int capacity);
void            DeleteStack(Stack* stack);

Stack*          CreateStack(unsigned int capacity);

void            StackPush(Stack* stack, unsigned int item);
unsigned int    StackPop(Stack* stack);
unsigned int    StackPeek(const Stack* stack);
bool            StackIsEmpty(const Stack* stack);
bool            StackIsFull(const Stack* stack);
unsigned int    StackCapacity(const Stack* stack);
unsigned int    StackNumItems(const Stack* stack);


