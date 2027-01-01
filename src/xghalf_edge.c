/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions operating on the XGHalfEdge struct.
*/

#include <xg.h>

/*!
  \brief Malloc space for a new half_edge.

  \return A pointer to the new half_edge.
*/
XGHalfEdge* xg_half_edge_new(void)
{
    return (XGHalfEdge*) CL_MALLOC(sizeof(XGHalfEdge));
}

/*!
  \brief Delete an existing XGHalfEdge struct.
  
  \param edge The half_edge to delete.
*/
void xg_half_edge_delete(XGHalfEdge* edge)
{
    if (!edge)
    {
	return;
    }
    free(edge);
}

/*!
  \brief Copy the contents of one XGHalfEdge to another.
  
  \param dest The destination XGHalfEdge.
  
  \param src The source XGHalfEdge.
  
  \return A pointer to the destination XGHalfEdge.
*/
XGHalfEdge* xg_half_edge_copy(XGHalfEdge* dest, const XGHalfEdge* src)
{
    if (!src)
    {
	xg_half_edge_delete(dest);
	return NULL;
    }
    
    dest = (XGHalfEdge*) CL_MEMCPY(dest, src, sizeof(XGHalfEdge));
    
    return dest;
}

/*!
  \brief Initialises a XGHalfEdge to sensible default values.
  
  \param edge The XGHalfEdge to initialise.
  
  \return A pointer to the XGHalfEdge.
 */
XGHalfEdge* xg_half_edge_default(XGHalfEdge* edge)
{
    if (edge == 0)
    {
	return NULL;
    }

    edge->end_vertex  = (unsigned int) -1;
    edge->left_face   = (unsigned int) -1;
    edge->prev        = (unsigned int) -1;
    edge->next        = (unsigned int) -1;
    edge->opposite    = (unsigned int) -1;
    edge->cost        = -1.0f;
    
    edge->collapsed   = false;
    edge->boundary    = false;
    edge->rb_tree_ptr = 0;
    
    return edge;
}

/*!
  \brief Compares the contents of two XGHalfEdge structs.
  
  \param edge0 The first XGHalfEdge
  
  \param edge1 The second XGHalfEdge
  
  \return true, if the XGHalfEdges are equal.
  
  \note Doesn't consider the rb_tree_ptr.
 */
bool xg_half_edge_equal(const XGHalfEdge* edge0, const XGHalfEdge* edge1)
{
    /* compare end_vertex */
    if (edge0->end_vertex != edge1->end_vertex)
    {
	return false;
    }

    /* compare left_face */
    if (edge0->left_face != edge1->left_face)
    {
	return false;
    }
    
    /* compare prev */
    if (edge0->prev != edge1->prev)
    {
	return false;
    }

    /* compare next */
    if (edge0->next != edge1->next)
    {
	return false;
    }

    /* compare opposite
     * C6 fix (session 21): omitted since 2007, so xg_topology_equal()
     * passed topologies whose half-edge OPPOSITE links differed -
     * exactly the field class the A2 corruption family mutates */
    if (edge0->opposite != edge1->opposite)
    {
	return false;
    }

    /* compare cost */
    if (edge0->cost != edge1->cost)
    {
	return false;
    }

    /* compare collapsed */
    if (edge0->collapsed != edge1->collapsed)
    {
	return false;
    }

    /* compare boundary */
    if (edge0->boundary != edge1->boundary)
    {
	return false;
    }
    
    /* dont consider rb_red_blk_node* rb_tree_ptr */

    return true;
}

/*!
  \brief Print the contents of a XGHalfEdge to stdout.

  \param edge The edge to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_half_edge_print(const XGHalfEdge* edge)
{
    printf("ev=%u,\tl=%u,\tp=%u,\tn=%u,\to=%u,\tc=%f,\t",
	   edge->end_vertex,
	   edge->left_face,
	   edge->prev,
	   edge->next,
	   edge->opposite,
	   edge->cost);
    
    if (edge->collapsed)
    {
	printf("COLLAPSED");
    }
    else
    {
	printf("NOT_COLLAPSED");
    }
    
    printf("\t");
    
    if (edge->boundary)
    {
	printf("BOUNDARY");
    }
    else
    {
	printf("NOT_BOUNDARY");
    }
    
    printf("\t");

    if (edge->rb_tree_ptr)
    {
	printf("rb_tree_ptr NOT NULL");
    }
    else
    {
	printf("rb_tree_ptr NULL");
    }

    return true;
}

/*!
  \brief Write the contents of a XGHalfEdge to a file pointer.
  
  \param src The edge to write.
  
  \param file The file pointer to write.
  
  \note Doesn't write rb_tree_ptr.
*/
void xg_half_edge_write(const XGHalfEdge* src, FILE* file)
{
    fwrite(&src->end_vertex, sizeof(unsigned int), 1, file);
    fwrite(&src->left_face, sizeof(unsigned int), 1, file);
    fwrite(&src->prev, sizeof(unsigned int), 1, file);
    fwrite(&src->next, sizeof(unsigned int), 1, file);
    fwrite(&src->opposite, sizeof(unsigned int), 1, file);
    fwrite(&src->cost, sizeof(float), 1, file);
  
    fwrite(&src->collapsed, sizeof(bool), 1, file);
    fwrite(&src->boundary, sizeof(bool), 1, file);
    /* dont write rb_tree_ptr */
}

/*!
  \brief Read the contents of a XGHalfEdge from a file pointer.
  
  \param dest The edge in which to store the read XGhaflEdge.
  
  \param file The file pointer from which to read.
  
  \note Doesn't read rb_tree_ptr.
*/
void xg_half_edge_read(XGHalfEdge* dest, FILE* file)
{
    fread(&dest->end_vertex, sizeof(unsigned int), 1, file);
    fread(&dest->left_face, sizeof(unsigned int), 1, file);
    fread(&dest->prev, sizeof(unsigned int), 1, file);
    fread(&dest->next, sizeof(unsigned int), 1, file);
    fread(&dest->opposite, sizeof(unsigned int), 1, file);
    fread(&dest->cost, sizeof(float), 1, file);
    
    fread(&dest->collapsed, sizeof(bool), 1, file);
    fread(&dest->boundary, sizeof(bool), 1, file);
    /* dont read rb_tree_ptr */
}
