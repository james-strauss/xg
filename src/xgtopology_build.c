/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Function for building a XGTopology struct from a CLmodel struct.
*/

#include <xg.h>

/*! 
  \brief Build a half-edge topology from an arbitrary mesh.

  \param xgmodel The XGmodel in which to place the topology once it is
  created.

  \param clmodel The model from which the half-edge topology is built.

  \return True, if the topology was built correctly, FALSE otherwise.

  \todo This function is too long, split it up.
*/
bool xg_topology_build(XGModel* xgmodel, const CLmodel* clmodel)
{
    unsigned int v0;                 /* temp storage for the 3 verts connected by each polygon */
    unsigned int v1;
    unsigned int v2;
    
    unsigned int i;                      
    
    XGHalfEdge*  half_edges;         /* quick pointer to save dereference cost */
    XGHalfEdge*  edge;               /* pointer to the edge that we are currently using */
    
    CLmesh*      mesh;
    
    XGList**     adjacent_edge_lists;
    XGList*      opposite_candidates;
    XGList*      boundary_edges;
    
    unsigned int opposite_guesses;   /* count of the number of half_edge opposites that are guessed */
    
    bool         build_fail;
    
    CL_FUNCENTRY();
    
    /* init result variable */
    build_fail = false;
    opposite_guesses = 0;

    /* check that this mesh uses triangular primitives */
    assert(clmodel->meshes[0]->primitivesets[0]->mode == GL_TRIANGLES);

    /* check that this mesh contains at least one triangle */
    assert(clmodel->meshes[0]->primitivesets[0]->num_indices != 0);

    /* init topology */
    xgmodel->fine_topology = xg_topology_default(xg_topology_new());
    xgmodel->fine_topology->num_half_edges = clmodel->meshes[0]->primitivesets[0]->num_indices;
    xgmodel->fine_topology->num_collapsed_half_edges = 0;
    xgmodel->fine_topology->half_edges = (XGHalfEdge*) CL_MALLOC(xgmodel->fine_topology->num_half_edges * sizeof(XGHalfEdge));
    if (!xgmodel->fine_topology->half_edges)
    {
	CL_ERROR("xg_topology_build() : ERROR : out of memory\n");
	return false;
    }

    for (i = 0 ; i < xgmodel->fine_topology->num_half_edges ; i++)
    {
	xg_half_edge_default(xgmodel->fine_topology->half_edges + i);
    }
    
    xgmodel->fine_topology->mesh = clDefaultMesh(clNewMesh());
    xgmodel->fine_topology->mesh = clCopyMesh(xgmodel->fine_topology->mesh, clmodel->meshes[0]);
    
    /* keep a pointer to the mesh and the half_edges to speed up accesses */
    half_edges = xgmodel->fine_topology->half_edges;    
    mesh = xgmodel->fine_topology->mesh;

    /* 
       loop through all the triangles in the mesh,
       use information in each mesh triangle to build three half_edges
    */
    for (i = 0 ; i < mesh->primitivesets[0]->num_indices / 3 ; i++)
    {
	v0 = mesh->primitivesets[0]->indices[i*3];
	v1 = mesh->primitivesets[0]->indices[i*3 + 1];
	v2 = mesh->primitivesets[0]->indices[i*3 + 2];
	
	/* edge 0 */
	edge = half_edges + (i*3);
	edge->end_vertex = v0;
	edge->left_face = i;
	edge->prev = i*3 + 2;
	edge->next = i*3 + 1;

	/* edge 1 */
	edge = half_edges + (i*3+1);
	edge->end_vertex = v1;
	edge->left_face = i;
	edge->prev = i*3;
	edge->next = i*3 + 2;

	/* edge 2 */
	edge = half_edges + (i*3+2);
	edge->end_vertex = v2;
	edge->left_face = i;
	edge->prev = i*3 + 1;
	edge->next = i*3;
    }
    
    /* setup the adjacent edge lists for the test below */
    adjacent_edge_lists = xg_topology_get_adjacent_edge_lists(xgmodel->fine_topology);
        
    /* 
       Check for adjacent_edge_lists with zero length. If a vertex is adjacent
       to zero edges, it isnt part of any polygons. A vertex that isnt part of
       any polygons cannot be merged. All vertices like this are added to the
       topology unused_vertices list.
    */
    for (i = 0 ; i < mesh->num_vertices ; i++)
    {
	if (xg_list_is_empty(adjacent_edge_lists[i]))
        {
	    xg_list_add_item_end(xgmodel->fine_topology->unused_vertices, i);
        }
    }
    CL_PRINTF("found %u unused vertices\n", xgmodel->fine_topology->unused_vertices->length);
    
    if(!xg_list_test(xgmodel->fine_topology->unused_vertices))
    {
	CL_ERROR("list test failed\n");
	return false;   /* Batch 5: report, do not abort the host */
    }
    
    /* init boundary_edges list for use in switch below */
    boundary_edges = xg_list_default(xg_list_new());
    
    /* loop through all edges, setting the opposite edges */
    for (i = 0 ; i < xgmodel->fine_topology->num_half_edges ; i++)
    {
	/* get intersection of two lists */
	opposite_candidates = xg_list_intersection(adjacent_edge_lists[half_edges[i].end_vertex], adjacent_edge_lists[half_edges[half_edges[i].prev].end_vertex]);

	/* switch on length of intersection list */
	switch (opposite_candidates->length)
        {
	    /*
	      if only one edge uses these verts then the edge is a surface
	      boundary edge, deal with these later
	    */
        case 1:
	    half_edges[i].boundary = true;
	    xg_list_add_item_end(boundary_edges, i);
	    break;
	    
	    /*
	      if two edges use these verts then the two edges are opposites, easy
	    */
        case 2:
	    half_edges[i].opposite = xg_list_first_not(opposite_candidates, i);
	    break;
	
	    /*
	      if three edges use these verts then I guess probably two are
	      opposites and one is a boundary, but who knows!
	    */
	case 3:
	    CL_ERROR("Two-surface edge %u : There are two possible opposites for this edge : ", i);
	    xg_list_print(opposite_candidates);
	    printf("\n");
	    build_fail = true;
	    break; 
	    
	    /* 
	       if four edges use these verts then I guess we have two pairs
	       try group according to occurance in list
	    */
	case 4:
	    {
		unsigned int opposite_guess = -1;
		unsigned int edge_index = 0;
		
		edge_index = xg_list_index_of(opposite_candidates, i);
		
		if (edge_index % 2 == 0)
		{
		    /*
		      The edge is in an EVEN position. Guess the opposite in
		      an ODD position
		    */
		    opposite_guess = edge_index + 1;
		    opposite_guess = xg_list_item_at(opposite_candidates, opposite_guess);
		    half_edges[i].opposite = opposite_guess;
		}
		else
		{
		    /*
		      The edge is in an ODD position. Guess the opposite in an EVEN position
		    */
		    opposite_guess = edge_index - 1;
		    opposite_guess = xg_list_item_at(opposite_candidates, opposite_guess);
		    half_edges[i].opposite = opposite_guess;
		}
	    }
	    opposite_guesses++;
	    break;

	    /*
	      if more than two edges use these verts the the model is not
	      well-formed, exit
	    */
        default:
	    CL_ERROR("Multi-surface edge %u : There is more than one possible opposite for this edge : ", i);
	    xg_list_print(opposite_candidates);
	    printf("\n");
	    build_fail = true;
	    break;
        }
	xg_list_delete(opposite_candidates);
    }
    
    CL_PRINTF("%s() : %u half-edge opposites were guessed\n",
	      __FUNCTION__,
	      opposite_guesses);
  
    /* check whether any errors occured at the last step */
    if (build_fail)
    {
	CL_ERROR("Topology Build failed\n");
	return false;   /* Batch 5: report, do not abort the host */
    }
    
    /*
      now set the opposites of the boundary edges
      to do this, we create new edges to sit along the boundary, so called boundary opposites
    */
    if (!xg_list_is_empty(boundary_edges))
    {
	unsigned int old_num_half_edges = 0;
	XGHalfEdge*  old_half_edges = 0;
	XGListLink*  iterator;               /* iterator into boundary_edges list */
	unsigned int boundary_opposite = 0;
	unsigned int next_boundary = 0;      /* current index into the half_edges array */
          
	/* create new edges */
	old_num_half_edges = xgmodel->fine_topology->num_half_edges;
	old_half_edges = half_edges;
	xgmodel->fine_topology->num_half_edges = old_num_half_edges + boundary_edges->length;
	xgmodel->fine_topology->half_edges = (XGHalfEdge*) CL_MALLOC(xgmodel->fine_topology->num_half_edges * sizeof(XGHalfEdge));
	if (!xgmodel->fine_topology->half_edges)
	{
	    CL_ERROR("xg_topology_build() : ERROR : out of memory\n");
	    return false;
	}
	half_edges = xgmodel->fine_topology->half_edges;
	
	/* init new edges */
	for (i = 0 ; i < xgmodel->fine_topology->num_half_edges ; i++)
	{
	    xg_half_edge_default(half_edges + i);
	}
	
	/* copy old edges to new array */
	for (i = 0 ; i < old_num_half_edges ; i++)
	{
	    xg_half_edge_copy(&half_edges[i], &old_half_edges[i]);
        } 
	
	/* loop through boundaries and set opposites */
	next_boundary = old_num_half_edges;
	
	for (iterator = boundary_edges->first ; iterator ; iterator = iterator->next)
	{
	    half_edges[iterator->item].opposite = next_boundary;
	    half_edges[iterator->item].boundary = false;
	    half_edges[next_boundary].opposite = iterator->item;
	    
	    /* also set_end_vertex() and set_boundary() for this new boundary opposite */
	    half_edges[next_boundary].end_vertex = half_edges[half_edges[iterator->item].prev].end_vertex;
	    half_edges[next_boundary].boundary = true;
	    next_boundary++;
	}
	
	/*
	  now set next and previous of all boundary opposites
	  go through boundary_edges list and check opposite of each
	*/
	for (iterator = boundary_edges->first ; iterator ; iterator = iterator->next)
	{
	    boundary_opposite = half_edges[iterator->item].opposite;
	    
	    half_edges[boundary_opposite].prev = xg_topology_walk_next_reverse_last(xgmodel->fine_topology, boundary_opposite);
	    half_edges[boundary_opposite].next = xg_topology_walk_prev_reverse_last(xgmodel->fine_topology, boundary_opposite);
	}
	
	/* free the old half_edges */
	free(old_half_edges);
    }
    
    /* free the lists */
    for (i = 0 ; i < mesh->num_vertices ; i++)
    {
	xg_list_delete(adjacent_edge_lists[i]);
    }
    free(adjacent_edge_lists);

    /* copy the complete fine topology into coarse topology ready for xgMerge_treeBuild() */
    xgmodel->coarse_topology = xg_topology_default(xg_topology_new());

    /*
    printf("!!!!!!!!! %s() end : ft->uv= %p, ct->uv = %p\n",
	   __FUNCTION__,
	   (void*) xgmodel->fine_topology->unused_vertices,
	   (void*) xgmodel->coarse_topology->unused_vertices);
    */

    xg_topology_copy(xgmodel->coarse_topology, xgmodel->fine_topology);

    /* cleanup */
    xg_list_delete(boundary_edges);

    CL_FUNCEXIT();
    return true;
}
