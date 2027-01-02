/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 534 $
  $Date: 2014-07-25 01:22:38 +0800 (Fri, 25 Jul 2014) $

  Purpose : Functions operating on the XGMergeTree struct. Excluding those
            functions for building a XGMergeTree, found in
            xgmerge_tree_build.c
*/

#include <xg.h>

/*!
  \brief Mallocs space for a new XGmerge_tree struct.

  \return A pointer to the newly allocated space.
*/
XGMergeTree* xg_merge_tree_new(void)
{
    return (XGMergeTree*) CL_MALLOC(sizeof(XGMergeTree));
}

/*!
  \brief Frees the memory used by an existing XGMergeTree struct.
  
  \param mt A pointer to the XGMergeTree structure to free.
*/
void xg_merge_tree_delete(XGMergeTree* mt)
{
    unsigned int i;
    
    if (!mt)
    {
	return;
    }
    
    /* delete the nodes */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	xg_node_delete(&mt->nodes[i]);
    }
    
    free(mt->nodes);

    /*
      superroot is a pointer into the nodes array, so there is no need to free
      it as we have taken care of the nodes array already
    */

    xg_list_delete(mt->superroot_children);
    
    free(mt->edge_collapsers);
    
    free(mt->vertex_nodes);

    free(mt);
}

/*!
  \brief Copies the contents of one XGMergeTree struct to another.
  
  \param dest The destination XGMergeTree to which the data is copied.
  
  \param src The XGMergeTree from which the data is copied.
  
  \return A pointer to the destination XGMergeTree..
*/
XGMergeTree* xg_merge_tree_copy(XGMergeTree* dest, const XGMergeTree* src)
{
    dest = (XGMergeTree*) CL_MEMCPY(dest, src, sizeof(XGMergeTree));
    
    /* set destination superroot */
    dest->superroot = dest->nodes + (src->superroot - src->nodes);
    
    dest->superroot_children = xg_list_default(xg_list_new());
    xg_list_copy(dest->superroot_children, src->superroot_children);

    return dest;
}

/*!
  \brief Sets the contents of a XGMergeTree struct to sensible default values.
  
  \param mt The XGMergeTree struct to default.
  
  \return A pointer to the defaulted structure.
 */
XGMergeTree* xg_merge_tree_default(XGMergeTree* mt)
{
    mt->num_nodes = 0;
    mt->nodes = 0;
    mt->superroot = 0;
    mt->superroot_children = xg_list_default(xg_list_new());

    mt->max_level = 0;
    mt->min_level = 0;

    mt->size_edge_collapsers = 0;
    mt->edge_collapsers = 0;

    mt->size_vertex_nodes = 0;
    mt->vertex_nodes = 0;

    return mt;
}

/*!
  \brief Prints the contents of a XGMergeTree struct to standard out.
  
  \param mt A pointer to the XGMergeTree to print out.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_merge_tree_print(const XGMergeTree* mt)
{
    unsigned int i;
    
    printf("num_nodes = %u\n", mt->num_nodes);
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	if (mt->nodes[i].type == XG_NODE_TYPE_UNKNOWN)
	{ 
	    printf("node %u has unknown type\n", i);
	}
	else
	{
	    printf("%u:", i);
	    xg_node_print(mt->nodes + i);
	}
    }

    printf(" - superroot = %d\n", (mt->superroot - mt->nodes));
    printf(" - superroot_children =");
    xg_list_print(mt->superroot_children);
    printf("\n");

    printf(" - max_level = %u\n", mt->max_level);
    printf(" - min_level = %u\n", mt->min_level);
    
    printf(" - size_edge_collapsers = %u\n", mt->size_edge_collapsers);
    for (i = 0 ; i < mt->size_edge_collapsers ; i++)
    {
	printf("%u ", mt->edge_collapsers[i]);
    }
    printf("\n");

    printf(" - size_vertex_nodes = %u\n", mt->size_vertex_nodes);
    for (i = 0 ; i < mt->size_vertex_nodes ; i++)
    {
	printf("%u ", mt->vertex_nodes[i]);
    }
    printf("\n");

    return true;
}

/*!
  \brief Prints the edge_collapsers array from within a XGMergeTree.

  \param mt The merge_tree to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_merge_tree_print_edge_collapsers(const XGMergeTree* mt)
{
    unsigned int i;
    
    printf("size_edge_collapsers = %u\n", mt->size_edge_collapsers);
    for (i = 0 ; i < mt->size_edge_collapsers ; i++)
    {
	printf("%u ", mt->edge_collapsers[i]);
    }
    printf("\n");

    return true;
}

/*!
  \brief Prints the vertex_nodes array from within a XGMergeTree.

  \param mt The merge_tree to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_merge_tree_print_vertex_nodes(const XGMergeTree* mt)
{
    unsigned int i;
    
    printf("size_vertex_nodes = %u\n", mt->size_vertex_nodes);
    for (i = 0 ; i < mt->size_vertex_nodes ; i++)
    {
	printf("%u ", mt->vertex_nodes[i]);
    }
    printf("\n");

    return true;
}

/*!
  \brief Writes a merge-tree to an existing file pointer.

  \param mt The merge-tree to write.

  \param file The destination file pointer.
*/
void xg_merge_tree_write(const XGMergeTree* mt, FILE* file)
{
    unsigned int i;
    
    fwrite(&mt->num_nodes, sizeof(unsigned int), 1, file);
    
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	xg_node_write(mt->nodes + i, file);
    }

    /* instead of a pointer to the superroot, its index in the nodes array is
       written instead */
    {
	unsigned int superroot_index;
	superroot_index = mt->superroot - mt->nodes;
	fwrite(&superroot_index, sizeof(unsigned int), 1, file);
    }

    /* superroot_children */
    xg_list_write(mt->superroot_children, file);

    fwrite(&mt->max_level, sizeof(unsigned int), 1, file);
    fwrite(&mt->min_level, sizeof(unsigned int), 1, file);
    
    fwrite(&mt->size_edge_collapsers, sizeof(unsigned int), 1, file);
    for (i = 0 ; i < mt->size_edge_collapsers ; i++)
    {
	fwrite(mt->edge_collapsers + i, sizeof(unsigned int), 1, file);
    }
    
    fwrite(&mt->size_vertex_nodes, sizeof(unsigned int), 1, file);
    for (i = 0 ; i < mt->size_vertex_nodes ; i++)
    {
	fwrite(mt->vertex_nodes + i, sizeof(unsigned int), 1, file);
    }
}

/*!
  \brief Reads a merge-tree from an existing file pointer.

  \param dest A pointer to the destination XGMergeTree struct..

  \param file The source file pointer.
*/
void xg_merge_tree_read(XGMergeTree* dest, FILE* file)
{
    unsigned int i;
 
    fread(&dest->num_nodes, sizeof(unsigned int), 1, file);
    dest->nodes = (XGNode*) CL_MALLOC(dest->num_nodes * sizeof(XGNode));
    if (!dest->nodes)
    {
	CL_ERROR("xg_merge_tree_read() : ERROR : out of memory\n");
	return;
    }
    
    for (i = 0 ; i < dest->num_nodes ; i++)
    {
	xg_node_default(dest->nodes + i);
	xg_node_read(dest->nodes + i, file);
    }

    {
	unsigned int superroot_index;
	fread(&superroot_index, sizeof(unsigned int), 1, file);
    	dest->superroot = dest->nodes + superroot_index;
    }
    
    /* dest->superroot_children = xg_list_default(xg_list_new()); */
    xg_list_read(dest->superroot_children, file);

    fread(&dest->max_level, sizeof(unsigned int), 1, file);
    fread(&dest->min_level, sizeof(unsigned int), 1, file);

    fread(&dest->size_edge_collapsers, sizeof(unsigned int), 1, file);
    dest->edge_collapsers = (unsigned int *) CL_MALLOC(dest->size_edge_collapsers * sizeof(unsigned int));
    if (!dest->edge_collapsers)
    {
	CL_ERROR("xg_merge_tree_read() : ERROR : out of memory\n");
	return;
    }
    for (i = 0 ; i < dest->size_edge_collapsers ; i++)
    {
	fread(dest->edge_collapsers + i, sizeof(unsigned int), 1, file); 
    }

    fread(&dest->size_vertex_nodes, sizeof(unsigned int), 1, file);
    dest->vertex_nodes = (unsigned int *) CL_MALLOC(dest->size_vertex_nodes * sizeof(unsigned int));
    if (!dest->vertex_nodes)
    {
	CL_ERROR("xg_merge_tree_read() : ERROR : out of memory\n");
	return;
    }
    for (i = 0 ; i < dest->size_vertex_nodes ; i++)
    {
	fread(dest->vertex_nodes + i, sizeof(unsigned int), 1, file); 
    }
}

/*!
  \brief Tests the internal consistency of the XGMergeTree data structure.

  \param mt The merge_tree to test.

  \return True, if the XGMergeTree is internally consistent.

  \todo Code for checking whether the length of collapsed polygons is
  appropriate for each node is hard to write, comments are there
  instead. Might need to add XGNode.collapsed_edge_opposite_index.

  \todo Better comments.
*/
bool xg_merge_tree_test(const XGMergeTree* mt)
{
    unsigned int superroot_index;
    unsigned int i;
    unsigned int j;
    unsigned int parent;
    unsigned int test_node_index;
    XGNode*      test_node;
    bool         result;
    XGList*      unknown_nodes;

    CL_FUNCENTRY();

    /* init return value */
    result = true;

    /*
      check that superroot points to a node within the nodes array
    */
    XG_DEBUGPRINT("check superroot\n");
    superroot_index = mt->superroot - mt->nodes;
    
    if (superroot_index >= mt->num_nodes)
    {
	CL_ERROR("superroot incorrect (superroot = %p, nodes = %p, superroot_index = %u, num_nodes = %u\n",
		 (void*) mt->superroot,
		 (void*) mt->nodes,
		 superroot_index,
		 mt->num_nodes);
    }
    
    /*
      make sure that max_level is at least equal to min_level, should of
      course be higher
    */
    XG_DEBUGPRINT("check max_level >= min_level\n");
    if (mt->max_level < mt->min_level)
    {
	CL_ERROR("max_level (%u) is lower than min_level (%u)\n",
		 mt->max_level,
		 mt->min_level);
	result = false;
    }

    /*
      make sure all nodes have known types:

      create a list of all nodes with type UNKNOWN
      if the list isnt empty, produce an error
    */
    XG_DEBUGPRINT("check all nodes have known types\n");
    unknown_nodes = xg_list_default(xg_list_new());
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	if (mt->nodes[i].type == XG_NODE_TYPE_UNKNOWN)
	{
	    xg_list_add_item_end(unknown_nodes, i);
	}
    }

    if (!xg_list_is_empty(unknown_nodes))
    {
	CL_ERROR("there are nodes with unknown type\n");
	xg_list_print(unknown_nodes);
	
	result = false;
    }

    xg_list_delete(unknown_nodes);
        
    /*
      check that all nodes have a valid vertex_index
    */
    XG_DEBUGPRINT("check all nodes have a valid vertex_index\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];

	/*
	  superroots are artificially produced and do not have a vertex_index
	  disregard them
	*/
	if (test_node->type == XG_NODE_TYPE_SUPERROOT)
	{
	    continue;
	}

	/*
	  if the vertex index is -1, throw an error
	*/
	if (test_node->vertex_index == (unsigned int) -1)
	{
	    
	    CL_ERROR("node %u (type = %s) has vertex_index %u\n",
		     i,
		     xg_define_translate(test_node->type),
		     test_node->vertex_index);
	    result = false;
	}
    }
    
    /*
      check that all non-leaf nodes have a valid collapsed_vertex_index
    */	
    XG_DEBUGPRINT("check all nodes have a valid vertex_index\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];
	
	/*
	  leaf nodes exist prior to any collapses and therefore do not have a
	  collapsed_vertex_index, disregard them
	*/
	if (xg_node_is_leaf(test_node))
	{
	    continue;
	}

	/*
	  the superroot node not the product of a collapse and therefore has
	  no collapsed_vertex_index
	*/
	if (test_node->type == XG_NODE_TYPE_SUPERROOT)
	{
	    continue;   
	}

	/*
	  if the collapsed_vertex_index is -1. throw an error
	*/
	if (test_node->collapsed_vertex_index == (unsigned int) -1)
	{
	    CL_ERROR("node %u (type = %s) has collapsed_vertex_index %u\n",
		     i,
		     xg_define_translate(test_node->type),
		     test_node->collapsed_vertex_index);
	    result = false;
	}
    }
    
    /*
      check that all nodes with no children are leaf nodes
    */
    XG_DEBUGPRINT("check all nodes with no children are leafs\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];
	
	/* nothing we can do about unknown nodes */
	if (test_node->type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}

	/* superroots have children stored elsewhere (in mt->superroot_children) */
	if (test_node->type == XG_NODE_TYPE_SUPERROOT)
	{
	    continue;
	}
	
	/* if no children and not a leaf, throw an error */
	if ((test_node->children[0] == -1) && (test_node->children[1] == -1) && !xg_node_is_leaf(test_node))
	{
	    CL_ERROR("node %u has no children but is not a LEAF node (type is %s)\n",
		     i,
		     xg_define_translate(test_node->type));
	    
	    result = false;	
	}
    }
    
    /*
      check that all nodes with no parents are root nodes
    */
    XG_DEBUGPRINT("check all nodes with no parents are roots\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];
	
	/* nothing we can do about unknown nodes */
	if (test_node->type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}
	
	if (test_node->parent_index == ((unsigned int)-1) && !xg_node_is_root(test_node))
	{
	    CL_ERROR("node %u has no parent but is not a ROOT node (type is %s)\n",
		     i,
		     xg_define_translate(test_node->type));
	    
	    result = false;	
	}
    }
    
    /* check that all nodes with no parents are children of the superroot */
    XG_DEBUGPRINT("check all nodes with no parents are children of the superroot\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];

	/* nothing we can do about unknown nodes */
	if (test_node->type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}
	
	/* the superroot cannot be a child of the superroot, so ignore it */
	if (test_node->type == XG_NODE_TYPE_SUPERROOT)
	{
	    continue;
	}

	if (test_node->parent_index == ((unsigned int)-1)) /* if no parent */
	{
	    if (!xg_list_contains(mt->superroot_children, i)) /* if not in superroot's children list */
	    {
		CL_ERROR("node %u (type = %s) has no parent and is NOT present in mt->superroot_children\n",
			 i,
			 xg_define_translate(test_node->type));
		
		result = false;
	    }
	}
    }
    
    /*
      check that all nodes have a non-NULL siblings list
    */
    XG_DEBUGPRINT("check all nodes have a non-NULL siblings list\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];

	/* nothing we can do about unknown nodes */
	if (test_node->type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}
	
	/* root nodes can be excused too */
	if (xg_node_is_root(test_node))
	{
	    continue;
	}
	
	if (test_node->sibling == (unsigned int) -1)
	{
	    CL_ERROR("node %u has -1 sibling (type is %s)\n",
		     i,
		     xg_define_translate(test_node->type));
	    result = false;
	}
    }
    
    /* make sure that each node has correct collapsed_polygon_indices list */
    
    /* nothing we can do about unknown nodes */
    /* a leaf should have an empty list, but a non-leaf node can have no collapsed_polygon_indices if it was collapsing two boundary opposites */
    /* nodes that collapse boundary or boundary opposite edges will only have one collapsed_polygon */
    /* default case is two polygons in the collapsed_polygon_indices list */





    /* make sure each node can walk upward to a root */
    XG_DEBUGPRINT("check all nodes can walk upward to a root\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];
	test_node_index = i;
	
	/* nothing we can do about unknown nodes */
	if (test_node->type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}
	
	/* the superroot is above the roots and therefore cannot walk upward to a root */
	if (test_node->type == XG_NODE_TYPE_SUPERROOT)
	{
	    continue;
	}

	/*
	  while the test_node has a parent, follow the parent pointer
	*/
	while (test_node->parent_index != (unsigned int)-1)
	{
	    test_node_index = mt->nodes[test_node_index].parent_index;
	    test_node = &mt->nodes[test_node_index];
	}
	
	/* once we get to a node without a parent, check if it is a root */
	if (!xg_node_is_root(test_node))
	{
	    CL_ERROR("node %u could not walk up to a root\n", i);
	    result = false;
	}
    }
    
    /* make sure each node is its parent's child */
    XG_DEBUGPRINT("check all nodes are their parent's child\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];
	parent = test_node->parent_index;
	
	/* nothing we can do about unknown nodes */
	if (test_node->type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}
	
	/* root nodes have no parent so this test is not necessary */
	if (xg_node_is_root(test_node))
	{
	    continue;
	}
	
	/* superroot nodes have no parent, so this test is not necessary */
	if (xg_node_is_superroot(test_node))
	{
	    continue;
	}

	if (!xg_node_has_child(&mt->nodes[parent], i))
	{
	    CL_ERROR("node %u is not its parent's (%u) child, children are %u %u\n",
		     i,
		     parent,
		     mt->nodes[parent].children[0],
		     mt->nodes[parent].children[1]);
	    
	    result = false;
	}
    }
    
    /* make sure each node is its children's parent */
    XG_DEBUGPRINT("check all nodes are their children's parent\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];

	/* nothing we can do about unknown nodes */
	if (test_node->type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}
	
	/* leaf nodes have no children so this test is not necessary */
	if (xg_node_is_leaf(test_node))
	{
	    continue;
	}
	
	/* skip superroot, since its children (the roots) dont have parent indices */
	if (xg_node_is_superroot(test_node))
	{
	    continue;
	}

	/*
	  test all the children of this node, if the childs parent index
	  doesnt point back to this node, throw an error
	*/
	for (j = 0 ; j < 2 ; j++)
	{
	    if (mt->nodes[test_node->children[j]].parent_index != i)
	    {
		CL_ERROR("node %u is not its child's parent. child=%u, child-parent=%u\n",
			 i,
			 j,
			 mt->nodes[j].parent_index);
		result = false;
	    }
	}
    }
    
    /* make sure each node with children has two different children */
    XG_DEBUGPRINT("check all nodes with children have two different children\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];
	
	/* nothing we can do about unknown nodes, they have no children */
      	if (test_node->type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}
	
	/* leafs and leafroots have no children */
	if (test_node->type == XG_NODE_TYPE_LEAF || test_node->type == XG_NODE_TYPE_LEAFROOT)
	{
	    continue;
	}
	
	/* superroot children are stored elsewhere (in mt->superroot_children) */
	if (test_node->type == XG_NODE_TYPE_SUPERROOT)
	{
	    continue;
	}

	if (test_node->children[0] == test_node->children[1])
	{
	    CL_ERROR("nodes[%u] has two children that are the same : %u %u",
		     i,
		     test_node->children[0],
		     test_node->children[1]);
	    
	    result = false;
	}
    }
    
    /*
      make sure each node has a normal_cone with magnitude approximately
      one
    */
    XG_DEBUGPRINT("check all nodes have a normal_cone with magnitude approximately one\n");
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	test_node = &mt->nodes[i];

	/* nothing we can do about unknown nodes, they have no cone */
      	if (test_node->type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}
	
	if (cluNormalMagnitude(&test_node->normal_cone.direction) < XG_MIN_NORMAL_MAGNITUDE)
	{
	    CL_ERROR("nodes[%u].normal_cone.direction is not normalised (%f)\n", i, cluNormalMagnitude(&test_node->normal_cone.direction));
	    /* result = false; */
	}
    }

    /*
      make sure all the elements of the edge_collapsers array have sensible
      values
    */
    XG_DEBUGPRINT("check all elements of the edge_collapsers array have sensible values\n");
    for (i = 0 ; i < mt->size_edge_collapsers ; i++)
    {
	test_node = &mt->nodes[mt->edge_collapsers[i]];
	
	if (mt->edge_collapsers[i] == (unsigned int) -1)
	{
	    continue;
	}
	
	if (test_node->type == XG_NODE_TYPE_LEAF || test_node->type == XG_NODE_TYPE_LEAFROOT)
	{
	    CL_ERROR("edge_collapsers[%u] = %u, nodes[%u].type = %s\n",
		     i,
		     mt->edge_collapsers[i],
		     mt->edge_collapsers[i],
		     xg_define_translate(test_node->type));
	    result = false;
	}
    }

    CL_FUNCEXIT();
    
    return result;
}

/*!
  \brief This function is used to check the hierarchy of the merge_tree as
  it is being built.

  \param mt The merge_tree to test.

  \return true, if the hierarchy of the merge-tree is correct.

  \todo Add superroot testing.
*/
bool xg_merge_tree_test_hierarchy(const XGMergeTree* mt)
{
    unsigned int i = 0;
    bool result = true;

    CL_FUNCENTRY();
    
    /* make sure each node is its parent's child */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	unsigned int parent = 0;
	parent = mt->nodes[i].parent_index;
	if (parent != (unsigned int)-1)
	{
	    if (!xg_node_has_child(&mt->nodes[parent], i))
	    {
		CL_ERROR("node %u is not its parent's child, parent = %u\n",
			 i,
			 parent);
		
		result = false;
	    }
	}
    }
    
    /* make sure each node is its children's parent */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	if (!xg_node_is_leaf(&mt->nodes[i]))
	{
	    /* child 0 */
	    if (mt->nodes[i].children[0] != (unsigned int) -1)
	    {
		/* child is not -1, so we can test it */
		if (mt->nodes[mt->nodes[i].children[0]].parent_index != i)
		{
		    CL_ERROR("node %u is not its child's parent\n", i);
		    CL_ERROR("child = %u, child's parent = %u\n",
			     mt->nodes[i].children[0],
			     mt->nodes[mt->nodes[i].children[0]].parent_index);
		    
		    result = false;
		}
	    }
	    
	    /* child 1 */
	    if (mt->nodes[i].children[1] != (unsigned int) -1)
	    {
		/* child is not -1, so we can test it */
		if (mt->nodes[mt->nodes[i].children[1]].parent_index != i)
		{
		    CL_ERROR("node %u is not its child's parent\n", i);
		    CL_ERROR("child = %u, child's parent = %u\n",
			     mt->nodes[i].children[1],
			     mt->nodes[mt->nodes[i].children[1]].parent_index);
		    
		    result = false;
		}
	    }
	}
    }
    
    if (result)
    {
	printf("%s() : END, returning true\n", __FUNCTION__);
    }
    else
    {
	printf("%s() : END, returning false\n", __FUNCTION__);
    }

    CL_FUNCEXIT();

    return result;
}

/*!
  \brief Adds the nodes in the merge_tree that exist N generations below
  the given base_node to an existing list.

  \param mt The merge_tree to search.

  \param base_node The node in the merge_tree at which the traversal starts.

  \param num_generations The number of generations beneath the base_node to
  traverse.

  \param result The list to which the nodes are added.

  \note used in xg_merge_tree_Intralink()
*/
void xg_merge_tree_generation_n_children(const XGMergeTree* mt, const unsigned int base_node, const unsigned int num_generations, XGList* result)
{
#if 0
    printf("%s() : %u, %u\n", __FUNCTION__, base_node, num_generations);
#endif

    if (num_generations == 0)
    {
	xg_list_add_item_end(result, base_node);
	
#if 0
	/* debug */
	printf("added %u\n", base_node);
	xg_list_print(result);
	printf("\n");
	/* debug end */
#endif
    }
    else
    {
	if (!xg_node_is_leaf(&mt->nodes[base_node]))
	{
	    xg_merge_tree_generation_n_children(mt, mt->nodes[base_node].children[0], num_generations - 1, result);
	    xg_merge_tree_generation_n_children(mt, mt->nodes[base_node].children[1], num_generations - 1, result);
	}
    }
}


/*
  \brief Finds the nodes in a merge_tree that exist up to N generations below
  the base_node and adds them to an existing list named result.

  \param mt The merge tree to check.

  \param base_node The node from which the search is started.

  \param num_generations The maximum number of generations to search.

  \param result The list to which the matching nodes are added.

  \note Used by Jump split.
*/
void xg_merge_tree_generation_n_children_all(const XGMergeTree* mt, const unsigned int base_node, const unsigned int num_generations, XGList* result)
{
    unsigned int i = 0;
    
    for (i = 0 ; i < num_generations ; i++)
    {
	xg_merge_tree_generation_n_children(mt, base_node, i, result);
    }
}

/*!
  \brief Find the radius of the smallest bounding sphere from all nodes in
  a merge-tree

  \param mt The merge-tree to search.

  \return The radius of the smallest bounding sphere.
*/
float xg_merge_tree_min_sphere(const XGMergeTree* mt)
{
    unsigned int i = 0;
    float min_sphere = FLT_MAX;

    for (i = 0; i < mt->num_nodes ; i++)
    {
	if (mt->nodes[i].type == XG_NODE_TYPE_INTERNAL || mt->nodes[i].type == XG_NODE_TYPE_ROOT)
	{
	    if (mt->nodes[i].vertex_bound.radius < min_sphere)
	    {
		min_sphere = mt->nodes[i].vertex_bound.radius;
	    }
	}
    }  
    return min_sphere;
}

/*!
  \brief Find the radius of the largest bounding sphere from all nodes in a
  merge-tree

  \param mt The merge-tree to search.

  \return The radius of the largest bounding sphere.
*/
float xg_merge_tree_max_sphere(const XGMergeTree* mt)
{
   unsigned int i = 0;
   float max_sphere = -FLT_MAX; 
   
   for (i = 0; i < mt->num_nodes ; i++)
   {
       if (mt->nodes[i].vertex_bound.radius > max_sphere)
       {
	   max_sphere = mt->nodes[i].vertex_bound.radius;
       } 
   }
   return max_sphere;
}

/*!  \brief Trace upward in the merge-tree hierarchy using node parent
  indices, until we find a node with no parent.

  \param mt The merge-tree to search.
  
  \param node_index The node at which to begin the search.
  
  \return The index of the highest ancestor node.
*/
unsigned int xg_merge_tree_node_get_highest_ancestor(const XGMergeTree* mt, const unsigned int node_index)
{
    unsigned int ancestor = node_index;

    /*
      check that node_index is correct
    */
    if (node_index > mt->num_nodes)
    {
	CL_ERROR("Incorrect input parameter (node_index) : (%u)\n", node_index);
    }

    while (mt->nodes[ancestor].parent_index != (unsigned int) -1)
    {
	ancestor = mt->nodes[ancestor].parent_index;
    }
    
    return ancestor;
}

/*!
  \brief Trace upward in the merge-tree hierarchy using node parent
  indices, until we find a node that is in the ancestors list.
  
  \param mt The merge-tree to search.
  
  \param node_index The node at which to begin the search.
  
  \param ancestor_list The list of ancestors to match against.

  \return The index of the highest ancestor node.
*/
unsigned int xg_merge_tree_node_get_highest_ancestor_from_list(const XGMergeTree* mt, unsigned int node_index, XGList* ancestor_list)
{
    unsigned int parent = node_index;

    /*
      check that node_index is correct
    */
    if (node_index > mt->num_nodes)
    {
	CL_ERROR("Incorrect input parameter (node_index) : (%u)\n", node_index);
    }

    while (!xg_list_contains(ancestor_list, parent))
    {
	parent = mt->nodes[parent].parent_index;
    }
    
    return parent;
}

/*!
  \brief Searches the nodes of a merge tree for XG_NODE_TYPE_LEAF.
  
  \param mt The merge tree whose nodes will be checked

  \return The number of leaf nodes in the merge tree.
*/
unsigned int xg_merge_tree_count_leaf_nodes(const XGMergeTree* mt)
{
    unsigned int i;
    unsigned int count = 0;
        
    /*
      for every node in the nodes array, check if the node is a
      leaf and if so count it
    */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	if (mt->nodes[i].type == XG_NODE_TYPE_LEAF)
	{
	    count++;
	}
    }
    
    return count;
}

/*!
  \brief Searches the children of a Merge Tree's superroot for nodes of
  type XG_NODE_TYPE_LEAFROOT.
  
  \param mt The merge tree whose roots list will be checked

  \return The number of leafroot nodes in the merge tree's roots list.
*/
unsigned int xg_merge_tree_count_leafroot_nodes(const XGMergeTree* mt)
{
    unsigned int count = 0;
        
    /*
      for every child in the superroots children list, check if the node is a
      leafroot and if so count it
    */
    if (mt->nodes[mt->superroot->children[0]].type == XG_NODE_TYPE_LEAFROOT)
    {
	count++;
    }

    if (mt->nodes[mt->superroot->children[1]].type == XG_NODE_TYPE_LEAFROOT)
    {
	count++;
    }
    
    
    return count;
}

/*!
  \todo Docs
*/
unsigned int xg_merge_tree_count_no_parent_nodes(const XGMergeTree* mt)
{
    unsigned int i;
    unsigned int count = 0;
        
    /*
      for every node in the nodes array, check if the node has a parent_index
      == -1, if so count it
    */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	if (mt->nodes[i].parent_index == (unsigned int) -1)
	{
	    count++;
	}
    }
    
    return count;
}

/*!
  \brief Prints the number of nodes who descend from each node in the
  ancestor_list.

  \param mt The merge tree whose nodes to count.
  
  \param ancestor_list The list of ancestors.
  
  \return True, if the print preforms correctly, false otherwise.  
*/
bool xg_merge_tree_print_descendants_from_list(const XGMergeTree* mt, XGList* ancestor_list)
{
    unsigned int  num_roots;        /* the number of roots in the merge tree */
    unsigned int* root_counts;      /* a count of the number of descendents for each root node */
    unsigned int  total_count;      /* the total count of all descendents of any node */
    unsigned int  i;
    
    /* malloc a counts array to count nodes with each root as highest ancestor */
    num_roots = ancestor_list->length;
    root_counts = (unsigned int*) CL_MALLOC(num_roots * sizeof(unsigned int));
    if (!root_counts)
    {
	CL_ERROR("xg_merge_tree_print_descendants_from_list() : ERROR : out of memory\n");
	return false;
    }
    
    /* init counts */
    for (i = 0 ; i < num_roots ; i++)
    {
	root_counts[i] = 0;
    }    
    total_count = 0;
    
    /* find the highest ancestor of each node */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	unsigned int result;
	unsigned int result_index;
	
	result = xg_merge_tree_node_get_highest_ancestor_from_list(mt, i, ancestor_list);
	result_index = xg_list_index_of(ancestor_list, result);
	
	root_counts[result_index] += 1;
	total_count++;
    }
    
    /* print out the counts */
    for (i = 0 ; i < num_roots ; i++)
    {
	printf("root %u (%u) has %u active children\n",
	       i,
	       xg_list_item_at(ancestor_list, i),
	       root_counts[i]);
    }
    
    printf("total_count = %u\n", total_count);
    
    /* cleanup */
    free(root_counts);

    return true;
}

/*!
  \brief Finds the total sphere volume of all nodes in the given merge tree.
  
  \param mt A given merge tree.
  
  \return The total volume.
*/
float xg_merge_tree_sphere_volume_total(const XGMergeTree* mt)
{
    unsigned int i;
    float        volume;
    
    volume = 0;

    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	volume += cluSphereVolume(&mt->nodes[i].vertex_bound);
    }

    return volume;
}

/*!
  \brief Finds the total sphere volume of all nodes of a given depth in the
  given merge tree.

  \param mt A given merge tree.

  \param depth The depth of the nodes to count.

  \return 
*/
float xg_merge_tree_sphere_volume_at_depth(const XGMergeTree* mt, unsigned int depth)
{
    unsigned int i;
    float        volume;
    
    volume = 0;

    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	if (mt->nodes[i].depth == depth)
	{
	    volume += cluSphereVolume(&mt->nodes[i].vertex_bound);
	}
    }
    
    return volume;
}
