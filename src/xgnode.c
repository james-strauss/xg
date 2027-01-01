/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 523 $
  $Date: 2009-09-27 17:11:06 +0800 (Sun, 27 Sep 2009) $

  Purpose : Functions operating on the XGNode struct.
*/

#include <xg.h>

/*!
  \brief Mallocs space for a new XGnode struct

  \return A pointer to the new space
*/
XGNode* xg_node_new(void)
{
    return (XGNode*) CL_MALLOC(sizeof(XGNode));
}

/*!
  \brief Frees the space used by a XGNode struct

  \param node A pointer to the node to delete

  \todo Why is this empty?
*/
void xg_node_delete(XGNode* node)
{
}

/*!
  \brief Copies the contents of a XGNode struct from one node to another

  \param dest The destination node

  \param src The source node

  \return A pointer to the destination node
*/
XGNode* xg_node_copy(XGNode* dest, const XGNode* src)
{
    if (!src)
    {
	xg_node_delete(dest);
	return NULL;
    }
    
    dest->type = src->type;

    dest->depth = src->depth;
    dest->descendants = src->descendants;
    clCopyVertex(&dest->centroid, &src->centroid);

    dest->collapsed_edge_index = src->collapsed_edge_index;
    dest->vertex_index = src->vertex_index;
    
    dest->parent_index = src->parent_index;
    dest->sibling = src->sibling;
    dest->children[0] = src->children[0];
    dest->children[1] = src->children[1];
    
    dest->span_link_left = src->span_link_left;
    dest->span_link_right = src->span_link_right;
    
    clCopyNormal(&dest->normal, &src->normal);

    cluCopyCone(&dest->normal_cone, &src->normal_cone);

    cluCopySphere(&dest->vertex_bound, &src->vertex_bound);

    cluCopySphere(&dest->triangle_bound, &src->triangle_bound);

    dest->collapsed_vertex_index = src->collapsed_vertex_index;
    dest->collapsed_polygon_indices[0] = src->collapsed_polygon_indices[0];
    dest->collapsed_polygon_indices[1] = src->collapsed_polygon_indices[1];
    
    return dest;
}

/*!
  \brief Sets the contents of a XGNode struct to sensible default values.

  \param node A pointer to the XGNode struct to set to default.

  \return A pointer to the same struct.
*/
XGNode* xg_node_default(XGNode* node)
{
  if (!node)
  {
      return NULL;
  }
  
  node->type = XG_NODE_TYPE_UNKNOWN;

  node->depth = (unsigned int) 0;
  node->descendants = (unsigned int) 0;
  clDefaultVertex(&node->centroid);

  node->collapsed_edge_index = (unsigned int)-1;
  node->vertex_index = (unsigned int)-1;
  node->parent_index = (unsigned int)-1;

  node->sibling = (unsigned int) -1;
  node->children[0] = (unsigned int) -1;
  node->children[1] = (unsigned int) -1;

  node->span_link_left = (unsigned int)-1;
  node->span_link_right = (unsigned int)-1;
  clDefaultNormal(&node->normal);
  cluDefaultCone(&node->normal_cone);
  cluDefaultSphere(&node->vertex_bound);
  cluDefaultSphere(&node->triangle_bound);

  node->collapsed_vertex_index = (unsigned int)-1;
  node->collapsed_polygon_indices[0] = (unsigned int) -1;
  node->collapsed_polygon_indices[1] = (unsigned int) -1;

  return node;
}

/*!
  \brief Prints the contents of a XGNode struct to standard out.

  \param node A pointer to the node to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_node_print(const XGNode* node)
{
    /* print type */
    printf("type = %s\n", xg_define_translate(node->type));
    
    /* print depth and centroid */
    printf("depth=%u\n", (unsigned int) node->depth);
    printf("descendants=%u\n", (unsigned int) node->descendants);
    printf("centroid=");
    clPrintVertex(&node->centroid);

    /* print collapsed_edge_index, vertex_index and parent_index */
    printf("collapsed_edge_index=%u\n", (unsigned int) node->collapsed_edge_index);
    printf("vertex_index=%u\n", (unsigned int) node->vertex_index);
    printf("parent_index=%u\n", (unsigned int) node->parent_index);
    
    /* print sibling */
    printf("sibling=%u\n", node->sibling);
        
    /* print list of children */
    printf("children=%u %u\n", node->children[0], node->children[1]);
    
    /* print left and right intralinks */
    printf("left=%u,\tright=%u\n", (unsigned int) node->span_link_left, (unsigned int) node->span_link_right);
  
    /* print normal */
    printf("normal=");
    clPrintNormal(&node->normal);

    /* print normal cone */
    cluPrintCone(&node->normal_cone);

    /* print sphere_radius */
    cluPrintSphere(&node->vertex_bound);
    cluPrintSphere(&node->triangle_bound);

    /* print collapsed_vertex_index */
    printf("collapsed_vertex_index=%u\n", (unsigned int) node->collapsed_vertex_index);
    
    /* print list of collapsed_polygon_indices */
    printf("collapsed_polygon_indices=%u %u\n", node->collapsed_polygon_indices[0], node->collapsed_polygon_indices[1]);

    return true;
}

/*!
  \brief Writes the contents of a XGNode struct to a file pointer.

  \param src The source XGNode to be written.

  \param file The file pointer to which to write the data.
 */
void xg_node_write(const XGNode* src, FILE* file)
{
    fwrite(&src->type, sizeof(unsigned int), 1, file);

    fwrite(&src->depth, sizeof(unsigned int), 1, file);
    fwrite(&src->descendants, sizeof(unsigned int), 1, file);
    clWriteVertex(&src->centroid, file);

    fwrite(&src->collapsed_edge_index, sizeof(unsigned int), 1, file);
    fwrite(&src->vertex_index, sizeof(unsigned int), 1, file);
    fwrite(&src->parent_index, sizeof(unsigned int), 1, file);

    fwrite(&src->sibling, sizeof(unsigned int), 1, file);
    fwrite(&src->children[0], sizeof(unsigned int), 1, file);
    fwrite(&src->children[1], sizeof(unsigned int), 1, file);
    fwrite(&src->span_link_left, sizeof(unsigned int), 1, file);
    fwrite(&src->span_link_right, sizeof(unsigned int), 1, file);
    clWriteNormal(&src->normal, file);
    cluWriteCone(&src->normal_cone, file);
    cluWriteSphere(&src->vertex_bound, file);
    cluWriteSphere(&src->triangle_bound, file);
    fwrite(&src->collapsed_vertex_index, sizeof(unsigned int), 1, file);
    fwrite(&src->collapsed_polygon_indices[0], sizeof(unsigned int), 1, file);
    fwrite(&src->collapsed_polygon_indices[1], sizeof(unsigned int), 1, file);
}

/*!
  \brief Reads the contents of a XGNode struct from a file pointer.

  \param dest The destination XGNode into which the data from the file is placed.

  \param file The file pointer from which to read the data.
 */
void xg_node_read(XGNode* dest, FILE* file)
{
    fread(&dest->type, sizeof(unsigned int), 1, file);

    fread(&dest->depth, sizeof(unsigned int), 1, file);
    fread(&dest->descendants, sizeof(unsigned int), 1, file);
    clReadVertex(&dest->centroid, file);

    fread(&dest->collapsed_edge_index, sizeof(unsigned int), 1, file);
    fread(&dest->vertex_index, sizeof(unsigned int), 1, file);
    fread(&dest->parent_index, sizeof(unsigned int), 1, file);

    fread(&dest->sibling, sizeof(unsigned int), 1, file);
    fread(&dest->children[0], sizeof(unsigned int), 1, file);
    fread(&dest->children[1], sizeof(unsigned int), 1, file);

    fread(&dest->span_link_left, sizeof(unsigned int), 1, file);
    fread(&dest->span_link_right, sizeof(unsigned int), 1, file);

    clReadNormal(&dest->normal, file);
    cluReadCone(&dest->normal_cone, file);
    cluReadSphere(&dest->vertex_bound, file);
    cluReadSphere(&dest->triangle_bound, file);

    fread(&dest->collapsed_vertex_index, sizeof(unsigned int), 1, file);

    fread(&dest->collapsed_polygon_indices[0], sizeof(unsigned int), 1, file);
    fread(&dest->collapsed_polygon_indices[1], sizeof(unsigned int), 1, file);
}

/*!
  \brief Determines if a node is a leaf.

  \param node The node to check.

  \returns true, if the node has type XG_NODE_TYPE_LEAF or XG_NODE_TYPE_LEAFROOT.
*/
bool xg_node_is_leaf(const XGNode* node)
{
    return (node->type == XG_NODE_TYPE_LEAF ||
	    node->type == XG_NODE_TYPE_LEAFROOT);
}

/*!
  \brief Determines if a node is a root.

  \param node The node to check.

  \returns true, if the node has type XG_NODE_TYPE_ROOT or XG_NODE_TYPE_LEAFROOT.
*/
bool xg_node_is_root(const XGNode* node)
{
    return (node->type == XG_NODE_TYPE_ROOT ||
	    node->type == XG_NODE_TYPE_LEAFROOT ||
	    node->type == XG_NODE_TYPE_SUPERROOT);
}

/*!
  \brief Determines if a node is a superroot.

  \param node The node to check.

  \returns true, if the node has type XG_NODE_TYPE_SUPERROOT.
*/
bool xg_node_is_superroot(const XGNode* node)
{
    return (node->type == XG_NODE_TYPE_SUPERROOT);
}

/*!
  \brief Determined if a node has the given child_index as a child.

  \param node The node whose children are checked.

  \param child_index The index of the child node to check for.

  \returns true, if the node has a child equal to child_index.
 */
bool xg_node_has_child(const XGNode* node, unsigned int child_index)
{
    if (node->children[0] == child_index)
    {
	return true;
    }

    if (node->children[1] == child_index)
    {
	return true;
    }

    return false;
}
