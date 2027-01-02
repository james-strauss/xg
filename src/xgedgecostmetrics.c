/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org/

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : functions for determining costs for edges during merge
  tree build.
*/

#include <xg.h>

/*!
  \brief Calculates the edge cost for a single edge, using the
  random edge cost metric.
  
  \param topology The topology of which the edge is part.
  
  \param mt The partially built merge tree so far.

  \param edge_index The single edge whose cost is to be determined.

  \returns The cost of the edge.
*/
float xg_topology_cost_edge_random(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index)
{
    return XG_BASE_EDGE_COST + ((float) rand()) / ((float) RAND_MAX);
}


/*!
  \brief Calculates the edge cost for a single edge, using the numeric
  edge cost metric. The numeric metric assigns cost based on the
  numerical difference between the indices of the nodes at the start
  and the end of the edge.
  
  \param topology The topology of which the edge is part.
  
  \param mt The partially built merge tree so far.

  \param edge_index The single edge whose cost is to be determined.

  \returns The cost of the edge.
*/
float xg_topology_cost_edge_numeric(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index)
{
    unsigned int start_vertex;         /* the index of the vertex at which the edge starts */
    unsigned int end_vertex;           /*                                           ends */

    int          start_ancestor;       /* the index of the highest ancestor node for the start_vertex */
    int          end_ancestor;         /* (these are of signed type since they are subtracted) */

    /* get the start and end vertex indices */
    start_vertex = topology->half_edges[topology->half_edges[edge_index].prev].end_vertex;
    end_vertex   = topology->half_edges[edge_index].end_vertex;

    /* get the highest ancestor nodes of the start and end vertices */
    start_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[start_vertex]);
    end_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[end_vertex]);
    
    /* cost the edge */
    return XG_BASE_EDGE_COST * (start_ancestor - end_ancestor) * (start_ancestor - end_ancestor);
}


/*!
  \brief Calculates the cost of an edge in a topology using the length
  metric. The length metric calculates the length of the edge, assigning low
  costs to those edges with short length.

  \param topology The topology of which the edge is part.
  
  \param mt The partially built merge tree so far.

  \param edge_index The single edge whose cost is to be determined.

  \returns The cost of the edge.
*/
float xg_topology_cost_edge_length(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index)
{
    unsigned int start_vertex;         /* the index of the vertex at which the edge starts */
    unsigned int end_vertex;           /*                                           ends */
    CLnormal     edge_vector;          /* vector from the start_vertex to the end_vertex */
    
    /* get the start and end vertex indices */
    start_vertex = topology->half_edges[topology->half_edges[edge_index].prev].end_vertex;
    end_vertex   = topology->half_edges[edge_index].end_vertex;
    
    /* calculate length of edge */
    cluNormalDifference(&edge_vector,
			&topology->mesh->vertices[start_vertex],
			&topology->mesh->vertices[end_vertex]);
    
    /* update the length of the edge */
    return XG_BASE_EDGE_COST * cluNormalMagnitude(&edge_vector);
}

/*!
  \brief Calculates the cost of a single edge from the given topology. The
  cost is derived using the depth edge cost metric. This metric determines the
  difference in merge tree depth of the nodes at the start and end of the
  edge. Edges with nodes at similar depth are awarded low costs.

  \param topology The topology of which the edge is part.
  
  \param mt The partially built merge tree so far.

  \param edge_index The single edge whose cost is to be determined.

  \returns The cost of the edge.
*/
float xg_topology_cost_edge_depth(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index)
{
    unsigned int start_vertex;         /* the index of the vertex at which the edge starts */
    unsigned int end_vertex;           /*                                           ends */

    unsigned int start_ancestor;
    unsigned int end_ancestor;

    int          start_depth;
    int          end_depth;

    /* get the start and end vertex indices */
    start_vertex = topology->half_edges[topology->half_edges[edge_index].prev].end_vertex;
    end_vertex   = topology->half_edges[edge_index].end_vertex;
    
    start_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[start_vertex]);
    end_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[end_vertex]);

    /* get depths for ancestors */
    start_depth = mt->nodes[start_ancestor].depth;
    end_depth = mt->nodes[end_ancestor].depth;

    /* get cost */
    return XG_BASE_EDGE_COST + XG_BASE_EDGE_COST * (start_depth - end_depth) * (start_depth - end_depth);
}

/*!
  \brief Calculate the edge cost using the cones method. The cones method
  assigns low costs to those edges which, when collapsed, result in a small
  increase in normal cone volume.

  \param topology The topology of which the edge is part.
  
  \param mt The partially built merge tree so far.

  \param edge_index The single edge whose cost is to be determined.

  \returns The cost of the edge.
*/
float xg_topology_cost_edge_cones(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index)
{
    unsigned int start_vertex;         /* the index of the vertex at which the edge starts */
    unsigned int end_vertex;           /*                                           ends */

    unsigned int start_ancestor;
    unsigned int end_ancestor;

    CLUcone*     start_cone;
    CLUcone*     end_cone;
    CLUcone      merge_cone;

    /* get the start and end vertex indices */
    start_vertex = topology->half_edges[topology->half_edges[edge_index].prev].end_vertex;
    end_vertex   = topology->half_edges[edge_index].end_vertex;
    
    /* get the vertices highest ancestors in the current merge tree */
    start_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[start_vertex]);
    end_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[end_vertex]);

    /* get pointers to the normal cones at the start and end vertices */
    start_cone = &mt->nodes[start_ancestor].normal_cone;
    end_cone   = &mt->nodes[end_ancestor].normal_cone;

    /* create the merge cone */
    cluDefaultCone(&merge_cone);
    cluConeAddCone(&merge_cone,
		   start_cone,
		   end_cone);

    /* get cost */
    return XG_BASE_EDGE_COST
	+ merge_cone.half_angle
	- end_cone->half_angle;
}

/*!
  \brief Calculate the edge cost using the vertex bounds method. The vertex
  bounds method assigns low costs to those edges which, when collapsed, result
  in a small increase in vertex bounding sphere volume.

  \param topology The topology of which the edge is part.
  
  \param mt The partially built merge tree so far.

  \param edge_index The single edge whose cost is to be determined.

  \returns The cost of the edge.
*/
float xg_topology_cost_edge_vertex_bounds(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index)
{
    unsigned int start_vertex;         /* the index of the vertex at which the edge starts */
    unsigned int end_vertex;           /*                                           ends */

    unsigned int start_ancestor;
    unsigned int end_ancestor;

    CLUsphere*     start_sphere;
    CLUsphere*     end_sphere;
    CLUsphere      merge_sphere;

    /* get the start and end vertex indices */
    start_vertex = topology->half_edges[topology->half_edges[edge_index].prev].end_vertex;
    end_vertex   = topology->half_edges[edge_index].end_vertex;
    
    /* get the vertices highest ancestors in the current merge tree */
    start_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[start_vertex]);
    end_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[end_vertex]);
    
    /* get pointers to the normal spheres at the start and end vertices */
    start_sphere = &mt->nodes[start_ancestor].vertex_bound;
    end_sphere   = &mt->nodes[end_ancestor].vertex_bound;

    /* create the merge sphere */
    cluDefaultSphere(&merge_sphere);
    cluSphereAddSphere(&merge_sphere,
		       start_sphere,
		       end_sphere);
    
    /* get cost */
    return XG_BASE_EDGE_COST
	+ cluSphereVolume(&merge_sphere)
	- cluSphereVolume(start_sphere)
	- cluSphereVolume(end_sphere);
}

/*!
  \brief Calculate the edge cost using the triangle bounds method. The vertex
  bounds method assigns low costs to those edges which, when collapsed, result
  in a small increase in triangle bounding sphere volume.

  \param topology The topology of which the edge is part.
  
  \param mt The partially built merge tree so far.

  \param edge_index The single edge whose cost is to be determined.

  \returns The cost of the edge.
*/
float xg_topology_cost_edge_triangle_bounds(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index)
{
    unsigned int start_vertex;         /* the index of the vertex at which the edge starts */
    unsigned int end_vertex;           /*                                           ends */

    unsigned int start_ancestor;
    unsigned int end_ancestor;

    CLUsphere*     start_sphere;
    CLUsphere*     end_sphere;
    CLUsphere      merge_sphere;

    /* get the start and end vertex indices */
    start_vertex = topology->half_edges[topology->half_edges[edge_index].prev].end_vertex;
    end_vertex   = topology->half_edges[edge_index].end_vertex;
    
    /* get the vertices highest ancestors in the current merge tree */
    start_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[start_vertex]);
    end_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[end_vertex]);
    
    /* get pointers to the normal spheres at the start and end vertices */
    start_sphere = &mt->nodes[start_ancestor].triangle_bound;
    end_sphere   = &mt->nodes[end_ancestor].triangle_bound;

    /* create the merge sphere */
    cluDefaultSphere(&merge_sphere);
    cluSphereAddSphere(&merge_sphere,
		       start_sphere,
		       end_sphere);
    
    /* get cost */
    return XG_BASE_EDGE_COST
	+ cluSphereVolume(&merge_sphere)
	- cluSphereVolume(start_sphere)
	- cluSphereVolume(end_sphere);
}

/*!
  \brief Calculate the edge cost using the centroid method. The centroid
  method assigns low costs to those edges which have start and end nodes with
  nearby centroids.

  \param topology The topology of which the edge is part.
  
  \param mt The partially built merge tree so far.

  \param edge_index The single edge whose cost is to be determined.

  \returns The cost of the edge.
*/
float xg_topology_cost_edge_centroid(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index)
{
    unsigned int start_vertex;         /* the index of the vertex at which the edge starts */
    unsigned int end_vertex;           /*                                           ends */
    
    unsigned int start_ancestor;
    unsigned int end_ancestor;
    
    CLvertex*    start_centroid;
    CLvertex*    end_centroid;

    CLnormal     inter_centroid_distance;

    /* get the start and end vertex indices */
    start_vertex = topology->half_edges[topology->half_edges[edge_index].prev].end_vertex;
    end_vertex   = topology->half_edges[edge_index].end_vertex;
    
    start_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[start_vertex]);
    end_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[end_vertex]);
    
    /* get depths for ancestors */
    start_centroid = &mt->nodes[start_ancestor].centroid;
    end_centroid = &mt->nodes[end_ancestor].centroid;
    
    /* distance between two centroids */
    cluNormalDifference(&inter_centroid_distance, start_centroid, end_centroid);
    
    /* cost */
    return XG_BASE_EDGE_COST * cluNormalMagnitude(&inter_centroid_distance);
}


/*!
  \brief 

  \param topology The topology of which the edge is part.
  
  \param merge_tree The partially built merge tree so far.

  \param edge_index The single edge whose cost is to be determined.

  \returns The cost of the edge.
*/
float xg_topology_cost_edge_triangle_quality(const XGTopology* topology, const XGMergeTree* merge_tree, unsigned int edge_index)
{
    unsigned int start_vertex;               /* the index of the vertex at the start of param edge */
    unsigned int end_vertex;                 /* the index of the vertex at the end of param edge */

    XGList*      adjacent_polygons;
    XGListLink*  iterator;                   /* iterator for the adjacent_vertices list */

    unsigned int v0_index;
    unsigned int v1_index;
    unsigned int v2_index;

    unsigned int num_collapse_triangles;     /* the number of triangles adjacent to start_vertex */
    float*       pre_collapse_quality;       /* the normals of the adjacent traingles pre-collapse */
    float*       post_collapse_quality;      /* the normals of the adjacent traingles post-collapse */
    
    float        pre_total = 0.0f;           /* tally for total quality of precollapse triangles */
    float        post_total = 0.0f;          /*                            postcollapse          */

    float        result_cost;

    unsigned int i;

    /* init */
    end_vertex = topology->half_edges[edge_index].end_vertex;
    start_vertex = topology->half_edges[topology->half_edges[edge_index].opposite].end_vertex;

#if 0
    CL_PRINTF("pre collapse (%u -> %u)\n",
	      start_vertex,
	      end_vertex);
#endif
    
    /*
      create a list of the vertices adjacent to the vertex that will
      disappear after the collapse (the start_vertex)
    */
    adjacent_polygons = xg_topology_edge_get_adjacent_polygons_non_incident(topology, edge_index);
    
#if 0
    CL_PRINTF("polygons adjacent to edge %u : ", edge_index);
    xg_list_print(adjacent_polygons);
    printf("\n");
#endif

    /*
      if two or fewer verts are adjacent to edge start, no triangles exist that may
      foldover, so cleanup the list
    */
    if (adjacent_polygons->length == 0)
    {
	xg_list_delete(adjacent_polygons);
	return XG_MAX_EDGE_COST;
    }
    
    /*
      number of polygons pre collapse is equal to length of adjacent vertices
    */
    num_collapse_triangles = adjacent_polygons->length;
    //printf("num_collapse_triangles = %u\n", num_collapse_triangles);

    /*
      generate the pre-collapse polygon quality:
      
      for every vertex, we use it, the start_vertex and the next vertex in the
      list to generate a polygon normal
    */
    pre_collapse_quality = (float*) CL_MALLOC(num_collapse_triangles * sizeof(float));
    post_collapse_quality = (float*) CL_MALLOC(num_collapse_triangles * sizeof(float));
    if (!pre_collapse_quality || !post_collapse_quality)
    {
	/* Batch D2: report the quality as maximally expensive */
	CL_ERROR("xg_topology_cost_edge_triangle_quality() : ERROR : out of memory\n");
	free(pre_collapse_quality);
	free(post_collapse_quality);
	return XG_MAX_EDGE_COST;
    }
    
    i = 0;
    for (iterator = adjacent_polygons->first ; iterator ; iterator = iterator->next)
    {
	v0_index = topology->mesh->primitivesets[0]->indices[3 * iterator->item];
	v1_index = topology->mesh->primitivesets[0]->indices[3 * iterator->item + 1];
	v2_index = topology->mesh->primitivesets[0]->indices[3 * iterator->item + 2];

#if 0
	CL_PRINTF("pre : compute quality of triangle %u, %u->%u->%u\n",
		  iterator->item,
		  v0_index,
		  v1_index,
		  v2_index);
#endif
	
	pre_collapse_quality[i] = triangle_quality(&topology->mesh->vertices[v0_index],
						   &topology->mesh->vertices[v1_index],
						   &topology->mesh->vertices[v2_index]);

#if 0
	printf("pre_collapse_quality[%u] = %f\n", i, pre_collapse_quality[i]);
#endif

	/* update the triangle */
	if (v0_index == start_vertex)
	{
	    //printf("v0 update\n");
	    v0_index = end_vertex;
	}
	if (v1_index == start_vertex)
	{
	    //printf("v1 update\n");
	    v1_index = end_vertex;
	}
	if (v2_index == start_vertex)
	{
	    //printf("v2 update\n");
	    v2_index = end_vertex;
	}

#if 0
	CL_PRINTF("post : compute quality of triangle %u, %u->%u->%u\n",
		  iterator->item,
		  v0_index,
		  v1_index,
		  v2_index);
#endif

	post_collapse_quality[i] = triangle_quality(&topology->mesh->vertices[v0_index],
						    &topology->mesh->vertices[v1_index],
						    &topology->mesh->vertices[v2_index]);
	
#if 0
	printf("post_collapse_quality[%u] = %f\n", i, post_collapse_quality[i]);
#endif

	i++;
    }
    
    /* calc pre_total */
    for (i = 0 ; i < num_collapse_triangles ; i++)
    {
	pre_total += pre_collapse_quality[i];
    }
    //printf("pre_total = %f\n", pre_total);

    /* calc post_total */
    for (i = 0 ; i < num_collapse_triangles ; i++)
    {
	post_total += post_collapse_quality[i];
    }
    //printf("post_total = %f\n", post_total);    

    /* calc the cost */
    result_cost = (5.0f * XG_BASE_EDGE_COST) + XG_BASE_EDGE_COST * (pre_total - post_total);
    //printf("cost = %f\n", result_cost);    

#if 1
    if (result_cost <= 0.0f)
    {
	printf("negative result cost = %f\n", result_cost);
    }
#endif

#if 0
    if (result_cost <= 0.0f)
    {
	printf("num_collapse_triangles = %u\n", num_collapse_triangles);
	for (i = 0 ; i < num_collapse_triangles ; i++)
	{
	    printf("pre_collapse_quality[%u] = %f\n", i, pre_collapse_quality[i]);
	}
	printf("pre_total = %f\n", pre_total);
	for (i = 0 ; i < num_collapse_triangles ; i++)
	{
	    printf("post_collapse_quality[%u] = %f\n", i, post_collapse_quality[i]);
	}
	printf("post_total = %f\n", post_total);
	printf("cost = %f\n", result_cost);
	exit(0);
    }
#endif

    /* cleanup */
    xg_list_delete(adjacent_polygons);
    free(pre_collapse_quality);
    free(post_collapse_quality);

    /* debug */
    //exit(0);

    return result_cost;
}

static float (*pick_metric(unsigned int cost_metric_type))(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index)
{
    /* switch to the correct edge cost metric */
    switch(cost_metric_type)
    {
    case XG_COST_METRIC_RANDOM:
	XG_TESTINGPRINT("using the random edge cost metric\n");
	return xg_topology_cost_edge_random;
	
    case XG_COST_METRIC_NUMERIC:
	XG_TESTINGPRINT("using the numeric edge cost metric\n");
	return xg_topology_cost_edge_numeric;

    case XG_COST_METRIC_LENGTH:
	XG_TESTINGPRINT("using the length edge cost metric\n");
	return xg_topology_cost_edge_length;

    case XG_COST_METRIC_DEPTH:
	XG_TESTINGPRINT("using the depth edge cost metric\n");
	return xg_topology_cost_edge_depth;

    case XG_COST_METRIC_CONES:
	XG_TESTINGPRINT("using the cones edge cost metric\n");
	return xg_topology_cost_edge_cones;
	
    case XG_COST_METRIC_VERTEX_BOUNDS:
	XG_TESTINGPRINT("using the vertex bounds edge cost metric\n");
	return xg_topology_cost_edge_vertex_bounds;

    case XG_COST_METRIC_TRIANGLE_BOUNDS:
	XG_TESTINGPRINT("using the triangle bounds edge cost metric\n");
	return xg_topology_cost_edge_triangle_bounds;
	
    case XG_COST_METRIC_CENTROID:
	XG_TESTINGPRINT("using the centroid edge cost metric\n");
	return xg_topology_cost_edge_centroid;
	
    case XG_COST_METRIC_TRIANGLE_QUALITY:
	XG_TESTINGPRINT("using the triangle quality edge cost metric\n");
	return xg_topology_cost_edge_triangle_quality;

    default:
	CL_ERROR("Unknown cost metric type\n");
	return NULL;   /* Batch 5: report, do not abort the host */
	break;
    }
}

/*!
  \brief Calculate the costs for every uncollapsed edge in an entire
  topology.
  
  \param topology The topology whose edge costs will be calculated.

  \param mt The partially built merge tree so far.

  \param cost_metric_type The edge cost metric used to calculate edges.
*/
void xg_topology_cost_edges(XGTopology* topology, const XGMergeTree* mt, unsigned int cost_metric_type)
{
    unsigned int i;
    
    float        edge_cost_sum = 0.0f;    /* sum of the cost of all edges (used for average) */
    unsigned int edge_count    = 0;       /* count of edges               (used for average) */

    float        edge_cost_min = FLT_MAX;
    float        edge_cost_max = 0.0f;

    /* function pointer for the correct edge cost metric */
    float (*cost_edge)(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index) = NULL;
    
    CL_FUNCENTRY();

    /* pick metric */
    cost_edge = pick_metric(cost_metric_type);
    if (!cost_edge)
    {
	/* Batch 5: unknown metric type now yields NULL (used to exit);
	 * refuse the costing pass loudly */
	CL_ERROR("unknown cost metric type %u - costing skipped\n", cost_metric_type);
	return;
    }

    /*
      calculate the cost of every uncollapsed edge in the topology
    */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	/* if edge is not collapsed */
	if (!topology->half_edges[i].collapsed)
        {
	    /* calc cost */
	    topology->half_edges[i].cost = cost_edge(topology, mt, i);
	    
	    /* add edge cost to sum */
	    edge_cost_sum += topology->half_edges[i].cost;
	    edge_count++;

	    /* new min cost? */
	    if (topology->half_edges[i].cost < edge_cost_min)
	    {
		edge_cost_min = topology->half_edges[i].cost;
	    }

	    /* new max cost? */
	    if (topology->half_edges[i].cost > edge_cost_max)
	    {
		edge_cost_max = topology->half_edges[i].cost;
	    }
	}
    }
    
    printf("edge_cost_sum = %f\nedge_count = %u\naverage_cost = %f\nmin_cost = %f\nmax_cost = %f\n",
	   edge_cost_sum,
	   edge_count,
	   edge_cost_sum / (float) edge_count,
	   edge_cost_min,
	   edge_cost_max);

    CL_FUNCEXIT();
}

/*!
  \todo Add stuff to check how many edge in the region already had the
  correct cost. ie. how many didnt need to be updated.
 */
void xg_topology_cost_edges_list(XGTopology* topology, const XGMergeTree* mt, unsigned int cost_metric_type, XGList* list, rb_red_blk_tree* rb_tree, unsigned int* total_removed_count)
{
    float        new_cost;
    XGListLink*  iterator;

    /* function pointer for the correct edge cost metric */
    float (*cost_edge)(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index) = NULL;
    
    //CL_FUNCENTRY();

#if 0
    xg_list_print(list);
    printf("\n");
#endif

    /* pick metric */
    cost_edge = pick_metric(cost_metric_type);
    if (!cost_edge)
    {
	/* Batch 5: unknown metric type now yields NULL (used to exit);
	 * refuse the costing pass loudly */
	CL_ERROR("unknown cost metric type %u - costing skipped\n", cost_metric_type);
	return;
    }
    
    for (iterator = list->first ; iterator ; iterator=iterator->next)
    {
	/* if edge is not collapsed */
	if (!topology->half_edges[iterator->item].collapsed)
        {
	    /* calc cost */
	    new_cost = cost_edge(topology, mt, iterator->item);
	    
	    /* check to see if new cost is much different */
	    if (!flt_equals(new_cost, topology->half_edges[iterator->item].cost))
	    {
		
#if 0
		printf("edge %u cost updated, old = %f, new = %f\n",
		       iterator->item,
		       topology->half_edges[iterator->item].cost,
		       new_cost);
#endif
		
		/* remove old cost from rb tree */
		if (topology->half_edges[iterator->item].rb_tree_ptr)
		{
		    rbTreeDelete(rb_tree, topology->half_edges[iterator->item].rb_tree_ptr);
		    topology->half_edges[iterator->item].rb_tree_ptr = 0;
		}
		else
		{
		    //printf("edge %u uncollapsed but already removed from rbtree, adding to rbtree with new cost\n", iterator->item);
		    *total_removed_count = *total_removed_count - 1;
		}
		
		/* update the cost */
		topology->half_edges[iterator->item].cost = new_cost;
		
		/* add new cost back to rb tree*/
		topology->half_edges[iterator->item].rb_tree_ptr = rbTreeInsert(rb_tree,
										(void *) &topology->half_edges[iterator->item].cost,
										(void *) &topology->half_edges[iterator->item]);		
	    }
	}
    }
    
    //CL_FUNCEXIT();
}

/*!
  \todo Add stuff to check how many edge in the region already had the
  correct cost. ie. how many didnt need to be updated.

  \warning DEBUG!
*/
void xg_topology_cost_edges_list_debug(XGTopology* topology, const XGMergeTree* mt, unsigned int cost_metric_type, XGList* list, rb_red_blk_tree* rb_tree)
{
    float        new_cost;
    unsigned int i;

    /* function pointer for the correct edge cost metric */
    float (*cost_edge)(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index) = NULL;
    
    CL_FUNCENTRY();

    /* pick metric */
    cost_edge = pick_metric(cost_metric_type);
    if (!cost_edge)
    {
	/* Batch 5: unknown metric type now yields NULL (used to exit);
	 * refuse the costing pass loudly */
	CL_ERROR("unknown cost metric type %u - costing skipped\n", cost_metric_type);
	return;
    }

    for ( i = 0 ; i < topology->num_half_edges ; i++)
    {
	/* if edge is not collapsed */
	if (!topology->half_edges[i].collapsed)
        {
	    /* calc cost */
	    new_cost = cost_edge(topology, mt, i);
	
	    /* check to see if new cost is much different */
	    if (!flt_equals(new_cost, topology->half_edges[i].cost))
	    {

#if 1
		/* if edge is from region, thats ok, we should be updating it */
		if (!xg_list_contains(list, i))
		{
		    printf("edge %u is not in the list, but needs updating anyway\n", i);
		    //xg_half_edge_print(&topology->half_edges[i]);
		    //xg_half_edge_print(&topology->half_edges[topology->half_edges[i].opposite]);
		    //printf("\n");
		    return;   /* Batch 5: report, do not abort the host */
		}
#endif
	
#if 0
		printf("edge %u cost updated, old = %f, new = %f\n",
		       i,
		       topology->half_edges[i].cost,
		       new_cost);
#endif

		/* remove old cost from rb tree */
		if (topology->half_edges[i].rb_tree_ptr)
		{
		    rbTreeDelete(rb_tree, topology->half_edges[i].rb_tree_ptr);
		    topology->half_edges[i].rb_tree_ptr = 0;
		}
		
		/* update the cost */
		topology->half_edges[i].cost = new_cost;
		
		/* add new cost back to rb tree*/
		topology->half_edges[i].rb_tree_ptr = rbTreeInsert(rb_tree,
								   (void *) &topology->half_edges[i].cost,
								   (void *) &topology->half_edges[i]);		
	    }
	}
    }
    
    CL_FUNCEXIT();
}



void xg_topology_cost_edges_stats(const XGTopology* topology, const XGMergeTree* mt, unsigned int cost_metric_type)
{
    unsigned int i;
    
    float        edge_cost_sum = 0.0f;    /* sum of the cost of all edges (used for average) */
    unsigned int edge_count    = 0;       /* count of edges               (used for average) */

    float        edge_cost_min = FLT_MAX;
    float        edge_cost_max = 0.0f;

    float        new_cost;

    unsigned int count_max_cost_edges = 0;

    /* function pointer for the correct edge cost metric */
    float (*cost_edge)(const XGTopology* topology, const XGMergeTree* mt, unsigned int edge_index) = NULL;
    
    CL_FUNCENTRY();

    /* pick metric */
    cost_edge = pick_metric(cost_metric_type);
    if (!cost_edge)
    {
	/* Batch 5: unknown metric type now yields NULL (used to exit);
	 * refuse the costing pass loudly */
	CL_ERROR("unknown cost metric type %u - costing skipped\n", cost_metric_type);
	return;
    }

    /*
      calculate the cost of every uncollapsed edge in the topology
    */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	/* if edge is not collapsed */
	if (!topology->half_edges[i].collapsed)
        {
	    /* calc cost */
	    new_cost = cost_edge(topology, mt, i);
	    
	    //printf("%u(%f) ", i, new_cost);
	    
	    /* add edge cost to sum */
	    edge_cost_sum += new_cost;
	    edge_count++;
	    
	    /* new min cost? */
	    if (new_cost < edge_cost_min)
	    {
		edge_cost_min = new_cost;
	    }

	    /* new max cost? */
	    if (new_cost > edge_cost_max)
	    {
		edge_cost_max = new_cost;
	    }

	    /* max cost edge? */
	    if (flt_equals(new_cost, XG_MAX_EDGE_COST))
	    {
		count_max_cost_edges++;
	    }

	    if (!flt_equals(new_cost, topology->half_edges[i].cost))
	    {
		printf("edge %u costs differ (stored cost = %f, calc'ed cost = %f)\n",
		       i,
		       topology->half_edges[i].cost,
		       new_cost);
		
		if (!flt_equals(topology->half_edges[i].cost, XG_MAX_EDGE_COST))
		{
		    return;   /* Batch 5: report, do not abort the host */
		}
	    }
	}
    }
    
    printf("\nedge_cost_sum = %f\nedge_count = %u\naverage_cost = %f\nmin_cost = %f\nmax_cost = %f\ncount_max_cost_edges = %u\n",
	   edge_cost_sum,
	   edge_count,
	   edge_cost_sum / (float) edge_count,
	   edge_cost_min,
	   edge_cost_max,
	   count_max_cost_edges);

    CL_FUNCEXIT();
}
