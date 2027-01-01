/* stack.c
 *
 * Simple implementation of a stack.
 * A stack is a last-in/first-out (LIFO) list.
 *
 * By Philip Hagen
 * hagenp01@csse.uwa.edu.au
 * Sunday 19 September 2004
 */

#include <stdlib.h>
#include <stdio.h>

#include <cl.h>
#include "stack.h"

/*!
  \brief Allocates memory for and returns a pointer to a new stack struct instance.
*/
Stack* NewStack()
{
    Stack *stack;
    
    /*
      malloc a new stack struct instance and check that the malloc was
      successful
    */
    stack = (Stack*) CL_MALLOC(sizeof(Stack));
    if (!stack)
    {
        CL_ERROR("couldn't allocate memory for new Stack\n");
        exit(1);
    }

    stack->capacity = 0;
    stack->position = -1;
    stack->items = NULL;
    
    return stack;
}

/*!
  \brief initialises a stack struct to the given capacity. The stack
  argument should've been already created using NewStack(). A pointer to the
  same stack is returned.
*/
Stack* InitStack(Stack* stack, unsigned int capacity)
{
    unsigned int i;

    /* check that the stack argument wasn't null */
    if (!stack)
    {
        CL_ERROR("received null stack\n");
        exit(1);
    }

    /* set initial position and capacity */
    stack->position = -1;
    stack->capacity = capacity;
    
    /* create the items array */
    stack->items = (unsigned int*) CL_MALLOC(sizeof(unsigned int) * capacity);
    if (!stack->items)
    {
        CL_ERROR("couldn't allocate memory for stack items array\n");
        exit(1);
    }
    
    /* initialise items to 0; (this is not really important or neccessary) */
    for (i = 0; i < capacity; i++)
    {
        stack->items[i] = 0;
    }

    /* return a pointer to the initialised stack */
    return stack;    
}

/*!
  \brief both allocates and initialises a stack struct instance of the specified capacity.
*/
Stack* CreateStack(unsigned int capacity)
{
    Stack *s;

    s = NewStack();
    InitStack(s, capacity);

    return s;
}

/*!
  \brief frees any memory used by the given stack struct instance.
*/
void DeleteStack(Stack* stack)
{
    /* if the pointer is already null we don't need to do anything */
    if (!stack)
        return;

    /* if there are items... */
    if (stack->items)
    {
        /* free up memory used by the items array */
        free(stack->items);
        stack->items = NULL;        
    }

    /* free up memory used by the stack itself */
    free(stack);
    stack = NULL;
}

/*!
  \brief pushes the given item onto the stack.
*/
void StackPush(Stack* stack, unsigned int item)
{
    /* check argument */
    if (!stack)
    {
        CL_ERROR("received null stack argument!\n");
        exit(1);
    }
    
    /* if the stack is already full we can't add another item */
    if (StackIsFull(stack))
    {
        CL_ERROR("can't push item onto stack; stack is already full (contains %d items)\n", stack->position);
        return;
    }

    stack->items[ ++stack->position ] = item;
}

/*!
  \brief pops the item currently on top of the stack. The item is removed from the stack and returned.
*/
unsigned int StackPop(Stack* stack)
{
    unsigned int temp;

    /* check argument */
    if (!stack)
    {
        CL_ERROR("received null stack argument!\n");
        exit(1);
    }
    
    /* check that the stack isn't empty */
    if (StackIsEmpty(stack))
    {
        CL_ERROR("can't pop an item off an empty stack!\n");
        return 0;
    }

    /* get the item currently on top of the stack */
    temp = stack->items[stack->position];

    /* delete the top item */
    stack->items[stack->position] = 0;      /* not really neccessary? */
    stack->position --;

    /* return the item */
    return temp;
}

/*!
  \brief returns the item currently on top of the stack without removing it.
*/
unsigned int StackPeek(const Stack* stack)
{
    /* check args */
    if (!stack)
    {
        CL_ERROR("received null stack argument!\n");
        exit(1);
    }

    /* make sure the stack isn't empty */
    if (StackIsEmpty(stack))
    {
        CL_ERROR("can't peek at the item on top of an empty stack!\n");
        return 0;
    }
    
    /* return the top item */
    return stack->items[stack->position];
}

/*!
  \brief Tests if the stack is empty.
*/
bool StackIsEmpty(const Stack* stack)
{
    /* check args */
    if (!stack)
    {
        CL_ERROR("received null stack argument!\n");
        exit(1);
    }
    
    if (stack->position < 0)
    {
        return true;
    }  
    
    return false;
}

/*!
  \brief Tests if the stack is full (at maximum capacity).
*/
bool StackIsFull(const Stack* stack)
{
    /* check args */
    if (!stack)
    {
        CL_ERROR("received null stack argument!\n");
        exit(1);
    }
        
    if (stack->position >= stack->capacity - 1)
    {
	return true;
    }
    
    return false;
}

/*!
  \brief returns the capacity of the stack. This is the maximum number of items that the stack can hold.
*/
unsigned int StackCapacity(const Stack* stack)
{
    if (!stack)
    {
        CL_ERROR("received null stack argument!\n");
        exit(1);
    }
    
    return stack->capacity;
}

/*!
  \brief returns the number of items currently in the stack.
*/
unsigned int StackNumItems(const Stack* stack)
{
    if (!stack)
    {
        CL_ERROR("received null stack argument!\n");
        exit(1);
    }
    
    return stack->position + 1;
}



