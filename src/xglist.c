/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : A linked list implementation. Erg.
*/

#include <xg.h>

/*!
  \brief Mallocs space for a new XGList struct.
  
  \return A pointer to the newly allocated space.
*/
XGList* xg_list_new(void)
{
    return (XGList*) malloc(sizeof(XGList));
}

/*!
  \brief Frees the space used to store an existing XGList struct.
  
  \param list The list to free.
*/
void xg_list_delete(XGList* list)
{
    XGListLink* current;
    XGListLink* temp;

    /* QUIRK FIX A7 (doc/XG-REVIEW.md): deleting a NULL list was a
     * NULL-deref inside xg_list_test(). Callers legitimately use
     * delete-then-recreate; make delete(NULL) a no-op. */
    if (!list)
    {
	return;
    }

    if (!xg_list_test(list))
    {
	/* Batch 5 (session 21): a failed integrity test used to kill the
	 * host app. Deletion is best-effort cleanup from here on. */
	CL_ERROR("list failed test - best-effort delete\n");
    }
    
    current = list->first;
    
    while (current)
    {
	temp = current;
	current = current->next;
	xg_list_link_delete(temp);
    }
    
    free(list);
}

/*!
  \brief Copy the contents of a XGList struct to another.
  
  \param dest A pointer to the destination XGList struct, must already have
  been allocated.

  \param src The source XGList struct from which the data will be copied.

  \return A pointer to the destination struct.
*/
XGList* xg_list_copy(XGList* dest, const XGList* src)
{
    if (!src)
    {
	xg_list_delete(dest);
	return 0;
    }
    {
	XGListLink* current = 0;
	current = src->first;
	
	while (current)
	{
	    xg_list_add_item_end(dest, current->item);
	    current = current->next;
	}
    }

    return dest;
}

/*!
  \brief Sets the contents of a XGList stuct to sensible default values.
  
  \param list A pointer to the XGList struct to set.
  
  \return A pointer to defaulted list.
*/
XGList* xg_list_default(XGList* list)
{
    if (!list)
    {
	return 0;
    }
    
    list->length = 0;
    list->first = 0;
    list->last = 0;
    
    return list;
}

/*!
  \brief Prints the contents of a XGList struct to standard out.

  \param list A pointer to the list to print out.
*/
void xg_list_print(const XGList* list)
{
    XGListLink* current;
    
    current = list->first;
    
    printf("(%u) ", (unsigned int) list->length);
    while (current != 0)
    {
	printf("%u ", (unsigned int) current->item);
	current = current->next;
    }
}

void xg_list_print_debug(const XGList* list)
{
    XGListLink*  current = list->first;
    unsigned int i;
    
    printf("length=%u\n",
	   (unsigned int) list->length);
    
    printf("first=%p\n",
	   (void*) list->first);

    printf("last=%p\n",
	   (void*) list->last);

    for (i = 0 ; i < list->length ; i++)
    {
	xg_list_link_print_debug(current);
	current = current->next;
    }

    printf("list done\n");
}

/*!
  \brief Write a XGList struct to a file pointer.
 
  \param src The XGList struct containing the data to be written.
  
  \param file The file pointer to which to write the data.
*/
void xg_list_write(const XGList* src, FILE* file)
{
    XGListLink* current;
    
    current = src->first;
    
    fwrite(&src->length, sizeof(unsigned int), 1, file);
    
    while (current)
    {
	fwrite(&current->item, sizeof(unsigned int), 1, file);
	current = current->next;
    }
}

/*!
  \brief Reads a XGList structure from a file pointer.
  
  \param dest The XGList struct in which to place the read data
  
  \param file The file pointer from which to read the data

  \warning Assumes reading a list length > 10000 is evidence of a poorly
  formed list, and exits.
*/
void xg_list_read(XGList* dest, FILE* file)
{
    unsigned int i;
    unsigned int length;
    unsigned int temp;
    
    fread(&length, sizeof(unsigned int), 1, file);

    /* debug - a list this long is probably a bug */
    if (length > 10000)
    {
	printf("%s() : ERROR : list too long to read (length = %u)\n", __FUNCTION__, length);
	return;   /* Batch 5: refuse the corrupt payload, keep the host alive */
    }
    /* end debug */

    for (i = 0 ; i < length ; i++)
    {
	fread(&temp, sizeof(unsigned int), 1, file);
	xg_list_add_item_end(dest, temp);
    }
}

/*!
  \brief Checks if two XGList contain the same items in the same order.

  \param list0 The first XGList
  
  \param list1 The second XGList
  
  \return true, if the two XGList contain the same items in the same order,
  false otherwise.
*/
bool xg_list_ordered_equal(const XGList* list0, const XGList* list1)
{
    bool    result;
    XGListLink* list0_iterator;
    XGListLink* list1_iterator;

    result = true;
    
    /* compare length */
    if (list0->length != list1->length)
    {
	printf("%s() : length of lists differ\n", __FUNCTION__);
	result = false;
    }
    else
    {
	/* only compare elements if the length is the same */
	list0_iterator = list0->first;
	list1_iterator = list1->first;

	while (list0_iterator && list1_iterator)
	{
	    if (list0_iterator->item != list1_iterator->item)
	    {
		printf("%s() : list items differ\n", __FUNCTION__);
		result = false;
		break;
	    }
	    
	    list0_iterator = list0_iterator->next;
	    list1_iterator = list1_iterator->next;
	}
    }

    return result;
}

/*!
  \brief Checks if two XGList contain the same items in any order.

  \param list0 The first XGList

  \param list1 The second XGList

  \return true, if the XGList contain the same items in any order.

  \warning It's OK that this is real slow
*/
bool xg_list_out_of_order_equal(const XGList* list0, const XGList* list1)
{
    bool    result;
    XGListLink* list0_iterator;
    XGListLink* list1_iterator;

    result = true;

    /* compare length */
    if (list0->length != list1->length)
    {
	printf("%s() : length of lists differ\n", __FUNCTION__);
	result = false;
    }
    else
    {
	/* only compare elements if the length is the same */
		
	/* check if all entries in list0 also exist in list1 */
	list0_iterator = list0->first;
	while (list0_iterator)
	{
	    if (!xg_list_contains(list1, list0_iterator->item))
	    {
		printf("%s() : list0 item %u not present in list1\n", __FUNCTION__, (unsigned int) list0_iterator->item);
		result = false;
		break;
	    }
	    
	    list0_iterator = list0_iterator->next;
	}

	/* vice versa */
	list1_iterator = list1->first;
	while (list1_iterator)
	{
	    if (!xg_list_contains(list0, list1_iterator->item))
	    {
		printf("%s() : list1 item %u not present in list0\n", __FUNCTION__, (unsigned int) list1_iterator->item);
		result = false;
		break;
	    }
	    
	    list1_iterator = list1_iterator->next;
	}
    }

    return result;
}

/*!
  \brief Adds an item to this list. Item is added to start of the list.

  \param list The list to which the item will be added.

  \param item The item to add.

  \return A pointer to the item that was added.
*/
XGListLink* xg_list_add_item_start(XGList* list, unsigned int item)
{
    if (list == NULL)
    {
	CL_ERROR("adding item to null list\n");
	return NULL;   /* Batch 5: caller bug - report, return NULL, do not abort */
    }

    if (xg_list_is_empty(list)) /* list is empty */
    {
	
	list->first = xg_list_link_default(xg_list_link_new());
	list->first->item = item;
	list->last = list->first;
    }
    else
    { 
	XGListLink* old_first = list->first;
	list->first = xg_list_link_default(xg_list_link_new());
	list->first->item = item;
	list->first->next = old_first;
	old_first->prev = list->first;
    }
    list->length++;
    
    return list->first;
}

/*!
  \brief Adds an item to this list. Item is added to end of the list.

  \param list The list to which the item will be added.

  \param item The item to add.

  \return A pointer to the item that was added.
*/
XGListLink* xg_list_add_item_end(XGList* list, unsigned int item)
{
    if (list == NULL)
    {
	CL_ERROR("adding item to null list\n");
	return NULL;   /* Batch 5: caller bug - report, return NULL, do not abort */
    }    

    if (xg_list_is_empty(list))
    {
	
	list->first = xg_list_link_default(xg_list_link_new());
	list->first->item = item;
	list->last = list->first;
    }
    else
    { 
	XGListLink* old_last = list->last;
	list->last = xg_list_link_default(xg_list_link_new());
	list->last->item = item;
	list->last->prev = old_last;
	old_last->next = list->last;
    }
    list->length++;
    
    return list->last;
}

XGListLink* xg_list_add_item_before(XGList* list, XGListLink* link, unsigned int item)
{
    XGListLink* new_link;
    
    if (xg_list_is_empty(list))
    {
	CL_ERROR("link cannot be part of list since list is empty\n");
	return NULL;   /* Batch 5 */
    }

    if (link == list->first)
    {
	/* if adding before the first element we need to update first */
	new_link = xg_list_link_default(xg_list_link_new());
	new_link->prev = NULL;
	new_link->item = item;
	new_link->next = list->first;
	list->first = new_link;
    }
    else
    {
	/* otherwise just chuck the new link between two existing ones */
	new_link = xg_list_link_default(xg_list_link_new());
	new_link->prev = link->prev;
	new_link->item = item;
	new_link->next = link;

	link->prev->next = new_link;
	link->prev = new_link;
    }
    
    list->length++;
    return new_link;
}

/*!
  \brief Replaces one item in a list with a new value.

  \param link The item in the list to replace.

  \param item The item to replace it with.

  \return A pointer to the item that was replaced. Always equal to the link parameter.
*/
XGListLink* xg_list_replace_item(XGListLink* link, unsigned int item)
{
    link->item = item;
    return link;
}

/*!
  \brief Removes an item from a list.

  \param list The list from which we delete an item.

  \param link A pointer to the item to remove.

  \param protected_iterator An external pointer into this list that is
  reassigned (protected) should it point to the item deleted by this function.
*/
void xg_list_remove_item(XGList* list, XGListLink* link, XGListLink** protected_iterator)
{
    /* check if a iterator has been sent to be protected */
    if (protected_iterator)
    {
	/* check if it is in danger, if so move the iterator out of the way before we delete the element to which it points */	
	if (link == *protected_iterator)
	{
	    /* see if we can move it forward */
	    if ((*protected_iterator)->next)
	    {
		*protected_iterator = (*protected_iterator)->next;
	    }
	    else
	    {
		/* see if we can move it back */
		if ((*protected_iterator)->prev)
		{
		    *protected_iterator = (*protected_iterator)->prev;
		}
		else
		{
		    /* can't move iterator forward or back, we can't protect the pointer */
		    printf("%s() : WARNING : deleting node %u from the list : ", __FUNCTION__, link->item);
		    xg_list_print(list);
		    printf(" iterator cannot be protected\n");
		}
	    }
	}
    }
    
    if (link == list->first) /* link at start of list */
    {
	if (link == list->last) /*start AND end */
	{
	    list->first = NULL;
	    xg_list_link_delete(link);
	    list->last = NULL;
	    list->length--;
	}
	else /* start AND NOT end */
        {
	    list->first = list->first->next;
	    list->first->prev = 0;
	    xg_list_link_delete(link);
	    list->length--;
	    /* return _first; */
        }
    }
    else /* link NOT at start */
    {
	if(link == list->last) /* link at END of list */
        {
	    list->last = link->prev;
	    link->prev->next = 0;
	    xg_list_link_delete(link);
	    list->length--;
        }
	else /* link in middle of list */
        {
	    link->prev->next = link->next;
	    link->next->prev = link->prev;
	    
	    xg_list_link_delete(link);
	    list->length--;
	}
    }
}

 /*!

  \brief Removes an item from a list. This function must first search for the
  item to remove within the list rather that being told where it is.

  \param list The list from which we delete an item.

  \param item A pointer to the item to remove.

  \param protected_iterator An external pointer into this list that is
  reassigned (protected) should it point to the item deleted by this function.
  
  \warning This function is O(n) due to the slow search for the item. If you
  know where it is, use the constant-time function xg_list_remove_item().
*/
void xg_list_remove_item_slow(XGList* list, unsigned int item, XGListLink** protected_iterator)
{
    XGListLink* iterator;
    XGListLink* temp;

    iterator = list->first;
    
    while (iterator)
    {
	if (iterator->item == item)
        {
	    temp = iterator;
	    iterator = iterator->next;

	    xg_list_remove_item(list, temp, protected_iterator);
        }
	else
        {
	    iterator = iterator->next;   
        }
    }
}

/*!

  \brief Malloc's and returns a new list which is the intersection of two
  other lists.

  \param list0 The first list.
  
  \param list1 The second list.

  \return The intersection list.
*/
XGList* xg_list_intersection(const XGList* list0, const XGList* list1)
{
    XGList*     intersection; 
    XGListLink* it0;          /* an iterator into list0 */
    XGListLink* it1;          /* an iterator into list1 */
    
    unsigned int i;
    unsigned int k;
    
    intersection = xg_list_default(xg_list_new());
    
    it0 = list0->first;
    
    for (i = 0 ; i < list0->length ; i++)
    {
	it1 = list1->first;
	for (k = 0 ; k < list1->length ; k++)
        {
	    if (it0->item == it1->item)
            {
		xg_list_add_item_end(intersection, it0->item);
            }
	    it1 = it1->next;
        }
	it0 = it0->next;
    }
    
    xg_list_remove_duplicates(intersection);

    return intersection;
}

/*!
  \brief Malloc's and returns a new list which is the union of two other lists.

  \param list0 The first list.

  \param list1 The second list.

  \return The union list.

  \warning If an item is in both lists, it will appear twice in the union.
*/
XGList* xg_list_union(const XGList* list0, const XGList* list1)
{
    XGList*      new_list;
    XGListLink* it0;
    XGListLink* it1;
    
    unsigned int i;
    
    new_list = xg_list_default(xg_list_new());
    it0 = list0->first;
    it1 = list1->first;
  
    for (i = 0 ; i < list0->length ; i++)
    {
	xg_list_add_item_end(new_list, it0->item);
	it0 = it0->next;
    }
    
    for (i = 0 ; i < list1->length ; i++)
    {
	xg_list_add_item_end(new_list, it1->item);
	it1 = it1->next; 
    }
    
    return new_list;
}

/*!
  \brief Finds the first item in a list that is not equal to a given item.

  \param list The list to search.

  \param item The item to check against.

  \return The value of the first list element that is not equal to item.
*/
unsigned int xg_list_first_not(const XGList* list, unsigned int item)
{
    XGListLink* current;
    
    current = list->first;
    
    while (current != 0)
    {
	if (current->item != item)
	    return current->item;
	else
	    current = current->next;
    }
    printf("%s() : Not found\n", __FUNCTION__);
    
    return (unsigned int) -1;
}

/*!
  \brief Checks if given list has no items.

  \param list The list to check.

  \return True, if the list is empty.
*/
bool xg_list_is_empty(const XGList* list)
{
    if (list)
    {
	return list->first == NULL;
    }
    else
    {
	CL_ERROR("checked emptyness of a null list\n");
	return true;   /* Batch 5: NULL reads as empty (safest fixed point) */
    }
}

/*!
  \brief Removes all dupicate entries in a given list.
  
  \param list The list from which to remove duplicates.
*/
void xg_list_remove_duplicates(XGList* list)
{
    XGListLink* this_iterator;
    XGListLink* rest_iterator;
    XGListLink* temp;

    temp = 0;

    this_iterator = list->first;
    while (this_iterator != 0)
    {
	rest_iterator = this_iterator->next;
	while (rest_iterator != 0)
        {
	    if (rest_iterator->item == this_iterator->item)
            {
		temp = rest_iterator;
	    }
	    rest_iterator = rest_iterator->next;
	    
	    if (temp != 0)
            {
		xg_list_remove_item(list, temp, NULL);
		temp = 0;
            }
        }
	this_iterator = this_iterator->next;
    }
}

/*!
  \brief Checks if a given list contains a given item.

  \param list The list to search.

  \param item The item to look for.

  \return True, if the item is contained within the list.
*/
bool xg_list_contains(const XGList* list, unsigned int item)
{
    XGListLink* iterator; 
    bool    result;

    /* false, until we find the item */
    result = false;
    
    /* search the list start to end */
    for (iterator = list->first ; iterator ; iterator = iterator->next)
    {
	if (iterator->item == item)
	{
	    result = true;
	    break;
	}
    }
    
    return result;
}

#if 0	/* D9 triage session 22: deliberately dormant 2007 code; git history holds it */
/*!
  \brief Inserts a given item into a list before another.

  \param list The list in which to insert the item.

  \param link The item before which the new item will be inserted.

  \param item The item to insert.

  \return A pointer to the item that was inserted.
*/
XGListLink* xg_list_insert_item_before(XGList* list, XGListLink* link, unsigned int item)
{
    /* if link is first in list */
    if (link == list->first)
    {
	link->prev = xg_list_link_default(xg_list_link_new());
	link->prev->item = item;
	link->prev->next = link;
	link->prev->prev = 0;
	list->first = link->prev;
    } 
    else
    {
	XGListLink* old_prev = link->prev;
	link->prev = xg_list_link_default(xg_list_link_new());
	link->prev->item = item;
	link->prev->next = link;
	link->prev->prev = old_prev;
	old_prev->next = link->prev;
    }
    list->length++;
    return link->prev; 
}
#endif

/*!

  \brief Finds the position in the list of the first instance of a given
  item. Function must search for the item.

  \param list The list to search.
  
  \param item An item.

  \return The position of the item within this list. -1 if the item is not found.
*/
unsigned int xg_list_index_of(const XGList* list, unsigned int item)
{
    XGListLink* iterator;
    unsigned int count;
    
    iterator = list->first;
    count = 0;
    
    while (iterator)
    {
	if (iterator->item == item)
	    return count;
	iterator = iterator->next;
	count++;
    }
    
    return (unsigned int) -1;   
}

/*!
  \brief Finds the item at a given position with a list.
  
  \param list The list to search.
  
  \param index The index of an item.
  
  \return The item at position index or (unsigned int)-1 if index is greater than the length of the list.
*/
unsigned int xg_list_item_at(const XGList* list, unsigned int index)
{
    XGListLink* iterator;
    unsigned int i;
    
    iterator = list->first;
    
    for (i = 0 ; i < index ; i++)
    {
	/* check for end of list */
	if (!iterator->next)
	{
	    return (unsigned int) -1;
	}
	
	iterator = iterator->next;
    }
    return (iterator->item);
}

/*!
  \brief Sorts a XGList struct from lowest to highest.

  \param list The list to sort.

  \return A pointer to the sorted list.
*/
XGList* xg_list_sort(XGList* list)
{
    XGList*       old_list;
    XGListLink*  old_list_iterator;
    XGListLink*  highest_item;
    unsigned int  highest_value;

    /* keep pointer to old list */
    old_list = list;
    
    /* make new list to store the sorted values */
    list = xg_list_default(xg_list_new());

    /* while the old is empty */
    while (!xg_list_is_empty(old_list))
    {
	/* find the highest item in the list */
	old_list_iterator = old_list->first;
	highest_item = 0;
	highest_value = 0;
	while (old_list_iterator)
	{
	    if (old_list_iterator->item >= highest_value)
	    {
		highest_value = old_list_iterator->item;
		highest_item = old_list_iterator;
	    }
	    old_list_iterator = old_list_iterator->next;
	}

	/* remove the item from the old list and add to the new list */
	xg_list_remove_item(old_list, highest_item, NULL);
	xg_list_add_item_end(list, highest_value);
    }
    
    xg_list_delete(old_list);

    return list;
}

/*!

  \brief Finds the highest item in a given list that is less than or equal to
  the value of limit.

  \param list The list in which to look.
  
  \param limit The highest value to return will not exceed this limit.

  \return A pointer to the highest item in the list.
*/
XGListLink* xg_list_highest(const XGList* list, unsigned int limit)
{
    XGListLink* iterator = 0;
    XGListLink* highest = 0;
    XGListLink* temp = 0;

    /* create a temporary highest that isnt very high */
    temp = (XGListLink*) malloc (sizeof(XGListLink));
    if (!temp)
    {
	CL_ERROR("xg_list_highest() : ERROR : out of memory\n");
	return NULL;
    }
    temp->item = 0;
    highest = temp;

    /* search list for highest node */
    iterator = list->first;
    while (iterator)
    {
	if (iterator->item > highest->item && iterator->item <= limit)
	{
	    highest = iterator;
	}
	
	iterator = iterator->next;
    }

    if (highest == temp)
    {
	/* Nothing was <= limit. The 2007 code freed `temp` and returned
	 * it anyway - a use-after-free whose recycled item-0 silently
	 * aliasing real node 0 (xg_lod_refine_add_detail then re-tried
	 * node 0 forever). Return NULL so callers can detect
	 * exhaustion. */
	xg_list_link_delete(temp);
	return NULL;
    }

    return highest;
}

XGListLink* xg_list_link_at(XGList* list, unsigned int index)
{
    unsigned int i;
    XGListLink*  link;

    link = list->first;

    for (i = 0 ; i < index ; i++)
    {
	link = link->next;
    }
    
    return link;
}

bool xg_list_test(XGList* list)
{
    bool result = true;

    /* check that an empty list has NULL  first and last pointers */
    if (list->length == 0)
    {
	if (list->first)
	{
	    CL_ERROR("empty list has non-null list->first (%p) \n", (void*) list->first);
	    result = false;
	}

	if (list->last)
	{
	    CL_ERROR("empty list has non-null list->last (%p) \n", (void*) list->last);
	    result = false;
	}
    }

    return result;
}
