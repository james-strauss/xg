#include <stdlib.h>
#include <red_black_tree.h>

int main()
{
    int option = 0;
    int newKey = 0;
    int* newInt = 0;
    rb_red_blk_node* newNode;
    rb_red_blk_tree* tree;
    
    tree = rbTreeCreate(rbIntCompare, rbIntDestroy, rbInfoDestroy, rbIntPrint, rbInfoPrint);
    
    while (option != 9)
    {
	printf("choose one of the following:\n");
	printf("(1) add to tree\n(2) delete from tree\n(3) query\n");
	printf("(4) find predecessor\n(5) find sucessor\n(6) get lowest\n");
	printf("(7) remove lowest\n(8) print tree\n(9) quit\n");
	scanf("%i",&option);
	
 	switch(option)
	{
	case 1:
	    {
		printf("type key for new node\n");
		scanf("%i",&newKey);
		newInt=(int*) malloc(sizeof(int));
		*newInt=newKey;
		rbTreeInsert(tree,newInt,0);
	    }
	    break;
	
	case 2:
	    {
		printf("type key of node to remove\n");
		scanf("%i",&newKey);
		if ( ( newNode=rbTreeExactQuery(tree,&newKey ) ) )
		    rbTreeDelete(tree,newNode);
		else
		    printf("key not found in tree, no action taken\n");
	    }
	    break;
	    
	case 3:
	    {
		printf("type key of node to query for\n");
		scanf("%i",&newKey);
		if ( ( newNode = rbTreeExactQuery(tree,&newKey) ) ) 
		{
		    printf("data found in tree at location %p\n", (void *)newNode);
		}
		else
		{
		    printf("data not in tree\n");
		}
	    }
	    break;
	    
	case 4:
	    {
		printf("type key of node to find predecessor of\n");
		scanf("%i",&newKey);
		if ( ( newNode = rbTreeExactQuery(tree,&newKey) ) )
		{
		    newNode=rbTreePredecessor(tree,newNode);
		    if(tree->nil == newNode)
		    {
			printf("there is no predecessor for that node (it is a minimum)\n");
		    }
		    else
		    {
			printf("predecessor has key %i\n",*(int*)newNode->key);
		    }
		}
		else
		{
		    printf("data not in tree\n");
		}
	    }
	    break;
	    
	case 5:
	    {
		printf("type key of node to find successor of\n");
		scanf("%i",&newKey);
		if ( (newNode = rbTreeExactQuery(tree,&newKey) ) )
		{
		    newNode=rbTreeSuccessor(tree,newNode);
		    if(tree->nil == newNode)
		    {
			printf("there is no successor for that node (it is a maximum)\n");
		    }
		    else
		    {
			printf("successor has key %i\n",*(int*)newNode->key);
		    }
		}
		else
		{
		    printf("data not in tree\n");
		}
	    }
	    break;
	    
	case 6:
	    {
		newNode = rbTreeLowestQuery(tree);

		if (newNode)
		{
		    printf("data found in tree at location %p\n", (void *)newNode);
		}
		else
		{
		    printf("empty tree\n");
		}
	    }
	    break;
	    
	case 7:
	    {
		newNode = rbTreeLowestQuery(tree);
		
		if (newNode)
		{
		    printf("data found in tree at location %p, removing\n", (void *)newNode);
		    rbTreeDelete(tree,newNode);
		}
		else 
		{
		    printf("empty tree\n");
		}
	    }
	    break;
	    
	case 8:
	    {
		rbTreePrint(tree);
	    }
	    break;

	case 9:
	    {
	    }
	    break;

	default:
	    {
		printf("Incorrect input\n");
	    }
	} /* end switch */
    } /* end while */
    rbTreeDestroy(tree);
    return 0; 
}




