/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Test the custom linked list implementation used by XG.
*/

#include <string.h>

#include <cl.h>
#include <clio.h>
#include <xg.h>

/*!
  \todo Test the lists to make sure the operations completed successfully
*/

int main(int argc, char **argv)
{
    XGList*     list;
    XGListLink* link;

    XGList*     list2;
    XGList*     intersection_list;
    XGList*     union_list;
    XGList*     copy_list;
    
    CL_PRINTF("testing list\n");
    list = xg_list_default(xg_list_new());

    /* print the empty list */
    xg_list_print(list);
    
    /* add an item */
    CL_PRINTF("adding 5\n");
    xg_list_add_item_end(list, 5);
    
    /* print the list */
    CL_PRINTF("printing list\n");
    xg_list_print(list);
    CL_PRINTF("\n");
    
    /* adding more items */
    CL_PRINTF("adding 6\n");
    xg_list_add_item_end(list,6);

    /* print */
    CL_PRINTF("printing list\n");
    xg_list_print_debug(list);

    CL_PRINTF("adding 8\n");
    xg_list_add_item_end(list,8);
    CL_PRINTF("adding 1\n");
    xg_list_add_item_end(list,1);
    CL_PRINTF("adding 3\n");
    xg_list_add_item_end(list,3);
    
    /* print the list */
    CL_PRINTF("printing list\n");
    xg_list_print(list);
    CL_PRINTF("\n");
    
    /* remove an item by item (slow) */
    CL_PRINTF("removing by item (1)\n");
    xg_list_remove_item_slow(list, 1, NULL);

    /* print the list */
    CL_PRINTF("printing list\n");
    xg_list_print(list);
    CL_PRINTF("\n");

    /* test that item is gone */
    if (xg_list_contains(list, 1))
    {
	CL_ERROR("list contains item after removal\n");
	exit(1);
    }

    /* remove an item by link (fast) */
    link = list->first;
    CL_PRINTF("link at %u\n", link->item);
    CL_PRINTF("removing\n");
    xg_list_remove_item(list, link, NULL);
    CL_PRINTF("done\n");
    
    /* print the list */
    xg_list_print(list);
    CL_PRINTF("\n");
    
    /* remove an item by link (fast) */
    link = list->first;
    link = link->next;
    CL_PRINTF("link at %u\n", link->item);
    CL_PRINTF("removing\n");
    xg_list_remove_item(list, link, NULL);
    CL_PRINTF("done\n");
    
    /* print the list */
    xg_list_print(list);
    CL_PRINTF("\n");
    
    /* sort */
    CL_PRINTF("sort the list\n");
    list = xg_list_sort(list);
    CL_PRINTF("done\n");
    
    /* print the list */
    xg_list_print(list);
    CL_PRINTF("\n");
    
    /* add more items */
    xg_list_add_item_end(list,9);
    xg_list_add_item_end(list,2);
    xg_list_add_item_end(list,4);
    xg_list_add_item_end(list,5);
    
    /* print the larger list */
    xg_list_print(list);
    CL_PRINTF("\n");

    /* sort */
    CL_PRINTF("sort the list\n");
    list = xg_list_sort(list);
    CL_PRINTF("done\n");
    
    xg_list_print(list);
    CL_PRINTF("\n");

    /* make a second list */
    list2 = xg_list_default(xg_list_new());
    xg_list_add_item_end(list2, 3);
    xg_list_add_item_end(list2, 4);
    xg_list_add_item_end(list2, 9);
    xg_list_add_item_end(list2, 5);

    /* print the list */
    CL_PRINTF("list2:");
    xg_list_print(list2);
    CL_PRINTF("\n");

    /* copy list */
    CL_PRINTF("copy the list\n");
    copy_list = xg_list_default(xg_list_new());
    xg_list_copy(copy_list, list2);

    /* print the list */
    CL_PRINTF("copy_list:");
    xg_list_print(copy_list);
    CL_PRINTF("\n");

    /* check that list2 and copy_list are equal */
    if (xg_list_ordered_equal(list2, copy_list))
    {
	CL_PRINTF("copy is equal to original\n");
    }
    else
    {
	CL_ERROR("copy list differs from original\n");
	exit(1);
    }
    

    /* try the intersection of two lists */
    intersection_list = xg_list_intersection(list, list2);

    /* print the intersection */
    CL_PRINTF("intersection:");
    xg_list_print(intersection_list);
    CL_PRINTF("\n");

    /* try the union of two lists */
    union_list = xg_list_union(list, list2);

    /* print the union */
    CL_PRINTF("union:");
    xg_list_print(union_list);
    CL_PRINTF("\n");

    /* write the list to a file */
    {
	FILE*  fp;
	XGList* read_list;

	read_list = xg_list_default(xg_list_new());

	/* open a file for writing, write to it, then close it */
	CL_PRINTF("writing list : ");
	xg_list_print(list);
	CL_PRINTF("\n");

	fp = fopen("listtest.xg", "w");
	xg_list_write(list, fp);
	fclose(fp);

	/* open a file for reading, read from it, then close it */
	fp = fopen("listtest.xg", "r");
	xg_list_read(read_list, fp);
	fclose(fp);

	CL_PRINTF("read list : ");
	xg_list_print(read_list);
	CL_PRINTF("\n");

	/* check the two lists are equal */
	if (xg_list_ordered_equal(list, read_list))
	{
	    CL_PRINTF("reading list from file works\n");
	}
	else
	{
	    CL_ERROR("read list differs from original\n");
	    exit(1);
	}

	/* cleanup */
	xg_list_delete(read_list);
    }

    /* while the list is not empty, remove the first item */
    while (!xg_list_is_empty(list))
    {
	/* print list */
	xg_list_print(list);
	CL_PRINTF("\n");
	
	xg_list_remove_item(list, list->first, NULL);
    }
    
    /* print the value of the XGList* list */
    CL_PRINTF("list = %p\n", (void*) list);
    
    /* cleanup */
    xg_list_delete(list);
    xg_list_delete(list2);
    xg_list_delete(intersection_list);
    xg_list_delete(union_list);
    xg_list_delete(copy_list);

    CL_PRINTF("test done\n");

    return 0;
}
