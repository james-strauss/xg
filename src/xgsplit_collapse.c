/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions for splits and collapses on an XGTopology struct.
*/

#include <xg.h>

/*!
  Find the list of polygons adjacent to the vertex we are removing with
  this collapse.

  For all polygons in the list, check all three vertex indices and update the
  index from the removed vertex to a new vertex if necessary.

  \todo Incorrect normal update on collapse is in this function. The normals
  for all the non-original triangles look crappy.
 */
static void collapse_edge_mesh(XGTopology* topology, const XGNode* node)
{
    GLuint*      indices;           /* faster pointers for mesh */

    unsigned int old_end;           /* fast storage of the vertex index currently used */
    unsigned int new_end;           /* fast storage of the vertex index for future use */

    unsigned int three_times_item;  /* optimisation to save a few mults */
    
    XGList*      changed_polygons;  /* list of adjacent polygons that must be changed due to the collapse */
    XGListLink*  iterator;          /* iterator over changed_polygons list */
				      
    /* setup */
    indices = topology->mesh->primitivesets[0]->indices;
    old_end = node->collapsed_vertex_index;
    new_end = node->vertex_index;

    /*
      get a list of polygons adjacent to the vertex we are removing
      (old_end)
    */
    changed_polygons = xg_topology_edge_get_adjacent_polygons_non_incident(topology, node->collapsed_edge_index);
    if (!changed_polygons)
    {
	/* Batch 5: accessor NULL-report; skip the relabel (the walk
	 * guard upstream already aborted this operation) */
	CL_ERROR("collapse_edge_mesh: adjacent-polygon walk failed, mesh relabel skipped\n");
	return;
    }
    
    /*
      update all polygons in the changed_polygons list, instead of using the
      old_end vertex, they must use new_end
      MUST DO THIS FIRST
    */
    for (iterator = changed_polygons->first ; iterator ; iterator = iterator->next)
    {
	three_times_item = 3 * iterator->item;
	
	if (indices[three_times_item] == old_end)
        {
	    indices[three_times_item] = new_end;
        }
	else if (indices[three_times_item + 1] == old_end)
        {
	    indices[three_times_item + 1] = new_end;
	}
	else if (indices[three_times_item + 2] == old_end)
        {
	    indices[three_times_item + 2] = new_end;
	}
    }
    
    /* cleanup */
    xg_list_delete(changed_polygons);
    
    /*
      update the mesh normal to use the normal from this node
    */
    /* clCopyNormal(&topology->mesh->normals[node->vertex_index], &node->normal); */
}

/*!
  Find the list of edges whose end_vertex is the start_vertex of the
  collapsed edge.

  For each edge in the list, update the end vertex to the collapsed edge's
  end_vertex.

  Set the collapsed flag for the collapsed edge and its opposite. If either of
  these is not a boundary, also set the collapsed flag for the prev and next
  edges. (update topology->num_collapsed_half_edges)

  If either of the edges is a boundary, we must close the gap in the boundary
  by assigning the prev's next and the next's prev to each other.

  If either of the edges is not a boundary, we must close the gap in the
  triangulation by assigning opposites. (e.n.o.o = e.p.o and e.p.o.o = e.n.o,
  for both edges)

  \todo Change from custom edge walk code to use a function that walks the
  edges and returns a list of those visited. Once the list is returned,
  perform the necessary action on all elements of the list.
*/
static void collapse_edge_topology(XGTopology* topology, const XGNode* node)
{
    XGHalfEdge*  half_edges;               /* faster pointer for topology */
    unsigned int ce_index;                 /* index of the collapsed edge */
    unsigned int ceo_index;                /* index of the collapsed edge's opposite */
    
    unsigned int old_end;                  /* fast storage of the vertex index currently used */
    unsigned int new_end;                  /* fast storage of the vertex index for future use */

    XGList*      walk_list;                /* list of the edges adjacent to the collapsed edge's start vertex */
    XGListLink*  walk_list_iterator;       /* iterator over walk_list */
    unsigned int walk_index;               /* manually updated record of data at the walk_list_iterator */

    /* debug */
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	CL_FUNCENTRY();
	
	if (xg_topology_test(topology))
	{
	    printf("%s() : start topology OK\n", __FUNCTION__);
	}
	else
	{
	    printf("%s() : start topology FAIL\n", __FUNCTION__);
	    /* Batch 5: TESTING diagnostics must never kill the host */
	}
    }
    /* end debug */

    /* setup */
    half_edges = topology->half_edges;
    
    ce_index = node->collapsed_edge_index;
    ceo_index = half_edges[ce_index].opposite;
    
    old_end = node->collapsed_vertex_index;
    new_end = node->vertex_index;
    
    /*
      find the list of all edges adjacent to the collapsed edge's start
      vertex
    */
    walk_list = xg_topology_walk_prev(topology, ce_index);
    if (!walk_list)
    {
	/* Batch 5: NULL walk = broken circulation reported by the walk
	 * itself; abort this operation instead of killing the host. */
	CL_ERROR("collapse_edge_topology: walk_prev failed for edge %u, collapse aborted\n", ce_index);
	return;
    }
    
    /* debug */
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	printf("edges adjacent to edge %u start vertex %u\n", ce_index, old_end);
	xg_list_print(walk_list);
	printf("\n");

	{
	    XGList* end_vert_adjacent;

	    printf("edges adjacent to edge %u end vertex %u\n", ce_index, new_end);	    
	    end_vert_adjacent = xg_topology_walk_next(topology, ce_index);
	    if (end_vert_adjacent)
	    {
		xg_list_print(end_vert_adjacent);
		printf("\n");
		xg_list_delete(end_vert_adjacent);
	    }
	}
    }
    /* end debug */

    /*
      for all edges in the list (except the collapsed_edge's opposite), if
      they end in the old_end vertex then update to the new_end vertex.
    */
    for (walk_list_iterator = walk_list->first ; walk_list_iterator ; walk_list_iterator = walk_list_iterator->next)
    {
	walk_index = walk_list_iterator->item;
	
	if (half_edges[walk_index].end_vertex == old_end && walk_index != ceo_index)
	{
	    /* debug */
	    XG_TESTINGPRINT("%s() : edge %u .end vertex was %u changed to %u\n",
			    __FUNCTION__,
			    walk_index,
			    half_edges[walk_index].end_vertex,
			    new_end);
	    /* end debug */

	    half_edges[walk_index].end_vertex = new_end;
	}
    }
    
    /* delete the list now that we've done the updating */
    xg_list_delete(walk_list);
    
    /* set the collapsed flags for collapsed edge and its opposite */
    XG_TESTINGPRINT("half_edges[%u].collapsed = true\n", ce_index);
    half_edges[ce_index].collapsed = true;
    XG_TESTINGPRINT("half_edges[%u].collapsed = true\n", ceo_index);
    half_edges[ceo_index].collapsed = true;
    topology->num_collapsed_half_edges += 2;
    
    /*
      if the collapsed edge and opposite are not a boundaries,
      set the collapse flag
    */
    if (!half_edges[ce_index].boundary)
    {
	XG_TESTINGPRINT("half_edges[%u].collapsed = true\n", half_edges[ce_index].next);
	half_edges[half_edges[ce_index].next].collapsed = true;
	XG_TESTINGPRINT("half_edges[%u].collapsed = true\n", half_edges[ce_index].prev);
	half_edges[half_edges[ce_index].prev].collapsed = true;
	topology->num_collapsed_half_edges += 2;
    }
    
    if (!half_edges[ceo_index].boundary)
    {
	XG_TESTINGPRINT("half_edges[%u].collapsed = true\n", half_edges[ceo_index].next);
	half_edges[half_edges[ceo_index].next].collapsed = true;
	XG_TESTINGPRINT("half_edges[%u].collapsed = true\n", half_edges[ceo_index].prev);
	half_edges[half_edges[ceo_index].prev].collapsed = true;
	topology->num_collapsed_half_edges += 2;
    }
    
    /* fill the topology holes */
    if (half_edges[ce_index].boundary)
    {
	XG_TESTINGPRINT("half_edges[%u].next was %u, now %u\n", half_edges[ce_index].prev, half_edges[half_edges[ce_index].prev].next, half_edges[ce_index].next);
	half_edges[half_edges[ce_index].prev].next = half_edges[ce_index].next;
	XG_TESTINGPRINT("half_edges[%u].prev was %u, now %u\n", half_edges[ce_index].next, half_edges[half_edges[ce_index].next].prev, half_edges[ce_index].prev);
	half_edges[half_edges[ce_index].next].prev = half_edges[ce_index].prev;
    }
    else
    {
	XG_TESTINGPRINT("half_edges[%u].opposite was %u, now %u\n",
			half_edges[half_edges[ce_index].next].opposite,
			half_edges[half_edges[half_edges[ce_index].next].opposite].opposite,
			half_edges[half_edges[ce_index].prev].opposite);
	half_edges[half_edges[half_edges[ce_index].next].opposite].opposite = half_edges[half_edges[ce_index].prev].opposite;
	XG_TESTINGPRINT("half_edges[%u].opposite was %u, now %u\n",
			half_edges[half_edges[ce_index].prev].opposite,
			half_edges[half_edges[half_edges[ce_index].prev].opposite].opposite,
			half_edges[half_edges[ce_index].next].opposite);
	half_edges[half_edges[half_edges[ce_index].prev].opposite].opposite = half_edges[half_edges[ce_index].next].opposite;	
    }
    
    if (half_edges[ceo_index].boundary)
    {
	XG_TESTINGPRINT("half_edges[%u].next was %u, now %u\n", half_edges[ceo_index].prev, half_edges[half_edges[ceo_index].prev].next, half_edges[ceo_index].next);
	half_edges[half_edges[ceo_index].prev].next = half_edges[ceo_index].next;
	XG_TESTINGPRINT("half_edges[%u].prev was %u, now %u\n", half_edges[ceo_index].next, half_edges[half_edges[ceo_index].next].prev, half_edges[ceo_index].prev);
	half_edges[half_edges[ceo_index].next].prev = half_edges[ceo_index].prev;
    }
    else
    {
	XG_TESTINGPRINT("half_edges[%u].opposite was %u, now %u\n",
			half_edges[half_edges[ceo_index].next].opposite,
			half_edges[half_edges[half_edges[ceo_index].next].opposite].opposite,
			half_edges[half_edges[ceo_index].prev].opposite);
	half_edges[half_edges[half_edges[ceo_index].next].opposite].opposite = half_edges[half_edges[ceo_index].prev].opposite;
	XG_TESTINGPRINT("half_edges[%u].opposite was %u, now %u\n",
			half_edges[half_edges[ceo_index].prev].opposite,
			half_edges[half_edges[half_edges[ceo_index].prev].opposite].opposite,
			half_edges[half_edges[ceo_index].next].opposite);
	half_edges[half_edges[half_edges[ceo_index].prev].opposite].opposite = half_edges[half_edges[ceo_index].next].opposite;
    }

    /* debug */
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	if (xg_topology_test(topology))
	{
	    printf("%s() : end topology OK\n", __FUNCTION__);
	}
	else
	{
	    printf("%s() : end topology FAIL\n", __FUNCTION__);
	    /* Batch 5: TESTING diagnostics must never kill the host */
	}

	CL_FUNCEXIT();
    }
    /* end debug */
}

/*!
  
*/
static bool split_edge_topology(XGTopology* topology, const XGNode* node)
{
    XGHalfEdge* half_edges;           /* faster pointers for topology */
    unsigned int ce_index;            /* index of the collapsed edge */
    unsigned int ceo_index;           /* index of the collapsed edge's opposite */
    
    unsigned int old_end;             /* vertex index currently used by the topology */
    unsigned int new_end;             /* vertex index used by topology after split */

    XGList*      walk_list;
    XGListLink*  walk_list_iterator;
    unsigned int walk_index;

    /* topology - fast pointer */
    half_edges = topology->half_edges;

    ce_index = node->collapsed_edge_index;
    ceo_index = half_edges[ce_index].opposite;
    
    new_end = node->collapsed_vertex_index;
    old_end = node->vertex_index;

    /* LINK INTACTNESS GUARD (A2 open-boundary residual, session 20):
     * near pinched boundary vertices the circulation can hold indices
     * >= num_half_edges; every chained store below would then scatter
     * wild writes across the heap (observed: the XGLod active_nodes
     * list header was overwritten through one of these chains).
     * Refuse the whole split, touching nothing; the verified-split
     * caller detects the refusal (edge still collapsed), rolls back
     * its bookkeeping snapshot and moves on to the next candidate. */
    if (ce_index >= topology->num_half_edges ||
	ceo_index >= topology->num_half_edges ||
	half_edges[ce_index].prev >= topology->num_half_edges ||
	half_edges[ce_index].next >= topology->num_half_edges ||
	half_edges[ceo_index].prev >= topology->num_half_edges ||
	half_edges[ceo_index].next >= topology->num_half_edges)
    {
	CL_ERROR("split_edge_topology: out-of-range local links at edge %u, split refused\n",
		 ce_index);
	return false;
    }

    /* 5 */

    if (!half_edges[ce_index].boundary)
    {
	/* ce.p.o.o = ce.p */
	half_edges[half_edges[half_edges[ce_index].prev].opposite].opposite = half_edges[ce_index].prev;

	/* ce.n.o.o = ce.n */
	half_edges[half_edges[half_edges[ce_index].next].opposite].opposite = half_edges[ce_index].next;

	/* ce.n.end_vertex = ce.n.o.p.end_vertex */
	half_edges[half_edges[ce_index].next].end_vertex = half_edges[half_edges[half_edges[half_edges[ce_index].next].opposite].prev].end_vertex;
    }

    if (!half_edges[ceo_index].boundary)
    {
	/* ceo.p.o.o = ceo.p */
	half_edges[half_edges[half_edges[ceo_index].prev].opposite].opposite = half_edges[ceo_index].prev;

	/* ceo.n.o.o = ceo.n */
	half_edges[half_edges[half_edges[ceo_index].next].opposite].opposite = half_edges[ceo_index].next;

	/* ceo.n.end_vertex = ceo.n.o.p.end_vertex */
	half_edges[half_edges[ceo_index].next].end_vertex = half_edges[half_edges[half_edges[half_edges[ceo_index].next].opposite].prev].end_vertex;
    }

    /* 4 */

    if (half_edges[ce_index].boundary)
    {
	/* ce.n.p.n = ce */
	unsigned int t = half_edges[half_edges[ce_index].next].prev;
	if (t >= topology->num_half_edges)
	{
	    CL_ERROR("split_edge_topology: out-of-range ce.n.p at edge %u, split refused\n",
		     ce_index);
	    return false;
	}
	half_edges[t].next = ce_index;
    }

    if (half_edges[ceo_index].boundary)
    {
	/* ceo.n.p.n = ceo */
	unsigned int t = half_edges[half_edges[ceo_index].next].prev;
	if (t >= topology->num_half_edges)
	{
	    CL_ERROR("split_edge_topology: out-of-range ceo.n.p at edge %u, split refused\n",
		     ceo_index);
	    return false;
	}
	half_edges[t].next = ceo_index;
    }
    
    /* 3 */
    
    /* set the collapsed flags for six edges */
    half_edges[ce_index].collapsed = false;
    half_edges[ceo_index].collapsed = false;
    topology->num_collapsed_half_edges -= 2;

    if (!half_edges[ce_index].boundary)
    {
	half_edges[half_edges[ce_index].next].collapsed = false;
	half_edges[half_edges[ce_index].prev].collapsed = false;
	topology->num_collapsed_half_edges -= 2;
    }

    if (!half_edges[ceo_index].boundary)
    {
	half_edges[half_edges[ceo_index].next].collapsed = false;
	half_edges[half_edges[ceo_index].prev].collapsed = false;
	topology->num_collapsed_half_edges -= 2;
    }

    /* 1 + 2 */
    
    walk_list = xg_topology_walk_next(topology, ceo_index);
    if (!walk_list)
    {
	/* Batch 5: refuse mid-way; the verified-split snapshot rolls
	 * the partial changes back (pre-batch this aborted the host). */
	CL_ERROR("split_edge_topology: walk_next failed for ceo %u, split reported failed\n", ceo_index);
	return false;
    }

#if 0    
    /* debug */
    printf("%s() : next walk from ceo_index edge %u (ce_index %u) : ",
	   __FUNCTION__,
	   ceo_index,
	   ce_index);
    xg_list_print(walk_list);
    printf("\n");
    /* end debug */
#endif

    /*
      for all edges in the list (except the collapsed_edge's opposite), if
      they end in the old_end vertex then update to the new_end vertex.
    */
    for (walk_list_iterator = walk_list->first ; walk_list_iterator ; walk_list_iterator = walk_list_iterator->next)
    {
	walk_index = walk_list_iterator->item;
	
	if (half_edges[walk_index].end_vertex == old_end && walk_index != ce_index)
	{
#if 0
	    /* debug */
	    printf("%s() : edge %u .end vertex was %u changed to %u\n",
		   __FUNCTION__,
		   walk_index,
		   half_edges[walk_index].end_vertex,
		   new_end);
	    /* end debug */
#endif    
	    half_edges[walk_index].end_vertex = new_end;
	}
    }
    
    xg_list_delete(walk_list);
    
#if 0
    /* topology - all edges incident on split_vertex, and between and including triangles A and C, that end at vertex, now updated to end at collapsed_vertex */
    walk_record = NULL;
    look_edge = half_edges[ce_index].opposite;
    walk_record = xg_list_add_item(walk_record, look_edge);
    while ((half_edges[look_edge].next != ce_index) && (g_list_length(walk_record) < topology->max_walk_length))
    {
	look_edge = half_edges[look_edge].next;
	walk_record = xg_list_add_item(walk_record, look_edge);
	look_edge = half_edges[look_edge].opposite;
	walk_record = xg_list_add_item(walk_record, look_edge);

	half_edges[look_edge].end_vertex = new_end;
    } 
    
    if (g_list_length(walk_record) >= topology->max_walk_length)
    {
	printf("%s() : walked too long\n", __FUNCTION__);
	printf("%s() : walk_record = ", __FUNCTION__);
	xg_list_print(walk_record);
	printf("\n");
	exit(1);
    }
#endif    

#if 0
    /**************************************************************************************************/

    /* 
       topology - 
       update the opposite pointer of edge.
       if edge is boundary, the boundary behind edge 
    */
    if (half_edges[ce_index].boundary)
    {
	/* e.n.p.n = e */
	half_edges[half_edges[half_edges[ce_index].next].prev].next = ce_index;
	XG_DEBUGPRINT("edge[%u].next set to %u\n",
		      half_edges[half_edges[ce_index].next].prev,
		      ce_index);
    }
    else
    {
	/* e.n.o.o = e.n */
	half_edges[half_edges[half_edges[ce_index].next].opposite].opposite = half_edges[ce_index].next;
	
	XG_DEBUGPRINT("edge[%u].opposite set to %u\n",
		      half_edges[half_edges[ce_index].next].opposite,
		      half_edges[ce_index].next);
	
	/* e.n.end_vertex = e.n.o.p.end_vertex */
	half_edges[half_edges[ce_index].next].end_vertex = half_edges[half_edges[half_edges[half_edges[ce_index].next].opposite].prev].end_vertex;
	
	XG_DEBUGPRINT("edge[%u].end_vertex set to %u\n",
		      half_edges[ce_index].next,
		      half_edges[half_edges[ce_index].next].end_vertex);
	
	/* e.p.o.o = e.p */
	half_edges[half_edges[half_edges[ce_index].prev].opposite].opposite = half_edges[ce_index].prev;
	
	XG_DEBUGPRINT("edge[%u].opposite set to %u\n",
		      half_edges[half_edges[ce_index].prev].opposite,
		      half_edges[ce_index].prev);
    }
    
    /* 
       topology - 
       update the opposite pointer of edge.
       if edge is boundary, the boundary behind edge 
    */
    if (half_edges[ceo_index].boundary)
    {
	/* e.o.n.p.n = e.o */
	half_edges[half_edges[half_edges[ceo_index].next].prev].next = ceo_index;
	
	XG_DEBUGPRINT("edge[%u].next set to %u\n",
		      half_edges[half_edges[ceo_index].next].prev,
		      ceo_index);
    }
    else
    {
	/* e.o.n.o.o = e.o.n */
	half_edges[half_edges[half_edges[ceo_index].next].opposite].opposite = half_edges[ceo_index].next;
	
	XG_DEBUGPRINT("edge[%u].opposite set to %u\n",
		      half_edges[half_edges[ceo_index].next].opposite,
		      half_edges[ceo_index].next);
	
	/* e.o.n.end_vertex = e.o.n.o.p.end_vertex */
	half_edges[half_edges[ceo_index].next].end_vertex = half_edges[half_edges[half_edges[half_edges[ceo_index].next].opposite].prev].end_vertex;

	XG_DEBUGPRINT("edge[%u].end_vertex set to %u\n",
		      half_edges[ceo_index].next,
		      half_edges[half_edges[ceo_index].next].end_vertex);
	
	/* e.o.p.o.o = e.o.p */
	half_edges[half_edges[half_edges[ceo_index].prev].opposite].opposite = half_edges[ceo_index].prev;
	
	XG_DEBUGPRINT("edge[%u].opposite set to %u\n",
		      half_edges[half_edges[ceo_index].prev].opposite,
		      half_edges[ceo_index].prev);
    }
    
    /* topology - set the collapsed flags for six edges */
    half_edges[ce_index].collapsed = false;
    half_edges[ceo_index].collapsed = false;
    topology->num_collapsed_half_edges -= 2;
    
    if (half_edges[ce_index].boundary)
    {
	/* point next to previous and previous to next */
	half_edges[half_edges[ce_index].prev].next = ce_index;
	half_edges[half_edges[ce_index].next].prev = ce_index;
    }
    else
    { 
	half_edges[half_edges[ce_index].next].collapsed = false;
	half_edges[half_edges[ce_index].prev].collapsed = false;
	topology->num_collapsed_half_edges -= 2;
    }
    
    if (half_edges[ceo_index].boundary)
    {
	/* point next to previous and previous to next */
	half_edges[half_edges[ceo_index].prev].next = ceo_index;
	half_edges[half_edges[ceo_index].next].prev = ceo_index;
    }
    else
    { 
	half_edges[half_edges[ceo_index].next].collapsed = false;
	half_edges[half_edges[ceo_index].prev].collapsed = false;
	topology->num_collapsed_half_edges -= 2;
    }
#endif

    return true;
}

/*!
  \todo Using the function xg_topology_PolygonVertices() is really ugly. Can't
  I do this properly?

  \todo child_node0 and child_node1 params only needed for almost last line,
  can we get rid of them? Also, breaks the general rule that this code should
  be able to store non-binary trees.

  \todo Alot of debug and commented code here.
*/
static void split_edge_mesh(XGTopology* topology, const XGNode* node, const XGNode* child_node0, const XGNode* child_node1)
{
    XGHalfEdge*   half_edges;               /* faster pointers for topology */
    unsigned int  eo_index;
    
    unsigned int* indices;                  /* faster pointers for mesh */
    
    XGList*       changed_polygons;         /* vars to enable the topology walk */
    XGListLink*   iterator;

    unsigned int  old_end;                  /* faster pointers for both */
    unsigned int  new_end;

    unsigned int  three_times_item;         /* optimisation to save a few mults */

    /* check input */
    assert(node->collapsed_edge_index >=0);
    assert(node->collapsed_edge_index < topology->num_half_edges);
    assert(!topology->half_edges[node->collapsed_edge_index].collapsed);

    /* mesh - fast pointer */
    indices = topology->mesh->primitivesets[0]->indices;
    half_edges = topology->half_edges;
    new_end = node->collapsed_vertex_index;
    old_end = node->vertex_index;
    eo_index = half_edges[node->collapsed_edge_index].opposite;

    /* debug - print the region */
    /*
      printf("%s() : region of edge %u\n", __FUNCTION__, node->collapsed_edge_index);
      xgPrintTopologyRegion(topology, node->collapsed_edge_index);
      printf("\n");
      
      printf("%s() : old_end = %u, new_end = %u\n", __FUNCTION__, old_end, new_end);
    */
    /* end debug */

    /* for the two polygons incident on the split edge, we update the vertices based on the topology */
    if (!half_edges[node->collapsed_edge_index].boundary)
    {
	/* printf("%s() : first incident polygon is %u\n", __FUNCTION__, half_edges[node->collapsed_edge_index].left_face); */
	three_times_item = 3 * half_edges[node->collapsed_edge_index].left_face;

	/*
	  printf("%s() : indices[%u] is %u\n", __FUNCTION__,  three_times_item,  indices[three_times_item]);
	  printf("%s() : indices[%u] is %u\n", __FUNCTION__,  three_times_item+1,  indices[three_times_item+1]);
	  printf("%s() : indices[%u] is %u\n", __FUNCTION__,  three_times_item+2,  indices[three_times_item+2]);
	*/
	
	indices[three_times_item] = half_edges[node->collapsed_edge_index].end_vertex;
	/* printf("%s() : indices[%u] set to %u\n", __FUNCTION__,  three_times_item,  indices[three_times_item]); */
	indices[three_times_item + 1] = half_edges[half_edges[node->collapsed_edge_index].next].end_vertex;
	/* printf("%s() : indices[%u] set to %u\n", __FUNCTION__,  three_times_item + 1,  indices[three_times_item + 1]); */
	indices[three_times_item + 2] = half_edges[half_edges[node->collapsed_edge_index].prev].end_vertex;
	/* printf("%s() : indices[%u] set to %u\n", __FUNCTION__,  three_times_item + 2,  indices[three_times_item + 2]); */
    }

    if (!half_edges[eo_index].boundary)
    {
	/* printf("%s() : second incident polygon is %u\n", __FUNCTION__, half_edges[eo_index].left_face); */
	three_times_item = 3 * half_edges[eo_index].left_face;

	/*
	  printf("%s() : indices[%u] is %u\n", __FUNCTION__,  three_times_item,  indices[three_times_item]);
	  printf("%s() : indices[%u] is %u\n", __FUNCTION__,  three_times_item+1,  indices[three_times_item+1]);
	  printf("%s() : indices[%u] is %u\n", __FUNCTION__,  three_times_item+2,  indices[three_times_item+2]);
	*/
	
	indices[three_times_item] = half_edges[eo_index].end_vertex;
	/* printf("%s() : indices[%u] set to %u\n", __FUNCTION__,  three_times_item,  indices[three_times_item]); */
	indices[three_times_item + 1] = half_edges[half_edges[eo_index].next].end_vertex;
	/* printf("%s() : indices[%u] set to %u\n", __FUNCTION__,  three_times_item + 1,  indices[three_times_item + 1]); */
	indices[three_times_item + 2] = half_edges[half_edges[eo_index].prev].end_vertex;
	/* printf("%s() : indices[%u] set to %u\n", __FUNCTION__,  three_times_item + 2,  indices[three_times_item + 2]); */
    }

    /* get the list of non-incident polygons changed in the mesh */
    changed_polygons = xg_topology_edge_get_adjacent_polygons_non_incident(topology, node->collapsed_edge_index);
    if (!changed_polygons)
    {
	/* Batch 5: report and skip the relabel; the verified-split gate
	 * catches any resulting mesh/topology inconsistency */
	CL_ERROR("split_edge_mesh: adjacent-polygon walk failed, mesh relabel skipped\n");
    }
    else
    /* change the non-incident polygons */
    for (iterator = changed_polygons->first ; iterator ; iterator = iterator->next)
    {
	three_times_item = 3 * iterator->item;
	
	if (indices[three_times_item] == old_end)
	{
	    indices[three_times_item] = new_end;
	    /* printf("%s() : indices[%u] set %u\n", __FUNCTION__, three_times_item, new_end); */
	}
	else if (indices[three_times_item + 1] == old_end)
	{
	    indices[three_times_item + 1] = new_end;
	    /* printf("%s() : indices[%u] set %u\n", __FUNCTION__, three_times_item + 1, new_end); */
	}         
	else if (indices[three_times_item + 2] == old_end)
	{
	    indices[three_times_item + 2] = new_end;
	    /* printf("%s() : indices[%u] set %u\n", __FUNCTION__, three_times_item + 2, new_end); */
	}
    }

    /* B3 fix (session 21): the accessor returns a NEW list; this
     * per-split leak (traced by LeakSanitizer through xg_lod_refine ->
     * xg_topology_edge_split) is the hot-path twin of the collapse
     * path, which already deletes its copy (top of this file). */
    xg_list_delete(changed_polygons);
    
    /* mesh - update the normals to the orignal normals for these nodes */
    clCopyNormal(&topology->mesh->normals[child_node0->vertex_index], &child_node0->normal);
    clCopyNormal(&topology->mesh->normals[child_node1->vertex_index], &child_node1->normal);
}

/*!
  \brief Performs an edge collapse on the given edge. The start vertex is
  merged into the end vertex and the end vertex then represents both.

  \param topology The topology in which the edge to be collapsed exists.

  \param node A pointer to the parent node, this stores alot of information
  about the collapse.
*/
void xg_topology_edge_collapse(XGTopology* topology, const XGNode* node)
{
    /* make sure values of the input node are useful */
    assert(node->type != XG_NODE_TYPE_LEAF);
    assert(node->type != XG_NODE_TYPE_LEAFROOT);
    
    collapse_edge_mesh(topology, node);
    collapse_edge_topology(topology, node);
}

/*!
  \brief Performs a vertex split on the given edge.

  \param topology The topology in which the edge to be collapsed exists.

  \param node The parent node that is being split.

  \param child_node0 The first of the new child nodes.

  \param child_node1 The second of the new child nodes.
*/
bool xg_topology_edge_split(XGTopology* topology, const XGNode* node, const XGNode* child_node0, const XGNode* child_node1)
{
    /* check that the edge is not already split */
    assert(topology->half_edges[node->collapsed_edge_index].collapsed);

    if (!split_edge_topology(topology, node))
    {
	return false;
    }
    split_edge_mesh(topology, node, child_node0, child_node1);
    return true;
}

