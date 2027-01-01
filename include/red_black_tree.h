/* 
   This code was written by Emin Martinian.
   http://www.csua.berkeley.edu/~emin/source_code/red_black_tree/

   Modified by James Strauss 09/2003.
   http://www.csse.uwa.edu.au/~jamess/
*/

#ifndef __RED_BLACK_TREE_H
#define __RED_BLACK_TREE_H

/* #include <malloc.h> */
/* #include <stdlib.h> */
#include <stdio.h>


typedef struct rb_red_blk_node
{
    void* key;
    void* info;
    int red; /* if red=0 then the node is black */
    struct rb_red_blk_node* left;
    struct rb_red_blk_node* right;
    struct rb_red_blk_node* parent;
}
rb_red_blk_node;


/* Compare(a,b) should return 1 if *a > *b, -1 if *a < *b, and 0 otherwise */
/* Destroy(a) takes a pointer to whatever key might be and frees it accordingly */

/*  A sentinel is used for root and for nil.  These sentinels are */
/*  created when RBTreeCreate is called.  root->left should always */
/*  point to the node which is the root of the tree.  nil points to a */
/*  node which should always be black but has aribtrary children and */
/*  parent and no key or info.  The point of using these sentinels is so */
/*  that the root and nil nodes do not require special cases in the code */

typedef struct rb_red_blk_tree
{
    int (*Compare)(const void* a, const void* b); 
    void (*DestroyKey)(void* a);
    void (*DestroyInfo)(void* a);
    void (*PrintKey)(const void* a);
    void (*PrintInfo)(void* a);
    rb_red_blk_node* root;             
    rb_red_blk_node* nil;              
}
rb_red_blk_tree;

void rbIntDestroy(void* a);
int  rbIntCompare(const void* a, const void* b);
void rbIntPrint(const void* a);
void rbFloatDestroy(void* a);
int  rbFloatCompare(const void* a, const void* b);
void rbFloatPrint(const void* a);
void rbInfoPrint(void* a);
void rbInfoDestroy(void *a);

rb_red_blk_tree* rbTreeCreate(int (*CompFunc)(const void*, const void*), void (*DestFunc)(void*), void (*InfoDestFunc)(void*), void (*PrintFunc)(const void*), void (*PrintInfo)(void*));
rb_red_blk_node* rbTreeInsert(rb_red_blk_tree*, void* key, void* info);
void             rbTreePrint(rb_red_blk_tree*);
void             rbTreeDelete(rb_red_blk_tree* , rb_red_blk_node* );
void             rbTreeDestroy(rb_red_blk_tree*);
rb_red_blk_node* rbTreePredecessor(rb_red_blk_tree*,rb_red_blk_node*);
rb_red_blk_node* rbTreeSuccessor(rb_red_blk_tree*,rb_red_blk_node*);
rb_red_blk_node* rbTreeExactQuery(rb_red_blk_tree*, void*);
rb_red_blk_node* rbTreeLowestQuery(rb_red_blk_tree*);
int              rbTreeEmpty(rb_red_blk_tree*);

#endif
