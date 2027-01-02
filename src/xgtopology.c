/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 534 $
  $Date: 2014-07-25 01:22:38 +0800 (Fri, 25 Jul 2014) $

  Purpose : General functions operating on the XGtopology struct. Excluding
            the functions for building a XGTopology, which are found in
            xgtopology_build.c, and the functions for XGtopology splits and
            collapses, which are found in xgsplitcollapse.c
*/

#include <xg.h>

/*!
  \brief Mallocs space for a new XGtopology structure.

  \return A pointer to the new topology.

  \todo Eventually the XGhalf_edge data structure would be better using
  pointers to next, previous, opposite etc. A translation layer would be
  necessary when loading and saving.

  \todo Cleanup the ordering of functions in this file.
*/
XGTopology* xg_topology_new(void)
{
    return (XGTopology*) CL_MALLOC(sizeof(XGTopology));
}

/*!
  \brief Frees the space used by an existing XGTopology structure.

  \param topology The topology to delete.
*/
void xg_topology_delete(XGTopology* topology)
{
    if (!topology)
    {
	return;
    }
        
    free(topology->half_edges);

    xg_list_delete(topology->unused_vertices);
    
    clDeleteMesh(topology->mesh);
    
    free(topology);
}

/*!
  \brief Copies the internals of a topology structure to another topology.

  \param dest The destination of the copy.

  \param src The source topology.

  \return A pointer to the destination.
*/
XGTopology* xg_topology_copy(XGTopology* dest, const XGTopology* const src)
{
    if (!(dest && src))
    {
	CL_ERROR("dest, src = %p, %p\n",
		 (void *) dest,
		 (void *) src);
	return NULL;   /* Batch 5: precondition misuse is reported, not lethal */
    }
    
    dest->num_half_edges = src->num_half_edges;

    dest->half_edges = (XGHalfEdge*) CL_MALLOC(dest->num_half_edges * sizeof(XGHalfEdge));
    if (!dest->half_edges)
    {
	/* Batch D2: report the partial copy (used to write through NULL) */
	CL_ERROR("xg_topology_copy() : ERROR : allocation failed - partial copy returned\n");
	return dest;
    }
    dest->half_edges = (XGHalfEdge*) CL_MEMCPY(dest->half_edges, src->half_edges, dest->num_half_edges * sizeof(XGHalfEdge)); 

    dest->num_collapsed_half_edges = src->num_collapsed_half_edges;
    
    xg_list_copy(dest->unused_vertices, src->unused_vertices);
    
    dest->mesh = clDefaultMesh(clNewMesh());
    dest->mesh = clCopyMesh(dest->mesh, src->mesh);
    
    return dest;
}

/*!
  \brief Sets the internals on a given XGTopology to logical default values.

  \param topology An existing topology to default.

  \return A pointer to the topology.
*/
XGTopology* xg_topology_default(XGTopology* topology)
{
    topology->num_half_edges = 0;
    topology->half_edges = 0;
    topology->num_collapsed_half_edges = 0;
    topology->unused_vertices = xg_list_default(xg_list_new());
    topology->mesh = 0;
    
    return topology;
}

/*!
  \brief Compares two XGTopology structs and returns TRUE iff the contents are equal.

  \param topology0 A topology.

  \param topology1 A topology.

  \return True, if the contents of the two XGTopology structs are equal.
  
  \todo Compare the topology->mesh.
*/
bool xg_topology_equal(const XGTopology* topology0, const XGTopology* topology1)
{
    unsigned int i;
    bool         result;

    CL_FUNCENTRY();

    result = true;

    /* compare the half_edges array */
    if (topology0->num_half_edges != topology1->num_half_edges)
    {
	XG_DEBUGPRINT("num_half_edges differ\n");
	result = false;
    }
    else
    {
	/* only check the contents of the half_edges array if the arrays are the same length */
	for (i = 0 ; i < topology0->num_half_edges ; i++)
	{
	    if (!xg_half_edge_equal(topology0->half_edges + i, topology1->half_edges + i))
	    {
		XG_DEBUGPRINT("half_edges[%u] differs\n", i);

		xg_half_edge_print(&topology0->half_edges[i]);
		printf("\n");
		xg_half_edge_print(&topology1->half_edges[i]);
		printf("\n");

		result = false;	
	    }
	}
    }    
    
    /* compare the num_collapsed_half_edges */
    if (topology0->num_collapsed_half_edges != topology1->num_collapsed_half_edges)
    {
	XG_DEBUGPRINT("num_collapsed_half_edges differ\n");
	result = false;
    }
    
    /* compare the unused_vertices lists */
    if (!xg_list_ordered_equal(topology0->unused_vertices, topology1->unused_vertices))
    {
	XG_DEBUGPRINT("unused_vertices arrays differ\n");
	result = false;
    }

    /* compare the meshes */
    /*
    if (!clMeshEqual(topology0->mesh, topology1->mesh))
    {
	CL_PRINTF("%s() : meshes differ\n", __FUNCTION__);
	result = false;
    }
    */

    CL_FUNCEXIT();

    return result;
}

/*!
  \brief Prints a topology to the terminal.
  
  \param topology The topology to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_topology_print(const XGTopology* topology)
{
    unsigned int i;
    
    CL_PRINTF("XGTopology\n");
    CL_PRINTF(" - %u half_edges\n",  topology->num_half_edges);
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	CL_PRINTF("%u:",  i);
	xg_half_edge_print(topology->half_edges + i);
	CL_PRINTF("\n");
    }
    CL_PRINTF(" - num_collapsed_half_edges = %u\n",  topology->num_collapsed_half_edges);
    CL_PRINTF(" - unused vertices "); xg_list_print(topology->unused_vertices);
    CL_PRINTF("\n");
    if (topology->mesh)
    {
	CL_PRINTF("topology has an associated mesh\n");
    }
    else
    {
	CL_PRINTF("topology has no associated mesh\n");
    }

    return true;
}

/*! 
  \brief Print a user specified list of edges from a given topology.

  \param topology The topology to print.

  \param list The list of edges from the topology to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_topology_print_edge_list(const XGTopology* topology, XGList* list)
{
    XGListLink* iterator;
    
    CL_PRINTF("XGTopology\n");
    CL_PRINTF(" - %u half_edges\n",  topology->num_half_edges);
    
    for (iterator = list->first ; iterator ; iterator = iterator->next)
    {
	CL_PRINTF("%u:",  iterator->item);
	xg_half_edge_print(&topology->half_edges[iterator->item]);
	CL_PRINTF("\n");
    }

    CL_PRINTF(" - unused vertices "); xg_list_print(topology->unused_vertices);
    CL_PRINTF("\n");
    
    if (topology->mesh)
    {
	CL_PRINTF("topology has an associated mesh\n");
    }
    else
    {
	CL_PRINTF("topology has no associated mesh\n");
    }
    
    return true;
}

/*!
  \brief Prints only those parts of the topology that are NOT collapsed.

  \param topology The topology to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_topology_print_uncollapsed_edges(const XGTopology* topology)
{
    unsigned int i;
    unsigned int count;
    
    CL_PRINTF("XGTopology\n");
    CL_PRINTF(" - %u half_edges\n",  topology->num_half_edges);
    count = 0;
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	if (!topology->half_edges[i].collapsed)
	{
	    CL_PRINTF("%u:",  i);
	    xg_half_edge_print(topology->half_edges + i);
	    CL_PRINTF("\n");
	    count++;
	}
    }
    CL_PRINTF(" - num_collapsed_half_edges = %u\n",  topology->num_collapsed_half_edges);
    CL_PRINTF(" - %u uncollapsed edges\n",  count);

    return true;
}

/*!
  \brief Print the list of edges in the region around a user specified edge
  from a given topology.
  
  \param topology The topology to print.

  \param edge_index The index of the edge at the center of the region to print
  
  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_topology_print_region(const XGTopology* topology, unsigned int edge_index)
{
    XGList*     region;
    XGListLink* iterator;

    if (topology->half_edges[edge_index].collapsed)
    {
	CL_ERROR("edge %u is collapsed\n",
		 edge_index);
	return true;
    }
    
    /* get the region and sort it */
    region = xg_topology_edge_region(topology, edge_index);
    region = xg_list_sort(region);

    /* print the half-edges in the region */
    for (iterator = region->first ; iterator ; iterator = iterator->next)
    {
	CL_PRINTF("%u:\t",  iterator->item);
	xg_half_edge_print(topology->half_edges + iterator->item);
	CL_PRINTF("\n");
    }
    
    xg_list_delete(region);
    
    return true;
}

/*
  \brief Find the list of edges in the region around the user specified edge
  and save the topology as a graph in the dot file format
  (http://www.graphviz.org)

  \param topology The topology of which the region is part.

  \param edge The edge at the centre of the required region.

  \param filename The filename of the dot file to create.

  \return True, if the print completes correctly. False, otherwise.

  \note As it turns out, the graphviz program is unable to layout the topology
  in a particularly readable way. Perhaps with more work the dot file could be
  made to contain more information which might allow graphviz to do a better
  job.

  \todo Manually position the node at the end of the edge just to the right of
  centre, then position the adjacent nodes in a circle around it.
*/
bool xg_topology_print_region_dot_file(const XGTopology* topology, unsigned int edge_index, char* filename)
{
    XGList*      region;
    XGListLink*  iterator;
    FILE*        out_file;
    unsigned int edge_opposite;

    CL_FUNCENTRY();

    if (topology->half_edges[edge_index].collapsed)
    {
	CL_ERROR("edge_index %u is collapsed\n", edge_index);
	return true;
    }
    
    /* get the edge opposite */
    edge_opposite = topology->half_edges[edge_index].opposite;

    /* get the region */
    region = xg_topology_edge_region(topology, edge_index);
    if (!region)
    {
	/* Batch 5: region walks report NULL on broken circulations */
	CL_ERROR("print_region_dot_file: region walk failed\n");
	return false;
    }
    
    /* print region */
    xg_list_print(region);
    CL_PRINTF("\n");
    
    /* open a FILE */
    out_file = fopen(filename, "w");
    if (!out_file)
    {
	CL_ERROR("Could not open file %s\n", filename);
	return true;
    }
    
    /* write to the file */
    fprintf(out_file, "digraph topology{\n");
    /* fprintf(out_file, "rankdir=LR;\n"); */
    fprintf(out_file, "size=\"10,10\"\n");
    fprintf(out_file, "node [shape = circle];\n");
    
    /* place the nodes */
    fprintf(out_file, "%u [label=\"%u\" pos=\"0,5\"];\n",
	    topology->half_edges[edge_opposite].end_vertex,
	    topology->half_edges[edge_opposite].end_vertex);
    fprintf(out_file, "%u [label=\"%u\" pos=\"5,5\"];\n",
	    topology->half_edges[edge_index].end_vertex,
	    topology->half_edges[edge_index].end_vertex);

    /* edges in the region */
    for (iterator = region->first ; iterator; iterator = iterator->next)
    {
	unsigned int current_edge;
	unsigned int start_vertex;
	unsigned int end_vertex;

	/* setup */
	current_edge = iterator->item;
	
	/* write first edge */
	end_vertex = topology->half_edges[current_edge].end_vertex;
	start_vertex = topology->half_edges[topology->half_edges[current_edge].opposite].end_vertex;

	if (current_edge == edge_index)
	{
	    fprintf(out_file, "%u -> %u [ label = \"%u\",color=red ];\n",
		    start_vertex,
		    end_vertex,
		    current_edge);
	}
	else
	{
	    fprintf(out_file, "%u -> %u [ label = \"%u\",color=blue ];\n",
		    start_vertex,
		    end_vertex,
		    current_edge);
	}
	
	/* remove first edge */
	xg_list_remove_item_slow(region, current_edge, &iterator);
	
	/* move to second edge */
	edge_index = topology->half_edges[current_edge].next;
		
	/* write second edge */
	end_vertex   = topology->half_edges[current_edge].end_vertex;
	start_vertex = topology->half_edges[topology->half_edges[current_edge].opposite].end_vertex;
	
	if (current_edge == edge_index)
	{
	    fprintf(out_file, "%u -> %u [ label = \"%u\",color=red ];\n",
		    start_vertex,
		    end_vertex,
		    current_edge);
	}
	else
	{
	    fprintf(out_file, "%u -> %u [ label = \"%u\",color=blue ];\n",
		    start_vertex,
		    end_vertex,
		    current_edge);
	}
	
	/* remove second edge */
	xg_list_remove_item_slow(region, current_edge, &iterator);
	
	/* move to third edge */
	edge_index = topology->half_edges[current_edge].next;
	
	/* write third edge */
	end_vertex   = topology->half_edges[current_edge].end_vertex;
	start_vertex = topology->half_edges[topology->half_edges[current_edge].opposite].end_vertex;
	
	if (current_edge == edge_index)
	{
	    fprintf(out_file, "%u -> %u [ label = \"%u\",color=red ];\n",
		    start_vertex,
		    end_vertex,
		    current_edge);
	}
	else
	{
	    fprintf(out_file, "%u -> %u [ label = \"%u\",color=blue ];\n",
		    start_vertex,
		    end_vertex,
		    current_edge);
	}

	/* remove third edge */
	xg_list_remove_item_slow(region, current_edge, &iterator);
    }
    
    fprintf(out_file, "}");
    
    /* close file */
    fclose(out_file);
    
    /* cleanup */
    xg_list_delete(region);
    
    CL_FUNCEXIT();
    return true;
}

/*! 
  \brief Write a topology to a file.

  \param topology The topology to write.

  \param file A file pointer to the destination file.
*/
void xg_topology_write(const XGTopology* topology, FILE* file)
{
    unsigned int i;
    
    fwrite(&topology->num_half_edges, sizeof(unsigned int), 1, file);
    
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	xg_half_edge_write(topology->half_edges + i, file);
    }
  
    fwrite(&topology->num_collapsed_half_edges, sizeof(unsigned int), 1, file);
    
    xg_list_write(topology->unused_vertices, file);
    clWriteMesh(topology->mesh, file);
}

/*!
  \brief Read a topology from a file.

  \param dest A destination for the topology.

  \param file A file pointer to the source file.

  \pre The topology pointer should be retrieved from
  xgDefaultTopology(xgNewTopology()).
*/
void xg_topology_read(XGTopology* dest, FILE* file)
{
    unsigned int i;

    fread(&dest->num_half_edges, sizeof(unsigned int), 1, file);
    
    dest->half_edges = (XGHalfEdge*) CL_MALLOC(dest->num_half_edges * sizeof(XGHalfEdge));
    if (!dest->half_edges)
    {
	CL_ERROR("xg_topology_read() : ERROR : out of memory\n");
	return;
    }
    
    for (i = 0 ; i < dest->num_half_edges ; i++)
    {
	xg_half_edge_read(&dest->half_edges[i], file);
    }
    fread(&dest->num_collapsed_half_edges, sizeof(unsigned int), 1, file);
    
    xg_list_read(dest->unused_vertices, file);
    
    dest->mesh = clDefaultMesh(clNewMesh());
    clReadMesh(dest->mesh, file);
}

/*!
  \brief Copies the region around a given edge from a topology into another
  XGTopology struct. Used if you want to locally alter the topology and
  analyse the results without permenently changing the topology.

  \param topology The original topology.
  
  \param edge_index The edge around which a region will be copied.
  
  \return A seperate XGTopology containing only the region around edge.

  \warning The topology does not contain a CLmesh* mesh. I just reproduces the
  half_edges and their interconnection.
  
  \warning Since the copied topology is much smaller, it uses smaller edge
  indices. The original value of edge would be incorrect. The value of the
  edge parameter is changed by the function.
*/
XGTopology* xg_topology_copy_region(const XGTopology* topology, unsigned int* edge_index)
{
    XGTopology*  result;          /* a new XGTopology containing only the region */
    XGList*      region;          /* the list of edges in the region around param edge */
    XGListLink*  iterator;        /* an iterator for looping on the region */
    unsigned int real_edge;       /* the index of the current working edge in the original topology */
    unsigned int copy_edge;       /* the index of the current working edge in the new small topology */
    
    /* get the edges in the region around edge and put them in a sorted list */
    region = xg_topology_edge_region(topology, *edge_index);
    region = xg_list_sort(region);
    
    /* start building the topology, everything but the half_edges should be okay at default values */
    result = xg_topology_default(xg_topology_new());
    result->num_half_edges = region->length;
    result->half_edges = (XGHalfEdge*) CL_MALLOC(result->num_half_edges * sizeof(XGHalfEdge));
    if (!result->half_edges)
    {
	/* callers of xg_topology_edge_region already handle NULL (Batch 5) */
	CL_ERROR("xg_topology_edge_region() : ERROR : out of memory\n");
	return NULL;
    }

    /* setup the half_edges */
    real_edge = 0;
    copy_edge = 0;

    for (iterator = region->first ; iterator ; iterator = iterator->next)
    {
	real_edge = iterator->item;
	
	xg_half_edge_default(&result->half_edges[copy_edge]);

	result->half_edges[copy_edge].end_vertex = topology->half_edges[real_edge].end_vertex;
	result->half_edges[copy_edge].left_face = topology->half_edges[real_edge].left_face;
	result->half_edges[copy_edge].prev = xg_list_index_of(region, topology->half_edges[real_edge].prev);
	result->half_edges[copy_edge].next = xg_list_index_of(region, topology->half_edges[real_edge].next);
	result->half_edges[copy_edge].opposite = xg_list_index_of(region, topology->half_edges[real_edge].opposite);

	result->half_edges[copy_edge].collapsed = topology->half_edges[real_edge].collapsed;
	result->half_edges[copy_edge].boundary = topology->half_edges[real_edge].boundary;	

	copy_edge++;
    }

    /* the index of the edge has changed */
    CL_PRINTF("pre-change edge = %u\n", *edge_index);
    *edge_index = xg_list_index_of(region, *edge_index);
    CL_PRINTF("post-change edge = %u\n", *edge_index);
    
    return result;
}

/*!
  \brief Begin a walk over the topology beginning at edge start_edge. The
  walk proceeds with the next edge and then the opposite edge. The walk
  continues until it returns to the start_edge. This function returns the list
  of edges touched during the walk including start_edge. As with all topology
  walking functions, the walk exit()'s if it touches more than
  XG_MAX_WALK_LENGTH edges.

  \param topology The topology over which to walk.
  
  \param start_edge The edge at which to start the walk.
  
  \note used by xg_topology_region()
*/
XGList* xg_topology_walk_next(const XGTopology* topology, unsigned int start_edge)
{
    XGList*      edges;
    unsigned int look_edge;
    
    edges = xg_list_default(xg_list_new());
    look_edge = start_edge;
    xg_list_add_item_end(edges, look_edge);
    
    look_edge = topology->half_edges[look_edge].next;
    xg_list_add_item_end(edges, look_edge);
    
    while ((topology->half_edges[look_edge].opposite != start_edge) && (edges->length < XG_MAX_WALK_LENGTH))
    { 
	look_edge = topology->half_edges[look_edge].opposite;
	/* ARRAY BOUNDS CHECK (A2 open-boundary residual, session 20):
	 * corrupt tangles can steer a walk onto an out-of-range index;
	 * dereferencing it would read (and later relabel) arbitrary
	 * memory. Abort via the same exit(1) path the length guard
	 * uses - interceptable by the verified-split machinery. */
	if (look_edge >= topology->num_half_edges)
	{
	    CL_ERROR("walked off the half-edge array (%u >= %u)\n",
		     look_edge, topology->num_half_edges);
	    xg_list_delete(edges);
	    return NULL;   /* Batch 5: broken circulation is reportable, not lethal */
	}
	xg_list_add_item_end(edges, look_edge);
	look_edge = topology->half_edges[look_edge].next;
	if (look_edge >= topology->num_half_edges)
	{
	    CL_ERROR("walked off the half-edge array (%u >= %u)\n",
		     look_edge, topology->num_half_edges);
	    xg_list_delete(edges);
	    return NULL;   /* Batch 5: broken circulation is reportable, not lethal */
	}
	xg_list_add_item_end(edges, look_edge);
    }
  
    if (edges->length >= XG_MAX_WALK_LENGTH)
    {
	XGListLink* dit;
	XGHalfEdge* hes = topology->half_edges;

	CL_ERROR("walked too long\n");
	xg_list_print(edges);
	CL_PRINTF("\n");

	/* forensic dump (session 20, A2 boundary-ring diagnosis):
	 * per-walked-half-edge state + its link targets, and a
	 * duplicate-visit report showing where the cycle closes */
	for (dit = edges->first ; dit ; dit = dit->next)
	{
	    unsigned int h = dit->item;
	    CL_PRINTF("he %5u: end_v %6u face %6u prev %6u next %6u opp %6u %s%s\n",
		      h,
		      hes[h].end_vertex, hes[h].left_face,
		      hes[h].prev, hes[h].next, hes[h].opposite,
		      hes[h].collapsed ? "COLLAPSED" : "         ",
		      hes[h].boundary ? " BOUNDARY" : "");
	}
	xg_list_delete(edges);
	return NULL;   /* Batch 5: broken circulation is reportable, not lethal */
    }
    
    return edges;
}

/*!
  \brief Begin a walk over the topology beginning at edge start_edge and
  ending at end_edge. The walk proceeds with the next edge and then the
  opposite edge. This function returns the list of edges touched during the
  walk including start_edge but not the end_edge. As with all topology walking
  functions, the walk exit()'s if it touches more than
  XG_MAX_WALK_LENGTH edges.

  \param topology The topology over which to walk.
  
  \param start_edge The edge at which to start the walk.
  
  \param end_edge The edge at which to end the walk.
  
  \todo Can the partial walk be the general case and the the full walk just be
  a special case where the end_edge == start_edge, that way we could have one
  function for both tasks
  
  \note used by xg_topology_region()
*/
XGList* xg_topology_walk_next_partial(const XGTopology* topology, unsigned int start_edge, unsigned int end_edge)
{
    XGList*      edges;
    unsigned int look_edge;
    
    edges = xg_list_default(xg_list_new());
    look_edge = start_edge;
    xg_list_add_item_end(edges, look_edge);
    
    look_edge = topology->half_edges[look_edge].next;
    xg_list_add_item_end(edges, look_edge);
    
    while ((topology->half_edges[look_edge].opposite != start_edge) && (topology->half_edges[look_edge].opposite != end_edge) && (edges->length < XG_MAX_WALK_LENGTH))
    { 
	look_edge = topology->half_edges[look_edge].opposite;
	xg_list_add_item_end(edges, look_edge);
	look_edge = topology->half_edges[look_edge].next;
	xg_list_add_item_end(edges, look_edge);
    }
    
    if (edges->length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	xg_list_print(edges);
	CL_PRINTF("\n");
	xg_list_delete(edges);
	return NULL;   /* Batch 5: broken circulation is reportable, not lethal */
    }
    
    return edges;  
}

/*!
  \brief Begin a walk over the topology beginning at edge
  start_edge. Reverse refers to the fact that the walk proceeds with the
  opposite edge and then the next edge, which goes the opposite direction
  around the end_vertex. This function returns the list of edges touched
  during the walk including start_edge. As with all topology walking
  functions, the walk exit()'s if it touches more than
  XG_MAX_WALK_LENGTH edges.

  \param topology The topology over which to walk.
  
  \param start_edge The edge at which to start the walk.  
  
  \note not used
*/
XGList* xg_topology_walk_next_reverse(const XGTopology* topology, unsigned int start_edge)
{
    XGList*      edges;
    unsigned int look_edge;
    
    edges = xg_list_default(xg_list_new());
    look_edge = start_edge;
    xg_list_add_item_end(edges, look_edge);
    
    look_edge = topology->half_edges[look_edge].opposite;
    xg_list_add_item_end(edges, look_edge);
    
    while ((topology->half_edges[look_edge].next != start_edge) && (edges->length < XG_MAX_WALK_LENGTH))
    { 
	look_edge = topology->half_edges[look_edge].next;
	xg_list_add_item_end(edges, look_edge);
	look_edge = topology->half_edges[look_edge].opposite;
	xg_list_add_item_end(edges, look_edge);
    }
    
    if (edges->length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	xg_list_print(edges);
	CL_PRINTF("\n");
	xg_list_delete(edges);
	return NULL;   /* Batch 5: broken circulation is reportable, not lethal */
    }
    
    return edges;
}

/*!
  \brief Begin a walk over the topology beginning at edge
  start_edge. Reverse refers to the fact that the walk proceeds with the
  opposite edge and then the next edge, which goes the opposite direction
  around the end_vertex. This function returns the last edge touched during
  the walk. As with all topology walking functions, the walk exit()'s if it
  touches more than XG_MAX_WALK_LENGTH edges.

  \param topology The topology over which to walk.
  
  \param start_edge The edge at which to start the walk.
  
  \note used in xg_topology_Build()
*/
unsigned int xg_topology_walk_next_reverse_last(const XGTopology* topology, unsigned int start_edge)
{
    unsigned int look_edge;
    unsigned int walk_length;
    XGHalfEdge*  half_edges;               /* keep a pointer to the half-edges for speed */
    
    half_edges = topology->half_edges;
    
    look_edge = half_edges[start_edge].opposite;
    walk_length = 1;
    
    while ((half_edges[look_edge].next != -1) && (half_edges[look_edge].next != start_edge) && (walk_length < XG_MAX_WALK_LENGTH))
    { 
	look_edge = half_edges[look_edge].next;
	look_edge = half_edges[look_edge].opposite;
	walk_length += 2;
    }
    
    if (walk_length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	return (unsigned int) -1;   /* Batch 5: failed walk sentinel */
    }
    
    return look_edge;  
}

/*!
  \brief Begin a walk over the topology beginning at edge start_edge.

  \param topology The topology over which to walk.

  \param start_edge The edge at which to start the walk.

  \return This function returns true if the function walks from the start_edge
  back to itself, without touching any collapsed edges along the way.

  \warning As with all topology walking functions, the walk exit()'s if it
  touches more than XG_MAX_WALK_LENGTH edges.
  
  \note used in xg_topology_test()
*/
bool xg_topology_walk_next_test(const XGTopology* topology, unsigned int start_edge)
{
    unsigned int look_edge;
    unsigned int walk_length;
    XGHalfEdge*  half_edges;               /* keep a pointer to the half-edges for speed */    
    
    half_edges = topology->half_edges;
    walk_length = 0;
    
    /* check if the start edge is collapsed */
    if (half_edges[start_edge].collapsed)
    {
	return false;
    }
    
    /* move to the next edge */
    look_edge = half_edges[start_edge].next;
    walk_length++;

    /* check if the next edge is collapsed */
    if (half_edges[look_edge].collapsed)
    {
	return false;
    }
    
    /* keep walking until edge opposite is the start edge or we have walked too long */
    while ((half_edges[look_edge].opposite != start_edge) && (walk_length < XG_MAX_WALK_LENGTH))
    {
	look_edge = half_edges[look_edge].opposite;
	if (half_edges[look_edge].collapsed)
	{
	    return false;
	}
	
	look_edge = half_edges[look_edge].next;
	if (half_edges[look_edge].collapsed)
	{
	    return false;
	}
	walk_length += 2;
    }
    
    /* one more jump to get from last edge back to the start */
    walk_length++;
    
    return (half_edges[look_edge].opposite == start_edge);
}

/*!
  \brief Begin a walk over the topology beginning at edge start_edge. The
  walk proceeds with the previous edge and then the opposite edge.
  
  \param topology The topology over which to walk.
  
  \param start_edge The edge at which to start the walk.

  \return This function returns the list of edges touched during the walk
  including start_edge.
  
  \warning As with all topology walking functions, the walk exit()'s if it
  touches more than XG_MAX_WALK_LENGTH edges.
  
  \note not used.
*/
XGList* xg_topology_walk_prev(const XGTopology* topology, unsigned int start_edge)
{
    XGList*      edges;
    unsigned int look_edge;
    XGHalfEdge*  half_edges; /* keep a pointer to the half-edges for speed */    
    
    half_edges = topology->half_edges;  

    edges = xg_list_default(xg_list_new());
    look_edge = start_edge;
    xg_list_add_item_end(edges, look_edge);
    
    look_edge = half_edges[look_edge].prev;
    xg_list_add_item_end(edges, look_edge);
    
    while ((half_edges[look_edge].opposite != start_edge) && (edges->length < XG_MAX_WALK_LENGTH))
    { 
	look_edge = half_edges[look_edge].opposite;
	xg_list_add_item_end(edges, look_edge);
	look_edge = half_edges[look_edge].prev;
	xg_list_add_item_end(edges, look_edge);
    }
    
    if (edges->length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	xg_list_print(edges);
	CL_PRINTF("\n");
	xg_list_delete(edges);
	return NULL;   /* Batch 5: broken circulation is reportable, not lethal */
    }
    
    return edges;
}

/*!
  \brief Begin a walk over the topology beginning at edge start_edge and
  ending at end_edge. The walk proceeds with the previous edge and then the
  opposite edge. This function returns the list of edges touched during the
  walk including start_edge but not the end_edge. As with all topology walking
  functions, the walk exit()'s if it touches more than
  XG_MAX_WALK_LENGTH edges.

  \param topology The topology over which to walk.
  
  \param start_edge The edge at which to start the walk.
  
  \param end_edge The edge at which to end the walk.
  
  \note not used
*/
XGList* xg_topology_walk_prev_partial(const XGTopology* topology, unsigned int start_edge, unsigned int end_edge)
{
    XGList*       edges;
    unsigned int look_edge;
    XGHalfEdge*  half_edges; /* keep a pointer to the half-edges for speed */
    
    half_edges = topology->half_edges;
    
    edges = xg_list_default(xg_list_new());
    look_edge = start_edge;
    xg_list_add_item_end(edges, look_edge);
    
    look_edge = half_edges[look_edge].prev;
    xg_list_add_item_end(edges, look_edge);
    
    while ((half_edges[look_edge].opposite != start_edge) && (half_edges[look_edge].opposite != end_edge) && (edges->length < XG_MAX_WALK_LENGTH))
    { 
	look_edge = half_edges[look_edge].opposite;
	xg_list_add_item_end(edges, look_edge);
	look_edge = half_edges[look_edge].prev;
	xg_list_add_item_end(edges, look_edge);
    }
    
    if (edges->length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	xg_list_print(edges);
	CL_PRINTF("\n");
	xg_list_delete(edges);
	return NULL;   /* Batch 5: broken circulation is reportable, not lethal */
    }
    
    return edges;
}

/*!
  \brief Begin a walk over the topology beginning at edge
  start_edge. Reverse refers to the fact that the walk proceeds with the
  opposite edge and then the previous edge, which goes the opposite direction
  around the start_vertex. This function returns the list of edges touched
  during the walk including start_edge. As with all topology walking
  functions, the walk exit()'s if it touches more than
  XG_MAX_WALK_LENGTH edges.
  
  \param topology The topology over which to walk.
  
  \param start_edge The edge at which to start the walk.
  
  \note not used
*/
XGList* xg_topology_walk_prev_reverse(const XGTopology* topology, unsigned int start_edge)
{
    XGList*      edges;
    unsigned int look_edge;
    XGHalfEdge*  half_edges; /* keep a pointer to the half-edges for speed */    
    
    half_edges = topology->half_edges;
    
    edges = xg_list_default(xg_list_new());
    look_edge = start_edge;
    xg_list_add_item_end(edges, look_edge);
    
    look_edge = half_edges[look_edge].opposite;
    xg_list_add_item_end(edges, look_edge);
    
    while ((half_edges[look_edge].prev != start_edge) && (edges->length < XG_MAX_WALK_LENGTH))
    { 
	look_edge = half_edges[look_edge].prev;
	xg_list_add_item_end(edges, look_edge);
	look_edge = half_edges[look_edge].opposite;
	xg_list_add_item_end(edges, look_edge);
    }
    
    if (edges->length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	xg_list_print(edges);
	CL_PRINTF("\n");
	xg_list_delete(edges);
	return NULL;   /* Batch 5: broken circulation is reportable, not lethal */
    }
    
    return edges;  
}

/*!
  \brief Begin a walk over the topology beginning at edge
  start_edge. Reverse refers to the fact that the walk proceeds with the
  opposite edge and then the previous edge, which goes the opposite direction
  around the end_vertex. This function returns the last edge touched during
  the walk. As with all topology walking functions, the walk exit()'s if it
  touches more than XG_MAX_WALK_LENGTH edges.

  \param topology The topology over which to walk.
  
  \param start_edge The edge at which to start the walk.
  
  \note used in xg_topology_build()
*/
unsigned int xg_topology_walk_prev_reverse_last(const XGTopology* topology, unsigned int start_edge)
{
    unsigned int look_edge;
    unsigned int walk_length;
    XGHalfEdge*  half_edges; /* keep a pointer to the half-edges for speed */        
    
    half_edges = topology->half_edges;
    
    look_edge = half_edges[start_edge].opposite;
    walk_length = 1;
    
    while ((half_edges[look_edge].prev != -1) && (half_edges[look_edge].prev != start_edge) && (walk_length < XG_MAX_WALK_LENGTH))
    { 
	look_edge = half_edges[look_edge].prev;
	look_edge = half_edges[look_edge].opposite;
	walk_length += 2;
    }
    
    if (walk_length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	return (unsigned int) -1;   /* Batch 5: failed walk sentinel */
    }
    
    return look_edge;   
}

/*!
  \brief Begin a walk over the topology beginning at edge start_edge. This
  function returns true if the function walks from the start_edge back to
  itself, without touching any collapsed edges along the way. As with all
  topology walking functions, the walk exit()'s if it touches more than
  XG_MAX_WALK_LENGTH edges.
  
  \param topology The topology over which to walk.
  
  \param start_edge The edge at which to start the walk.
  
  \note used in xg_topology_test()
*/
bool xg_topology_walk_prev_test(const XGTopology* topology, unsigned int start_edge)
{
    unsigned int look_edge;
    unsigned int walk_length;
    XGHalfEdge*  half_edges; /* keep a pointer to the half-edges for speed */      
    
    half_edges = topology->half_edges;
    walk_length = 0;

    /* check if the start edge is collapsed */
    if (half_edges[start_edge].collapsed)
    {
	return false;
    }

    /* move to the previous edge */
    look_edge = half_edges[start_edge].prev;
    walk_length++;

    /* check if the previous edge is collapsed */
    if (half_edges[look_edge].collapsed)
    {
	return false;
    }
    
    /* keep walking until an edge opposite is the start edge or we have walked too long */
    while ((half_edges[look_edge].opposite != start_edge) && (walk_length < XG_MAX_WALK_LENGTH))
    {
	look_edge = half_edges[look_edge].opposite;
	if (half_edges[look_edge].collapsed)
	{
	    return false;
	}
	
	look_edge = half_edges[look_edge].prev;
	if (half_edges[look_edge].collapsed)
	{
	    return false;
	}
	
	walk_length += 2;
    }
    
    /* one more jump to get from the last edge to the start edge */
    walk_length++;
    
    return (half_edges[look_edge].opposite == start_edge);  
}

/*!
  \brief Get all the vertices adjacent to edge->start_vertex.
  
  \param topology The topology in which this edge is present.

  \param edge The edge.

  \return A list of the vertices adjacent to edge->start_vertex.

  \todo Ensure this cannot return a list with duplicates. Hopefully get rid of
  the list remove duplicates function.

  \note used in xg_topology_TestValidCollapse()
*/
XGList* xg_topology_edge_get_adjacent_vertices_start_vertex(const XGTopology* topology, unsigned int edge)
{
    unsigned int look_edge;
    unsigned int edge_count;
    XGList*      adjacent_vertices;
    XGHalfEdge*  half_edges;        /* keep a pointer to the half-edges for speed */
    
    adjacent_vertices = xg_list_default(xg_list_new());
    
    half_edges = topology->half_edges;

    look_edge = half_edges[edge].prev;
    edge_count = 1;
    
    while ((half_edges[look_edge].opposite != edge) && (edge_count < XG_MAX_WALK_LENGTH))
    { 
	look_edge = half_edges[look_edge].opposite;
	xg_list_add_item_end(adjacent_vertices, half_edges[look_edge].end_vertex);
	look_edge = half_edges[look_edge].prev;
	edge_count+=2;
    }
    
    edge_count++;
    
    xg_list_remove_duplicates(adjacent_vertices);

    return adjacent_vertices;
}

/*!
  \brief Get all the vertices adjacent to edge->end_vertex.

  \param topology The topology in which this edge is present.

  \param edge The edge.

  \return A list of the vertices adjacent to edge->end_vertex.

  \note used in xg_topology_TestValidCollapse()
*/
XGList* xg_topology_edge_get_adjacent_vertices_end_vertex(const XGTopology* topology, unsigned int edge)
{
    unsigned int look_edge;
    unsigned int edge_count;
    XGList*      adjacent_vertices;
    XGHalfEdge*  half_edges;        /* keep a pointer to the half-edges for speed */
    
    adjacent_vertices = xg_list_default(xg_list_new());
    
    half_edges = topology->half_edges;
    
    look_edge = half_edges[edge].next;
    xg_list_add_item_end(adjacent_vertices, half_edges[look_edge].end_vertex);
    edge_count = 1;
    
    while ((half_edges[look_edge].opposite != edge) && (edge_count < XG_MAX_WALK_LENGTH))
    {
	if (half_edges[look_edge].opposite >= topology->num_half_edges)
	{
	    CL_ERROR("half_edges[%u].opposite = %u, num_half_edges = %u\n",
		     look_edge,
		     half_edges[look_edge].opposite,
		     topology->num_half_edges);
	    xg_list_print(adjacent_vertices);
	    printf("\n");
	}
	look_edge = half_edges[look_edge].opposite;

	if (half_edges[look_edge].next >= topology->num_half_edges)
	{
	    CL_ERROR("half_edges[%u].next = %u, num_half_edges = %u\n",
		     look_edge,
		     half_edges[look_edge].next,
		     topology->num_half_edges);
	    xg_list_print(adjacent_vertices);
	    printf("\n");
	}
	look_edge = half_edges[look_edge].next;
	xg_list_add_item_end(adjacent_vertices, half_edges[look_edge].end_vertex);
	edge_count+=2;
    }
    
    edge_count++;
    return adjacent_vertices;
}

/*!
  \brief Identify the region of edges around a given edge in a half-edge topology.

  \param topology The topology in which this edge is present.

  \param edge_index The edge whose region we identify.

  \return A list of all the edges in the region of the edge.
  
  \note It would be nice to devise a different algorithm for this function
  that does not produce duplicate entries in the list. That way we could get
  rid of the xg_list_remove_duplicates() call that appears at the end of this
  function. In reality, the topology may be in so many forms, that a robust
  algorithm that didnt produce duplicates might be very hard. For example, if
  the topology is just one triangle and its opposites, the duplicates would be
  many.
*/
XGList* xg_topology_edge_region(const XGTopology* topology, unsigned int edge_index)
{
    XGList*      region;        /* result */

    XGList*      temp0;         /* temporary intermediate results */
    XGList*      temp1;

    unsigned int eo_index;      /* index of the opposite edge */
    unsigned int en_index;      /*              next edge */
    unsigned int eon_index;     /*              opposite's next edge */
    unsigned int epo_index;     /*              previous's opposite edge */
    unsigned int eopo_index;    /*              opposite's previous's opposite edge */

    XGList*      e_walk;        /* record of the topology walk started from edge */
    XGList*      eo_walk;       /*                                          eo_index */ 
    XGList*      en_walk;       /*                                          en_index */
    XGList*      eon_walk;      /*                                          eon_index */
    
    XGHalfEdge*  half_edges;    /* keep a pointer to the half-edges for speed */
    
    /* setup */
    half_edges = topology->half_edges;
    eo_index   = half_edges[edge_index].opposite;
    en_index   = half_edges[edge_index].next;
    eon_index  = half_edges[eo_index].next;
    epo_index  = half_edges[half_edges[edge_index].prev].opposite;
    eopo_index = half_edges[half_edges[eo_index].prev].opposite;

    /* perform the walks around the local topology */
    e_walk    = xg_topology_walk_next(topology, edge_index);
    eo_walk   = xg_topology_walk_next(topology, eo_index);
    en_walk   = xg_topology_walk_next_partial(topology, epo_index, en_index);
    eon_walk  = xg_topology_walk_next_partial(topology, eopo_index, eon_index);

    /* Batch 5: walks now report broken circulations as NULL */
    if (!e_walk || !eo_walk || !en_walk || !eon_walk)
    {
	xg_list_delete(e_walk); xg_list_delete(eo_walk);
	xg_list_delete(en_walk); xg_list_delete(eon_walk);
	return NULL;
    }
    
    /* add the lists together */
    temp0 = xg_list_union(e_walk, eo_walk);
    temp1 = xg_list_union(en_walk, eon_walk);
    region = xg_list_union(temp0, temp1);
    
    /* cleanup */
    xg_list_delete(e_walk);
    xg_list_delete(eo_walk);
    xg_list_delete(en_walk);
    xg_list_delete(eon_walk);
    xg_list_delete(temp0);
    xg_list_delete(temp1);

    xg_list_remove_duplicates(region);

    return region;
}

/*!
  \brief Extended region

  Get list of verts that are adjacent to the start vertex of edge_index. Then
  finds all edges starting from verts in the list.
*/
XGList* xg_topology_edge_extended_region(const XGTopology* topology, unsigned int edge_index)
{
    XGListLink*  iterator;
    XGList*      adjacent_edges;
    XGList*      region;        /* result */

    XGHalfEdge*  half_edges;    /* keep a pointer to the half-edges for speed */
    
    /* setup */
    half_edges = topology->half_edges;
    
    /* init resulting region list */
    region = xg_list_default(xg_list_new());

    /* do an opposite-next walk starting at the edge_index */
    adjacent_edges = xg_topology_walk_opposite_next(topology, edge_index);

    for (iterator = adjacent_edges->first ; iterator ; iterator = iterator->next)
    {
	XGList*     extended_edges;
	XGListLink* ee_iterator;        /* extended_edges iterator */
	
	/* add this item to region */
	xg_list_add_item_end(region, iterator->item);
	
	/* find extended region */
	extended_edges = xg_topology_walk_opposite_next(topology, half_edges[iterator->item].next);
	
	/* add items from extended edges into region */
	for (ee_iterator = extended_edges->first ; ee_iterator ; ee_iterator = ee_iterator->next)
	{
	    xg_list_add_item_end(region, ee_iterator->item);
	}

	/* free extended edges */
	xg_list_delete(extended_edges);
    }

    /* free adjacent edges */
    xg_list_delete(adjacent_edges);

#if 0
    /* debug */
    xg_list_print(region);
    printf("\n");
    /* end debug */
#endif

    return region;
}

/*!
  \brief Used in extended region finder. opposite next walk
 */
XGList* xg_topology_walk_opposite_next(const XGTopology* topology, unsigned int start_edge)
{
    XGList*      edges;
    unsigned int look_edge;

    XGHalfEdge*  half_edges;  /* fast pointer to half edge array */
    
    //CL_FUNCENTRY();

    /* setup fast pointer */
    half_edges = topology->half_edges;

    /* initialise list */
    edges = xg_list_default(xg_list_new());

    /* begin walk at start_edge */
    look_edge = start_edge;

    /* add start edge to list */
    //printf("add %u to list\n", look_edge);
    xg_list_add_item_end(edges, look_edge);
    //printf("added\n");
    
    /* walk */
    while ((half_edges[half_edges[look_edge].opposite].next != start_edge) && (edges->length < XG_MAX_WALK_LENGTH))
    {
	look_edge = half_edges[look_edge].opposite;
	look_edge = half_edges[look_edge].next;
	//printf("add %u to list\n", look_edge);
	xg_list_add_item_end(edges, look_edge);
	//printf("added\n");
    }
    
    /* check for error (walk length beyond maximum) */
    if (edges->length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	xg_list_print(edges);
	CL_PRINTF("\n");
	xg_list_delete(edges);
	return NULL;   /* Batch 5: broken circulation is reportable, not lethal */
    }
    
    //CL_FUNCEXIT();

    return edges;
}

/*!
  \brief Builds a list for each vertex in the mesh. The lists contain the
  indices of all the half-edges adjacent to each mesh vertex.
  
  \param topology A pointer to the topology containing the mesh and the half-edges.

  \return An array with topology->mesh->num_vertices elements. Each element
  (i) is a XGList* to a list of all edges adjacent to vertex i.

  \note Collapsed edges are not added to the adjacent edge lists.
*/
XGList** xg_topology_get_adjacent_edge_lists(const XGTopology* topology)
{
    XGHalfEdge* half_edges;          /* a fast pointer to the half_edges array */
    unsigned int i;                  /* an iterator over the half_edges array */

    unsigned int start_vertex_index; /* the index of the vertex at the start of the current half-edge */
    unsigned int end_vertex_index;   /*                                end                            */

    XGList** adjacent_edge_lists;     /* result */

    /* setup */
    half_edges = topology->half_edges;

    /* create the array of lists */
    adjacent_edge_lists = (XGList**) CL_MALLOC(topology->mesh->num_vertices * sizeof(XGList*));
    if (!adjacent_edge_lists)
    {
	CL_ERROR("xg_topology_walk_prev_test() : ERROR : out of memory\n");
	return false;
    }

    /* initialise the lists to empty */
    for (i = 0 ; i < topology->mesh->num_vertices ; i++)
    {
	adjacent_edge_lists[i] = xg_list_default(xg_list_new());
    }
    
    /*
      add each edge to two adjacency lists. we dont add collapsed edges to the
      lists since they may point anywhere (the behaviour of the collapsed
      edges is poorly understood)
    */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	if (!half_edges[i].collapsed)
	{
	    start_vertex_index = half_edges[half_edges[i].prev].end_vertex;
	    end_vertex_index   = half_edges[i].end_vertex;
	    
	    xg_list_add_item_end(adjacent_edge_lists[start_vertex_index], i);
	    xg_list_add_item_end(adjacent_edge_lists[end_vertex_index], i);
	}
    }

    return adjacent_edge_lists;
}

/*!
  \brief Tests the entire topology data structure for internal consistency.

  \param topology The topology to test.

  \return True, if the data structure is correct.
*/
bool xg_topology_test(const XGTopology* topology)
{
    bool         result;
    unsigned int num_tests;
    XGList*      opposite_candidates;
    XGList**     adjacent_edge_lists;  
    unsigned int i;
    unsigned int collapsed_count;
    XGHalfEdge*  half_edges;         /* keep a pointer to the half-edges for speed */
    
    CL_FUNCENTRY();
    
    /* init return variable */
    result = true;
    num_tests = 0;
    collapsed_count = 0;
    
    half_edges = topology->half_edges;

    /* test to make sure the values of the edges are sensible */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	/* check the end_vertex index */
	if (half_edges[i].end_vertex >= topology->mesh->num_vertices)
	{
	    CL_ERROR("Edge %u has invalid end_vertex (%u), topology->mesh->num_vertices = %u\n",
		     i,
		     half_edges[i].end_vertex,
		     topology->mesh->num_vertices);
	}

	/* check the left_face index */
	if ((half_edges[i].left_face >= topology->mesh->primitivesets[0]->num_indices / 3) && (half_edges[i].left_face != (unsigned int)-1))
	{
	    CL_ERROR("Edge %u has invalid left_face (%u), topology->mesh->primitivesets[0]->num_indices / 3 = %u\n",
		     i,
		     half_edges[i].left_face,
		     topology->mesh->primitivesets[0]->num_indices / 3);
	}

	/* check the previous index */
	if (half_edges[i].prev >= topology->num_half_edges)
	{
	    CL_ERROR("Edge %u has invalid prev index (%u), topology->num_half_edges = %u\n",
		     i,
		     half_edges[i].prev,
		     topology->num_half_edges);
	}

	/* check the next index */
	if (half_edges[i].next >= topology->num_half_edges)
	{
	    CL_ERROR("Edge %u has invalid next index (%u), topology->num_half_edges = %u\n",
		     i,
		     half_edges[i].next,
		     topology->num_half_edges);
	}
    }

    /* get the adjacent edge lists. ready for the multi-surface edge test below */
    adjacent_edge_lists = xg_topology_get_adjacent_edge_lists(topology);
    
    /* begin the multi-surface edge tests */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	if (!half_edges[i].collapsed)
        {
	    /*
	      Get the intersection of the lists of adjacent edges to the start
	      and end vertices of each edge. This leaves us with the edges
	      adjacent to both verts
	    */
	    opposite_candidates = xg_list_intersection(adjacent_edge_lists[half_edges[i].end_vertex], adjacent_edge_lists[half_edges[half_edges[i].prev].end_vertex]);
	    
	    /*
	      Checks to see if any edge has more 1 opposite candidate. The
	      boolean condition checks for greater than two because the edge
	      itself is also in the list
	    */
	    if (opposite_candidates->length != 2)
	    {
		XGListLink*  iterator;
		unsigned int edge_index;
		
		CL_ERROR("multi-surface edge %u, end_vertex = %u, start_vertex = %u\n",
			 i,
			 half_edges[i].end_vertex,
			 half_edges[half_edges[i].prev].end_vertex);
		
		CL_ERROR("Edges adjacent to both verts:");
		xg_list_print(opposite_candidates);
		CL_PRINTF("\n");
		
		for (iterator = opposite_candidates->first ; iterator ; iterator = iterator->next)
		{
		    edge_index = iterator->item;

		    CL_PRINTF("edge %u, end_vertex %u, start_vertex %u, collapsed %s\n",
			      edge_index,
			      half_edges[edge_index].end_vertex,
			      half_edges[half_edges[edge_index].prev].end_vertex,
			      xg_bool_translate(half_edges[edge_index].collapsed));
		    
		}

		result = false;
	    }    
	    xg_list_delete(opposite_candidates);
	}
    }
    
    /* free the adjacent edge lists built for the multi-surface tests */
    for (i = 0 ; i < topology->mesh->num_vertices ; i++)
    {
	xg_list_delete(adjacent_edge_lists[i]);
    }
    free(adjacent_edge_lists);
    
    /* begin testing edges for more regular problems */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	if (!half_edges[i].collapsed)
        {
	    num_tests++;
	    
	    /* tests that edge and its next edge have different end_vertex */
	    if (half_edges[i].end_vertex == half_edges[half_edges[i].next].end_vertex)
	    { 
		CL_ERROR("edge %u has same end_vertex (%u) as edge.next %u\n",
			 i,
			 half_edges[i].end_vertex,
			 half_edges[i].next);
		result = false; 
	    }
	    
	    /* attempts to do previous and next walks starting from every edge in the topology */
	    if (!xg_topology_walk_next_test(topology, i))
	    {
		CL_ERROR("edge %u fails next_walk_test\n", i);
		xg_half_edge_print(&half_edges[i]);
		printf("\n");
		result = false;
	    }
	    if (!xg_topology_walk_prev_test(topology, i))
	    {
		CL_ERROR("edge %u fails previous_walk_test\n", i);
		result = false;
	    }
	    
	    /* test that each edge is its opposites opposite */
	    if (half_edges[half_edges[i].opposite].opposite != i)
	    {
		CL_ERROR("edge %u has opposite %u which has opposite %u\n",
			 i,
			 half_edges[i].opposite,
			 half_edges[half_edges[i].opposite].opposite);
		result = false;
	    }
	    
	    /* test that each edge is its next previous */
	    if (half_edges[half_edges[i].next].prev != i)
	    {
		CL_ERROR("edge %u has next %u which has previous %u\n",
			 i,
			 half_edges[i].next,
			 half_edges[half_edges[i].next].prev);
		result = false;
	    }
	    
	    /* test that each edge is its previous next */
	    if (half_edges[half_edges[i].prev].next != i)
	    {
		CL_ERROR("edge %u has previous %u which has next %u\n",
			 i,
			 half_edges[i].prev,
			 half_edges[half_edges[i].prev].next);
		result = false;
	    }

	    /* test that each edge with left_face == -1 is a boundary edge */
	    if (half_edges[i].left_face == (unsigned int) -1)
	    {
		if (!half_edges[i].boundary)
		{
		    CL_ERROR("edge %u has left_face %u, but is not a boundary\n",
			     i,
			     half_edges[i].left_face);
		    result = false;
		}
	    }
	    
	    /* test that each edge that is a boundary has left_face == -1 */
	    if (half_edges[i].boundary)
	    {
		if (!(half_edges[i].left_face == (unsigned int) -1))
		{
		    CL_ERROR("edge %u is a boundary but has left_face %u\n",
			     i,
			     half_edges[i].left_face);
		    result = false;
		}
	    }
	} /* end if not collapsed */
    }
    
    /*
      Test to make sure the value of num_collapsed_half_edges is correct.
      1st check all the half_edges and count the number collapsed,
      then check the count against the value of num_collapsed_half_edges
    */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	if (topology->half_edges[i].collapsed)
	{
	    collapsed_count++;
	} 
    }
    if (collapsed_count != topology->num_collapsed_half_edges)
    {
	CL_ERROR("num_collapsed_half_edges (%u) is incorrect, should be %u\n",
		 topology->num_collapsed_half_edges,
		 collapsed_count);
	result = false;
    }

    CL_FUNCEXIT();
    
    return(result);
}

/*!
  \brief Checks each edge in the topology to find out how many edges are
  impossible to collapse given the topological edge collapse constraint.

  \param topology The topology to test.

  \return The number of edges.

  \todo Make sure that all naming of tecc and collapse foldover edges are
  consistent. What is logical?
*/
unsigned int xg_topology_count_TECC_edges(const XGTopology* topology)
{
    unsigned int tecc_count;
    unsigned int i;
    
    tecc_count = 0;
    
    /* begin testing edges */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	if (!topology->half_edges[i].collapsed)
        {
	    if (xg_topology_edge_test_TECC(topology, i))
	    {
		tecc_count++;
	    }
	}
    }

    return tecc_count;
}

#if 0
/*!
  \brief Calculates the length of each edge in the topology that is not yet
  collapsed.

  \param topology The topology whose edge's lengths will be calculated.

  \todo All of the xg_topology_cost_edges() functions are areas of
  easy improvement.
*/
void xg_topology_cost_edges(XGTopology* topology)
{
    unsigned int edgeno;               /* index of the edge whose length we are calculating */
    CLnormal     edge_vector;          /* vector from the start_vertex to the end_vertex */
    
    unsigned int start_vertex;         /* the index of the vertex at which the edge starts */
    unsigned int end_vertex;           /*                                           ends */
    
    float        length;               /* the length of the edge */
    float        curvature;            /* the curvature of the edge */
    
    XGHalfEdge*  half_edges;           /* fast ptr to topology->half_edges */
    CLvertex*    vertices;             /* fast ptr to topology->mesh->vertices */
    CLnormal*    normals;              /* fast ptr to topology->mesh->normals */

    float        edge_cost_sum = 0.0f; /* sum of the cost of all edges (used for average) */
    unsigned int edge_count = 0;       /* count of edges               (used for average) */

    /*
      setup fast pointers
    */
    half_edges = topology->half_edges;
    vertices = topology->mesh->vertices;
    normals = topology->mesh->normals;

    /*
      calculate the cost of every uncollapsed edge in the topology
    */
    for (edgeno = 0 ; edgeno < topology->num_half_edges ; edgeno++)
    {
	if (!half_edges[edgeno].collapsed)
        {
	    edge_count++;
	    
	    /*
	      get the start and end vertex indices
	    */
	    start_vertex = half_edges[half_edges[edgeno].prev].end_vertex;
	    end_vertex   = half_edges[edgeno].end_vertex;
	    
	    /*
	      calculate length of edge
	    */
	    cluNormalDifference(&edge_vector,
				&vertices[start_vertex],
				&vertices[end_vertex]);
	    
	    length = cluNormalMagnitude(&edge_vector);
	    
	    /*
	      calculate curvature of edge
	    */
	    curvature = 1.0f - cluNormalDotProduct(&normals[start_vertex],
						   &normals[end_vertex]);
	    
	    /*
	      update the length of the edge
	    */
	    half_edges[edgeno].cost = (XG_BASE_EDGE_COST * length) + (XG_BASE_EDGE_COST * curvature);
	    XG_DEBUGPRINT("base_cost = %f, length = %f, curvature = %f, edge_cost = %f\n",
			  XG_BASE_EDGE_COST,
			  length,
			  curvature,
			  half_edges[edgeno].cost);
	    	    
	    /*
	      add edge cost to sum
	    */
	    edge_cost_sum += half_edges[edgeno].cost;
	}
    }
    
    printf("edge_cost_sum = %f\nedge_count = %u\naverage_cost = %f\n",
	   edge_cost_sum,
	   edge_count,
	   edge_cost_sum / (float) edge_count);
    
}
#endif

#if 0
/*!
  \brief Calculates the error cost of collapsing each edge in the topology
  that is not yet collapsed

  \param topology The topology whose edge's costs will be calculated.

  \param merge_tree Calculating the bounding volumes of the nodes requires
  access to the nodes in the merge_tree.
*/
void xg_topology_cost_edges_bounding_volumes(XGTopology* topology, const XGMergeTree* merge_tree)
{
    unsigned int edgeno;              /* the index of the edge whose length we are calculating */
    XGHalfEdge*  half_edges;          /* pointer to the start of the topology->half_edges array to save time */

    unsigned int edge_start_vertex;   /* the index of the vertex at the start of the current edge */
    unsigned int edge_end_vertex;     /* the index of the vertex at the end of the current edge */

    unsigned int edge_start_node;     /* index of the node representing the start_vertex of the current edge */
    unsigned int edge_end_node;       /* index of the node representing the end_vertex of the current edge */

    CLUsphere    parent_sphere;
    CLUcone      parent_cone;

    CL_FUNCENTRY();
    
    /* keep pointer to half_edges to save time */
    half_edges = topology->half_edges;

    /* for each edge, examine the quadrics for incident vertices and determine a cost */
    for (edgeno = 0 ; edgeno < topology->num_half_edges ; edgeno++)
    {
	/* if already collapsed, dont calc cost */
	if (!half_edges[edgeno].collapsed)
        {
	    /* find start and end vertices of the edge we are calculating */
	    edge_start_vertex = half_edges[half_edges[edgeno].prev].end_vertex;
	    edge_end_vertex = half_edges[edgeno].end_vertex;

	    /* translate the vertices into leaf nodes */
	    edge_start_node = merge_tree->vertex_nodes[edge_start_vertex];
	    edge_end_node = merge_tree->vertex_nodes[edge_end_vertex];

	    /* the correct quadric to use is the highest ancestor of the leaf node representing the end vertex */
	    edge_start_node = xg_merge_tree_node_get_highest_ancestor(merge_tree, edge_start_node);
	    edge_end_node = xg_merge_tree_node_get_highest_ancestor(merge_tree, edge_end_node);

	    /* create the parent sphere for this potential collapse */
	    cluDefaultSphere(&parent_sphere);
	    cluDefaultCone(&parent_cone);
	    cluSphereAddSphere(&parent_sphere, &merge_tree->nodes[edge_start_node].vertex_bound, &merge_tree->nodes[edge_end_node].vertex_bound);
	    cluConeAddCone(&parent_cone, &merge_tree->nodes[edge_start_node].normal_cone, &merge_tree->nodes[edge_end_node].normal_cone);

	    /* calculate cost : parent sphere volume - child sphere volumes + parent cone volume - child cone volumes */
	    half_edges[edgeno].cost = XG_BASE_EDGE_COST + cluSphereVolume(&parent_sphere) - cluSphereVolume(&merge_tree->nodes[edge_start_node].vertex_bound) - cluSphereVolume(&merge_tree->nodes[edge_end_node].vertex_bound) + cluConeVolume(&parent_cone) - cluConeVolume(&merge_tree->nodes[edge_start_node].normal_cone) - cluConeVolume(&merge_tree->nodes[edge_end_node].normal_cone);

	    if (half_edges[edgeno].cost < 0.0f)
	    {
		CL_ERROR("result edge %u has cost %f\n",
			 edgeno,
			 half_edges[edgeno].cost);

#if 0		
		CL_PRINTF("sv0 : %f\n", cluSphereVolume(&merge_tree->nodes[edge_start_node].vertex_bound));
		CL_PRINTF("sv1 : %f\n", cluSphereVolume(&merge_tree->nodes[edge_end_node].vertex_bound));
		CL_PRINTF("svp : %f\n", cluSphereVolume(&parent_sphere));
		
		CL_PRINTF("cv0 : %f\n", cluConeVolume(&merge_tree->nodes[edge_start_node].normal_cone));
		CL_PRINTF("cv1 : %f\n", cluConeVolume(&merge_tree->nodes[edge_end_node].normal_cone));
		CL_PRINTF("cvp : %f\n", cluConeVolume(&parent_cone));
		
		CL_PRINTF("sv0\n");
		cluPrintSphere(&merge_tree->nodes[edge_start_node].vertex_bound);
		CL_PRINTF("\n");

		CL_PRINTF("sv1\n");
		cluPrintSphere(&merge_tree->nodes[edge_end_node].vertex_bound);
		CL_PRINTF("\n");

		CL_PRINTF("svp\n");
		cluPrintSphere(&parent_sphere);
		CL_PRINTF("\n");

		CL_PRINTF("cv0\n");
		cluPrintCone(&merge_tree->nodes[edge_start_node].normal_cone);
		CL_PRINTF("\n");

		CL_PRINTF("cv1\n");
		cluPrintCone(&merge_tree->nodes[edge_end_node].normal_cone);
		CL_PRINTF("\n");

		CL_PRINTF("cvp\n");
		cluPrintCone(&parent_cone);
		CL_PRINTF("\n");
#endif
	    }
	    
	    XG_DEBUGPRINT("half_edges[%u].cost = %f\n",
			  edgeno,
			  half_edges[edgeno].cost);
	}
    }
    CL_FUNCEXIT();
}
#endif

/*!
  \brief Tests if collapsing a given edge from a topology is topologically
  valid.

  \param topology The topology to which the edge belongs.

  \param edge_index The index of edge whose collapse is under consideration.

  \return True, if the edge is constrained by the Topological Edge Collapse
  Constraint..

  \warning This function is slow.
  
  \todo Reconsider edge and edge opposite are boundaries being a invalid
  collapse, could we collapse these, think more. Related to this is a debug
  section in the xg_topology_SplitEdge() function that should also be
  considered for correctness along with this change. This test should be in a
  seperate function.

  Gets the vertices at the start and end of the given edge. Call these S and
  E. Then gets the list of vertices adjacent to S and adjacent to E. The
  intersection of these lists is the list of vertices adjacent to both S and
  E.

  Under normal circumstances, this list should be only two elements long. The
  triangles above and below the edge will each provide one vertex. If the edge
  is a boundary or boundary opposite, then these triangles are not present and
  the list may be fewer than two elements.

  The problem arises when the list contains extra elements beyond 2. If
  another element exists then there is another vertex in the local topology
  that is adjacent to the S and E. This sort of topology cannot be collapsed
  and the function must return FALSE.
*/
bool xg_topology_edge_test_TECC(const XGTopology* topology, unsigned int edge_index)
{
    XGHalfEdge*  half_edges;          /* quick pointer to half_edges array */
    unsigned int opposite_index;      /* index of the XGHalfEdge opposite to edge */
    unsigned int next_opposite_index; /* indices of edges in the topology around edge_index */
    unsigned int prev_opposite_index;
    unsigned int opposite_next_opposite_index;
    unsigned int opposite_prev_opposite_index;

    XGList*      start_vertices;      /* list of all the vertices adjacent to the start vertex of the edge */
    XGList*      end_vertices;        /* list of all the vertices adjacent to the end   vertex of the edge */
    XGList*      intersection;        /* the intersection of the two lists above */
    unsigned int intersection_length; /* the number of items in intersection list */
    
    unsigned int adjacent_vertex_0;   /* the vertex adjacent that should not
					 be considered in the TECC test */
    unsigned int adjacent_vertex_1;   /* the vertex adjacent that should not
					 be considered in the TECC test */

    /* check that input edge index is a sensible value and not already collapsed */
    assert(edge_index >= 0);
    assert(edge_index < topology->num_half_edges);
    assert(!topology->half_edges[edge_index].collapsed);
    
    /* setup */
    half_edges = topology->half_edges;
    opposite_index = half_edges[edge_index].opposite;
    next_opposite_index = half_edges[half_edges[edge_index].next].opposite;
    prev_opposite_index = half_edges[half_edges[edge_index].prev].opposite;
    opposite_next_opposite_index = half_edges[half_edges[opposite_index].next].opposite;
    opposite_prev_opposite_index = half_edges[half_edges[opposite_index].prev].opposite;
   
    /* get verts adjacent to edge_index's start and end vertices */
    start_vertices = xg_topology_edge_get_adjacent_vertices_start_vertex(topology, edge_index);
    end_vertices = xg_topology_edge_get_adjacent_vertices_end_vertex(topology, edge_index);
    
    /* get intersection of lists, once done get rid of the adjacency lists */
    intersection = xg_list_intersection(start_vertices, end_vertices);
    xg_list_delete(start_vertices); 
    xg_list_delete(end_vertices);

    /*
      if edge is NOT a boundary, remove the vertex from the adjacent triangle
      from the list
    */
    adjacent_vertex_0 = half_edges[half_edges[edge_index].next].end_vertex;
    if (!half_edges[edge_index].boundary)
    {
	/* test that the removal is necessary */
	if (!xg_list_contains(intersection, adjacent_vertex_0))
	{
	    CL_PRINTF("Collapsing edge %u, opposite %u, start_vertex %u, end_vertex %u\n",
		   edge_index,
		   opposite_index,
		   half_edges[opposite_index].end_vertex,
		   half_edges[edge_index].end_vertex);
	    CL_PRINTF("intersection = ");
	    xg_list_print(intersection);
	    CL_PRINTF("\n");
	    
	    CL_ERROR("Edge %u is not a boundary but cant remove vertex %u\n",
		     edge_index,
		     adjacent_vertex_0);

	    xg_topology_print_region(topology, edge_index);
	    CL_PRINTF("\n");
	    
	    xg_list_delete(intersection);
	    return true;   /* Batch 5 (A6 signature): TECC FOUND - the caller
	    prohibits the collapse; it never needed to be a process death */
	}

	xg_list_remove_item_slow(intersection, adjacent_vertex_0, NULL);
    }
    
    /*
      if edge_opposite is NOT a boundary, remove the vertex from the adjacent
      triangle from the list

      NB: if adjacent_vertex_1 is the same as adjacent_vertex_0, then it has
      already been removed
    */
    adjacent_vertex_1 = half_edges[half_edges[opposite_index].next].end_vertex;

    if (adjacent_vertex_1 != adjacent_vertex_0)
    {
	if (!half_edges[opposite_index].boundary)
	{
	    /* test that the removal is necessary */
	    if (!xg_list_contains(intersection, adjacent_vertex_1))
	    {   
		CL_PRINTF("Collapsing edge %u, opposite %u, start_vertex %u, end_vertex %u\n",
		       opposite_index,
		       edge_index,
		       half_edges[edge_index].end_vertex,
		       half_edges[opposite_index].end_vertex);
		CL_PRINTF("intersection = ");
		xg_list_print(intersection);
		CL_PRINTF("\n");
		
		CL_ERROR("Edge %u is not a boundary but cant remove vertex %u (previously removed %u)\n",
			 opposite_index,
			 adjacent_vertex_1,
			 adjacent_vertex_0);
		
		xg_topology_print_region(topology, opposite_index);
		CL_PRINTF("\n");
		
		xg_list_delete(intersection);
		return true;   /* Batch 5 (A6 signature): TECC FOUND - the caller
		prohibits the collapse; it never needed to be a process death */
	    }
	    
	    xg_list_remove_item_slow(intersection, adjacent_vertex_1, NULL);
	}
    }
    
    /* only interested in the length of the intersection array, delete it */
    intersection_length = intersection->length;
    xg_list_delete(intersection);

    /*
      now check the special case where the edge opposite, next opposite and
      previous opposite are all boundaries, in this case we are looking at a
      single triangle, go ahead with the collapse
    */
    if (half_edges[next_opposite_index].boundary &&
	half_edges[prev_opposite_index].boundary &&
	half_edges[opposite_index].boundary)
    {
	return true;
    }
    
    /*
      now check the special case where the edge, edge opposite next opposite
      and edge opposite previous opposite are all boundaries, again we can go
      ahead and collapse
    */
    if (half_edges[opposite_next_opposite_index].boundary &&
	half_edges[opposite_prev_opposite_index].boundary &&
	half_edges[edge_index].boundary)
    {
	return true;
    }
    
#if 0
    /* checks if edges next opposite and previous opposite are both boundries */
    if (half_edges[half_edges[half_edges[edge_index].next].opposite].boundary && half_edges[half_edges[half_edges[edge_index].previous].opposite].boundary)
    {
	/* if edge_opposite is also a boundary, then we are a single triangle, collapse away, if edge opposite is not a boundary then invalid collapse */
	if (!half_edges[opposite_index].boundary)
	{
	    return true;
	}
    }
    
    /* as above for edge opposite */
    if (half_edges[half_edges[half_edges[opposite_index].next].opposite].boundary && half_edges[half_edges[half_edges[opposite_index].previous].opposite].boundary)
    {
	if (!half_edges[edge_index].boundary)
	{
	    return true;
	}
    }
#endif

    /* return true if intersection length is non-zero */
    if (intersection_length != 0)
    {
	return true;
    }
    else
    {
	return false;
    }
}

/*!
  \brief Tests if collapsing a given edge from a topology will cause any
  mesh foldovers.

  \param topology The topology to which the edge belongs.

  \param edge The edge whose collapse is under consideration.

  \return True, if the collapsing the edge WILL cause any mesh foldovers.
*/
bool xg_topology_edge_test_foldover_collapse(const XGTopology* topology, unsigned int edge)
{
    unsigned int start_vertex;              /* the index of the vertex at the start of param edge */
    unsigned int end_vertex;                /* the index of the vertex at the end of param edge */
    
    XGList*       adjacent_vertices;        /* storage for the list of verts adjacent to start_vertex */
    XGListLink*   iterator;                 /* iterator for the adjacent_vertices list */

    unsigned int num_polynorms;             /* the number of triangles adjacent to start_vertex */
    CLnormal*    pre_collapse_polynorms;    /* the normals of the adjacent traingles pre-collapse */
    CLnormal*    post_collapse_polynorms;   /* the normals of the adjacent traingles post-collapse */
    float*       normal_difference_angles;  /* the angle between the pre and post collapse normals */
    
    unsigned int i;
    bool         result;

    /* init */
    result = false;
    end_vertex = topology->half_edges[edge].end_vertex;
    start_vertex = topology->half_edges[topology->half_edges[edge].opposite].end_vertex;
    
    /*
      create a list of the vertices adjacent to the vertex that will
      disappear after the collapse (the start_vertex)
    */
    adjacent_vertices = xg_topology_edge_get_adjacent_vertices_start_vertex(topology, edge);
    
    /*
      if two or fewer verts are adjacent to edge start, no triangles exist that may
      foldover, so cleanup the list and return false
    */
    if (adjacent_vertices->length <= 2)
    {
	xg_list_delete(adjacent_vertices);
	return false;
    }

    /*
      the number of polygon normals pre and post collapse is equal to the
      length of adjacent vertices
    */
    num_polynorms = adjacent_vertices->length;

    /*
      generate the pre-collapse polygon normals:
      
      for every vertex, we use it, the start_vertex and the next vertex in the
      list to generate a polygon normal
    */
    pre_collapse_polynorms = (CLnormal*) CL_MALLOC(num_polynorms * sizeof(CLnormal));
    if (!pre_collapse_polynorms)
    {
	CL_ERROR("edge_test_foldover_collapse() : ERROR : out of memory\n");
	return false;
    }
    
    i = 0;
    for (iterator = adjacent_vertices->first ; iterator->next ; iterator = iterator->next)
    {
	assert(iterator);
	assert(iterator->next);
	
#if 0
	CL_PRINTF("compute normal of %u->%u->%u\n",
	       iterator->item,
	       start_vertex,
	       xg_list_item_data(iterator->next));
#endif

	cluSetNormalTriangle(pre_collapse_polynorms + i,
			     &topology->mesh->vertices[iterator->item],
			     &topology->mesh->vertices[start_vertex],
			     &topology->mesh->vertices[iterator->next->item]);
	i++;
    }
    
#if 0
    CL_PRINTF("compute normal of %u->%u->%u\n",
	   iterator->item,
	   start_vertex,
	   xg_list_item_data(adjacent_vertices));
#endif

    cluSetNormalTriangle(pre_collapse_polynorms + i,
			 &topology->mesh->vertices[iterator->item],
			 &topology->mesh->vertices[start_vertex],
			 &topology->mesh->vertices[adjacent_vertices->first->item]);
    

    /*
      generate the post-collapse polygon normals:

      for every vertex, we use it, the end_vertex and the next vertex in the
      list to generate a polygon normal
    */
    post_collapse_polynorms = (CLnormal*) CL_MALLOC(num_polynorms * sizeof(CLnormal));
    if (!post_collapse_polynorms)
    {
	CL_ERROR("edge_test_foldover_collapse() : ERROR : out of memory\n");
	free(pre_collapse_polynorms);
	return false;
    }
    
    i = 0;
    for (iterator = adjacent_vertices->first ; iterator->next ; iterator = iterator->next)
    {
	assert(iterator);
	assert(iterator->next);

	cluSetNormalTriangle(post_collapse_polynorms + i,
			     &topology->mesh->vertices[iterator->item],
			     &topology->mesh->vertices[end_vertex],
			     &topology->mesh->vertices[iterator->next->item]);
	i++;
    }
    
    cluSetNormalTriangle(post_collapse_polynorms + i,
			 &topology->mesh->vertices[iterator->item],
			 &topology->mesh->vertices[end_vertex],
			 &topology->mesh->vertices[adjacent_vertices->first->item]);
    
    /* do some comparison between normals */
    normal_difference_angles = (float*) CL_MALLOC(num_polynorms * sizeof(float));
    if (!normal_difference_angles)
    {
	CL_ERROR("edge_test_foldover_collapse() : ERROR : out of memory\n");
	free(pre_collapse_polynorms);
	free(post_collapse_polynorms);
	return false;
    }
    for (i = 0 ; i < num_polynorms ; i++)
    {
	normal_difference_angles[i] = CL_RAD2DEG(xg_acos(cluNormalDotProduct(&pre_collapse_polynorms[i], &post_collapse_polynorms[i])));
    }
    
    /* check the angles are not too large */
    for (i = 0 ; i < num_polynorms ; i++)
    {
	if (normal_difference_angles[i] > xg_params_mesh_foldover_threshold())
	{
	    result = true;
	    break;
	}
    }

    /* cleanup */
    xg_list_delete(adjacent_vertices);
    free(pre_collapse_polynorms);
    free(post_collapse_polynorms);
    free(normal_difference_angles);

    return result;
}

/*!
  \brief Tests if collapsing a given edge from a topology will cause any
  edges in the topology to be affected by the TECC.

  \param topology The topology to which the edge belongs.

  \param edge The edge whose collapse is under consideration.

  \return True, if the collapsing the edge WILL cause any TECCs.

  \todo Should have topology as a const parameter, then make a local copy of
  the relevant portion of the topology, collapse it and test the results, then
  dispose of the copy.

  \todo Cannot test all the remaining edges for tecc, should only test the
  modified edges.

  \todo Should return the number of TECCs introduced?

  \todo Uses functions calls that are private to xgsplit_collapse.c, should be
  made to use the regular public calls.
*/
bool xg_topology_edge_test_TECC_collapse(XGTopology* topology, unsigned int edge)
{
    bool   result;
    
    XGNode dummy_node;

    XGList* region;
    /* GList* iterator; */

    unsigned int start_vertex;
    unsigned int end_vertex;

    /* unsigned int edge_index; */

    result = false;
    end_vertex = topology->half_edges[edge].end_vertex;
    start_vertex = topology->half_edges[topology->half_edges[edge].opposite].end_vertex;

    /* get the list of edges in the region around the edge */
    region = xg_topology_edge_region(topology, edge);
    if (!region)
	{
	    /* Batch 5: conservative on failed region walk - report TECC
	     * so the collapse is prohibited rather than attempted blind */
	    return true;
	}

    /* make a dummy node describing the necessary collapse */
    xg_node_default(&dummy_node);
    dummy_node.type = XG_NODE_TYPE_DUMMY;
    dummy_node.vertex_index = end_vertex;
    dummy_node.collapsed_vertex_index = start_vertex;
    dummy_node.collapsed_edge_index = edge;

#if 0
    /* perform the edge collapse on the topology */
    collapse_edge_topology(topology, &dummy_node);
    
    /* test all the remaining region edges for tecc */
    for (iterator = region ; iterator ; iterator = iterator->next)
    {
	edge_index = iterator->item;

	if (!topology->half_edges[edge_index].collapsed)
	{
	    if (xg_topology_edge_test_TECC(topology, edge_index))
	    {
		XG_DEBUGPRINT("%s() : edge %u (sv:%u, ev:%u) is a collapse_tecc due to postcollapse edge %u (sv:%u, ev:%u)\n",
			      edge,
			      start_vertex,
			      end_vertex,
			      edge_index,
			      topology->half_edges[topology->half_edges[edge_index].opposite].end_vertex,
			      topology->half_edges[edge_index].end_vertex);

		result = true;
	    }
	}
    }
    
    /* perform the vertex split on the topology */
    split_edge_topology(topology, &dummy_node);
#endif

    /* clean up */
    xg_list_delete(region);
    
    return result;
}

/*!
  \brief Tests whether splitting the given edge from a half-edge topology
  is topologically invalid.

  \param topology The topology in which the split being considered exists.

  \param edge The edge under consideration for split.

  \return The function returns : -1, if the split is valid or x, if the split
  is invalid and depends upon edge x.
  
  \note Should not be called on a topology that is part of a lod with
  update_topology == false. Since no splits should take place, the validity is
  meaningless.
*/
unsigned int xg_topology_edge_test_invalid_split(const XGTopology* topology, unsigned int edge)
{
    XGHalfEdge* half_edges; /* used to save time for pointer lookups */
    
    unsigned int epo;       /* index of edge.previous.opposite */
    unsigned int eno;       /* index of edge.next.opposite */
    unsigned int eono;      /* index of edge.opposite.next.opposite */
    unsigned int eopo;      /* index of edge.opposite.previous.opposite */
    unsigned int result;    /* the return value */
    
    /* init result */
    result = -1;

    /* check the input parameter edge */
    assert(edge >= 0);
    assert(edge < topology->num_half_edges);

    /* setup the half_edges pointer */
    half_edges = topology->half_edges;
    
    /*
      check to see whether edge has been collapsed yet
    */
    if (!(half_edges[edge].collapsed))
    {
	CL_ERROR("Cannot split edge %u : Edge is not collapsed\n", edge);
	return edge;   /* Batch 5: an uncollapsed edge is itself the
	invalid-split answer; the A2 signature exits are all gone */
    }
    
    /* test if the edge.previous.opposite (epo) has been collapsed already */
    epo = half_edges[half_edges[edge].prev].opposite;
    if (half_edges[epo].collapsed)
    {
	XG_DEBUGPRINT("edge %u : epo(%u) FAIL, ep = %u, left_face = %u\n",
		      edge,
		      epo,
		      half_edges[edge].prev,
		      half_edges[epo].left_face);
	result = epo;
    }
    
    /* test if the edge.next.opposite (eno) has been collapsed already */
    eno = half_edges[half_edges[edge].next].opposite;
    if (half_edges[eno].collapsed)
    {
	XG_DEBUGPRINT("edge %u : eno(%u) FAIL, en = %u, left_face = %u\n",
		      edge,
		      eno,
		      half_edges[edge].next,
		      half_edges[eno].left_face);
	result = eno;
    }
    
    /* test if the edge.opposite.next.opposite (eono) has been collapsed already */
    eono = half_edges[half_edges[half_edges[edge].opposite].next].opposite;
    if (half_edges[eono].collapsed)
    {
	XG_DEBUGPRINT("edge %u : eono(%u) FAIL, eo = %u, eon = %u, left_face = %u\n",
		      edge,
		      eono,
		      half_edges[edge].opposite,
		      half_edges[half_edges[edge].opposite].next,
		      half_edges[eono].left_face);
	result = eono;
    }

    /* test if the edge.opposite.previous.opposite (eopo) has been collapsed already */
    eopo = half_edges[half_edges[half_edges[edge].opposite].prev].opposite;
    if (half_edges[eopo].collapsed)
    {
	XG_DEBUGPRINT("edge %u : eopo(%u) FAIL, eo = %u, eop = %u, left_face = %u\n",
		      edge,
		      eopo,
		      half_edges[edge].opposite,
		      half_edges[half_edges[edge].opposite].prev,
		      half_edges[eopo].left_face);
	result = eopo;
    }

    /*
      check if the edge we are splitting depends on itself, if so:
      report the error
      change the result to -1, VALID
    */
    if (result == edge)
    {
	XG_DEBUGPRINT("edge depends on self, invalid split %u\n", edge);
	result = (unsigned int) -1;
    }
    
    return result;
}

/*!
  \brief Finds the indices of the polygons adjacent to the vertex
  edge_index->start_vertex..

  \param topology The topology in which the edge exists.

  \param edge_index The edge from which to start the search.

  \return A list of indices to all such polygons.

  \todo Probably doesnt work, doesnt find the finish edge?
*/
XGList* xg_topology_edge_get_adjacent_polygons_start_vertex(const XGTopology* topology, unsigned int edge_index)
{
    XGList*      adjacent_polygons;
    unsigned int look_edge;
    unsigned int finish_edge;
    
    adjacent_polygons = xg_list_default(xg_list_new());
    look_edge = edge_index;
    finish_edge = topology->half_edges[topology->half_edges[look_edge].opposite].next;
    
    look_edge = topology->half_edges[look_edge].prev;
    /* CL_PRINTF("%s() : look_edge = %u\n", __FUNCTION__, look_edge); */
    
    while ((topology->half_edges[look_edge].opposite != finish_edge) && (adjacent_polygons->length < XG_MAX_WALK_LENGTH))
    {
	look_edge = topology->half_edges[look_edge].opposite;
	/* CL_PRINTF("%s() : look_edge = %u\n", __FUNCTION__, look_edge); */
	if (!topology->half_edges[look_edge].boundary)
        {
	    xg_list_add_item_end(adjacent_polygons, topology->half_edges[look_edge].left_face);
        }
	look_edge = topology->half_edges[look_edge].prev;
	/* CL_PRINTF("%s() : look_edge = %u\n", __FUNCTION__, look_edge); */
    }
    
    if (adjacent_polygons->length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	xg_list_print(adjacent_polygons);
	CL_PRINTF("\n");
	xg_list_delete(adjacent_polygons);
	return NULL;   /* Batch 5 */
    }

    /* add adjacent polygons */
    xg_list_add_item_end(adjacent_polygons, topology->half_edges[edge_index].left_face);
    xg_list_add_item_end(adjacent_polygons, topology->half_edges[topology->half_edges[edge_index].opposite].left_face);

    return adjacent_polygons;
}

/*!
  \brief Finds the indices of the polygons adjacent to the vertex edge_index->start_vertex but not incident on the edge edge_index.

  \param topology The topology in which the edge exists.

  \param edge_index The edge from which to start the search.

  \return A list of indices to all such polygons.

  \note used in xg_topology_CollapseEdge() and xg_topology_SplitEdge()
*/
XGList* xg_topology_edge_get_adjacent_polygons_non_incident(const XGTopology* topology, unsigned int edge_index)
{
    XGList* adjacent_polygons;
    unsigned int look_edge;
    unsigned int finish_edge;
    
    /*
      check edge_index is correct
    */
    if (edge_index > topology->num_half_edges)
    {
	CL_ERROR("Incorrect input parameter (edge_index) : %u (num_half_edges = %u)\n", edge_index, topology->num_half_edges);
    }
    
    /*
      setup some fast pointers
    */
    adjacent_polygons = xg_list_default(xg_list_new());
    look_edge = edge_index;
    finish_edge = topology->half_edges[topology->half_edges[look_edge].opposite].next;
    
    look_edge = topology->half_edges[look_edge].prev;
    /* CL_PRINTF("look_edge = %u\n", look_edge); */
    
    while ((topology->half_edges[look_edge].opposite != finish_edge) && (adjacent_polygons->length < XG_MAX_WALK_LENGTH))
    {
	look_edge = topology->half_edges[look_edge].opposite;
	/* CL_PRINTF("look_edge = %u\n", look_edge); */
	if (!topology->half_edges[look_edge].boundary)
        {
	    xg_list_add_item_end(adjacent_polygons, topology->half_edges[look_edge].left_face);
        }
	look_edge = topology->half_edges[look_edge].prev;
	/* CL_PRINTF("look_edge = %u\n", look_edge); */
    }
    
    if (adjacent_polygons->length >= XG_MAX_WALK_LENGTH)
    {
	CL_ERROR("walked too long\n");
	xg_list_print(adjacent_polygons);
	CL_PRINTF("\n");
	xg_list_delete(adjacent_polygons);
	return NULL;   /* Batch 5 */
    }
    
    return adjacent_polygons;
}

/*!
  \brief Get a list of all polygons in this topology that are active.

  \param topology The topology in which to find active polygons.

  \return A list of indices to active polygons.

  \todo Can probably do this faster, not sure how though.

  \todo Docs and comments.
*/
XGList* xg_topology_get_active_polygons(const XGTopology* topology)
{
    XGList*      active_polygons;
    bool*        activity;        /* true, if polygon is active in this topology */
    unsigned int i;
    
    active_polygons = xg_list_default(xg_list_new());
    activity = (bool*) CL_MALLOC(topology->mesh->primitivesets[0]->num_indices / 3  * sizeof(bool));
    if (!activity)
    {
	CL_ERROR("xg_topology_get_active_polygons() : ERROR : out of memory\n");
	xg_list_delete(active_polygons);
	return NULL;
    }
    
    /* init activity */
    for (i = 0 ; i < topology->mesh->primitivesets[0]->num_indices / 3 ; i++)
    {
	activity[i] = false;
    }
    
    /* check all half_edges and record the polygons next to those edges that are active */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	/* if edge is not collapsed */
	if (!topology->half_edges[i].collapsed)
	{
	    /* if edge is not boundary */
	    if (!topology->half_edges[i].boundary)
	    {
		activity[topology->half_edges[i].left_face] = true;
	    }
	}
    }
    
    /* build the list of active polygons */
    for (i = 0 ; i < topology->mesh->primitivesets[0]->num_indices / 3 ; i++)
    {
	if (activity[i])
	{
	    xg_list_add_item_end(active_polygons, i);
	}
    }
    
    free(activity);

    return active_polygons;
}

/*!
  \brief Counts the number of edges in a given topology that are not yet
  collapsed.

  \param topology A topology.

  \return The number of uncollapsed edges.
*/
unsigned int xg_topology_get_num_uncollapsed_edges(const XGTopology* topology)
{
    unsigned int count;
    unsigned int i;
    
    /* check all half_edges */
    count = 0;
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	if (!topology->half_edges[i].collapsed)
	{
	    count++;
	}
    }

    return count;
}

/*!
  \brief Consults the given edge for its polygon index and then returns the
  other vertices in this polygon.

  \param topology A topology.

  \param edge_index The edge.

  \return A new list of indices to vertices in the same polygon as the given edge.
*/
XGList* xg_topology_edge_get_polygon_vertices(const XGTopology* topology, unsigned int edge_index)
{
    XGList* result;
    
    result = xg_list_default(xg_list_new());
    
    xg_list_add_item_end(result, topology->half_edges[topology->half_edges[edge_index].prev].end_vertex);
    xg_list_add_item_end(result, topology->half_edges[edge_index].end_vertex);
    xg_list_add_item_end(result, topology->half_edges[topology->half_edges[edge_index].next].end_vertex);
    
    return result;
}
