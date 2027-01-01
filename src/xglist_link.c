/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Implementation of each link used in the linked list.
*/

#include <xg.h>

XGListLink* xg_list_link_new(void)
{
    return (XGListLink*)malloc(sizeof(XGListLink));
}

void xg_list_link_delete(XGListLink* link)
{
    free(link);
}

XGListLink* xg_list_link_copy(XGListLink* dest, const XGListLink* const src)
{
    return (XGListLink*)memcpy(dest, src, sizeof(XGListLink));
}

XGListLink* xg_list_link_default(XGListLink* link)
{
    if (!link)
    {
	return 0;
    }
    
    link->prev = 0;
    link->next = 0;
    link->item = (unsigned int) -1;
    
    return link;
}

void xg_list_link_print_debug(const XGListLink* link)
{
    printf("(%p)prev<-(%p)(item = %u)->next(%p)\n",
	   (void*) link->prev,
	   (void*) link,
	   link->item,
	   (void*) link->next);
}
