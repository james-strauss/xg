/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 523 $
  $Date: 2009-09-27 17:11:06 +0800 (Sun, 27 Sep 2009) $

  Purpose : Functions for building a XGMergeTree from an arbitrary CLmodel.
*/

#include <xg.h>

/*!
  \brief Adds the bounding_sphere for two children together to produce a
  bounding_sphere for the parent.

  \param child0 The first child.

  \param child1 The second child.

  \param parent The parent node in which the bounding cone will be placed.
*/
static void add_node_spheres(XGNode* parent, const XGNode* child0, const XGNode* child1)
{
    cluSphereAddSphere(&parent->vertex_bound, &child0->vertex_bound, &child1->vertex_bound);
    cluSphereAddSphere(&parent->triangle_bound, &child0->triangle_bound, &child1->triangle_bound);

    if (parent->vertex_bound.radius <= 0.0f)
    {
	CL_ERROR("node vertex_bound.radius is %f\n",
		 parent->vertex_bound.radius);
    }
    
    if (parent->triangle_bound.radius <= 0.0f)
    {
	CL_ERROR("node triangle_bounds.radius is %f\n",
		 parent->triangle_bound.radius);
    }
}

/*!
  \brief Adds the normal_cones for two children together to produce a
  bounding normal_cone for the parent.

  \param child0 The first child.

  \param child1 The second child.

  \param parent The parent node in which the bounding cone will be placed.
*/
static void add_node_cones(XGNode* parent, const XGNode* child0, const XGNode* child1)
{
    cluConeAddCone(&parent->normal_cone, &child0->normal_cone, &child1->normal_cone);
}

/*!
  \brief Sets up a leaf node in the merge_tree. Used when generating a
  merge_tree from a topology.

  \param leaf_node The leaf node to create.

  \param vertex_index The vertex in the topology that this leaf node represents.

  \param topology The topology from which the vertex comes.
*/
static void make_leaf_node(XGNode* leaf_node, unsigned int vertex_index, const XGTopology* topology)
{
    leaf_node->type = XG_NODE_TYPE_LEAF;

    leaf_node->depth = 0;
    leaf_node->descendants = 1;
    clCopyVertex(&leaf_node->centroid, &topology->mesh->vertices[vertex_index]);

    leaf_node->vertex_index = vertex_index;
    
    /*
      dont yet know the :
      - parent index
      - siblings
      - children
      - span_link_left and span_link_right
    */

    /* set normal of this leaf to be the same as the vertex normal */
    clCopyNormal(&leaf_node->normal, &topology->mesh->normals[vertex_index]);

    /* initialise normal cone */
    clCopyVertex(&leaf_node->normal_cone.origin, &topology->mesh->vertices[vertex_index]);
    clCopyNormal(&leaf_node->normal_cone.direction, &topology->mesh->normals[vertex_index]);
    leaf_node->normal_cone.half_angle = 0.0f;

    /* initialise vertex bound, remains initialised for leaf nodes */
    clCopyVertex(&leaf_node->vertex_bound.origin, &topology->mesh->vertices[vertex_index]);
    leaf_node->vertex_bound.radius = 0.0f;
    
    /* initialise triangle bound */
    clCopyVertex(&leaf_node->triangle_bound.origin, &topology->mesh->vertices[vertex_index]);
    leaf_node->triangle_bound.radius = 0.0f;
    
    /* all collapse information is not yet known for leaf nodes */
}

/*
  \brief Calculate the triangle_bounds for all leaf nodes in the given merge tree

  \param merge_tree The merge tree containing the leaf nodes.

  \param topology The geometry from which to calculate the triangle bounds.
*/
static void make_all_leaf_node_triangle_bounds(XGMergeTree* merge_tree, XGTopology* topology)
{
    unsigned int v0_index;
    unsigned int v1_index;
    
    CLvertex* v0;
    CLvertex* v1;
    
    CLUsphere* bound0;
    CLUsphere* bound1;
    
    float length;
    
    unsigned int i;

    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	v0_index = topology->half_edges[i].end_vertex;
	v1_index = topology->half_edges[topology->half_edges[i].opposite].end_vertex;
	
	v0 = topology->mesh->vertices + v0_index;
	v1 = topology->mesh->vertices + v1_index;
	
	bound0 = &merge_tree->nodes[merge_tree->vertex_nodes[v0_index]].triangle_bound;
	bound1 = &merge_tree->nodes[merge_tree->vertex_nodes[v1_index]].triangle_bound;
	
	length = cluVertexDistance(v0, v1);
	
	bound0->radius = CL_MAX(bound0->radius, length);
	bound1->radius = CL_MAX(bound1->radius, length);
    }
}

/*!
  \todo Move to CLU?
*/
CLvertex* cluVertexScale(CLvertex* v, float weight)
{
    v->x *= weight;
    v->y *= weight;
    v->z *= weight;

    return v;
}

/*!
  \todo Move to CLU?
*/
CLvertex* cluVertexAverage(CLvertex* vf, CLvertex* v0, CLvertex* v1, float v0_weight, float v1_weight)
{
    CLvertex     v0_weighted;
    CLvertex     v1_weighted;

    /*
      printf("--\n");
      clPrintVertex(vf);
      printf("v0 ");clPrintVertex(v0);
      printf("v1 ");clPrintVertex(v1);
      printf("v0_weight = %f\n", v0_weight);
      printf("v1_weight = %f\n", v1_weight);
    */

    /* initialise the result vertex */
    clDefaultVertex(vf);

    /* weight the two vertices */
    cluVertexScale(clCopyVertex(&v0_weighted, v0), v0_weight);
    cluVertexScale(clCopyVertex(&v1_weighted, v1), v1_weight);
    
    /*
      printf("v0_w ");clPrintVertex(&v0_weighted);
      printf("v1_w ");clPrintVertex(&v1_weighted);
    */
    
    /* add the weighted vertices */
    clCopyVertex(vf, &v0_weighted);
    cluVertexAdd(vf, (CLnormal*) &v1_weighted);

    /* and divide by the total weight */
    cluVertexScale(vf, 1/(v0_weight + v1_weight));

    /*
      printf("result "); clPrintVertex(vf);
    */

    /* checks */
    /*
    if (!( ((v0->x >= vf->x) && (vf->x >= v1->x)) || ((v1->x >= vf->x) && (vf->x >= v0->x)) ));
    {
	printf("v0->x = %f, vf->x = %f, v1->x = %f\n", v0->x, vf->x, v1->x);
	(void)0;
    }
    
    if (!( ((v0->y >= vf->y) && (vf->y >= v1->y)) || ((v1->y >= vf->y) && (vf->y >= v0->y)) ));
    {
	printf("v0->y = %f, vf->y = %f, v1->y = %f\n", v0->y, vf->y, v1->y);
    }
    
    if (!( ((v0->z >= vf->z) && (vf->z >= v1->z)) || ((v1->z >= vf->z) && (vf->z >= v0->z)) ));
    {
	printf("v0->z = %f, vf->z = %f, v1->z = %f\n", v0->z, vf->z, v1->z);
    }
    */

    return vf;
}

/*!
  \brief Sets up a node with values supplied by xg_merge_tree_build()

  \param mt The merge_tree in which to place the new internal node.

  \param node_index The index of the node to create.

  \param topology 

  \param result The index of the edge that was collapsed to create this node.

  \note The bounding sphere for an internal node is NOT the minimal bounding
  sphere for all sub vertices. It is simply the bounding sphere for the two
  child nodes.
*/
static void make_internal_node(const XGMergeTree* mt,
			       unsigned int node_index,
			       const XGTopology* topology,
			       unsigned int result)
{
    XGNode*      node;             /* a temp pointer to the newly created node */
    unsigned int result_opposite;  /* the index of the edge opposite to the result edge */
    unsigned int result_start;     /* the index of the vertex at the start of the result edge */
    unsigned int result_end;       /* the index of the vertex at the end of the result edge */
    unsigned int start_ancestor;   /* the highest ancestor node of the result_start vertex */
    unsigned int end_ancestor;     /* the highest ancestor node of the result_end vertex */
    XGNode*      child0;           /* a pointer to one of the new node's child nodes */
    XGNode*      child1;           /*              the new node's other child node */

    /* find the correct values for local variables */
    node = &mt->nodes[node_index];
    result_opposite = topology->half_edges[result].opposite;
    result_start = topology->half_edges[result_opposite].end_vertex;
    result_end = topology->half_edges[result].end_vertex;
    start_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[result_start]);
    end_ancestor = xg_merge_tree_node_get_highest_ancestor(mt, mt->vertex_nodes[result_end]);
    child0 = &mt->nodes[start_ancestor];
    child1 = &mt->nodes[end_ancestor];

    /*
      set new internal node
      - type
      - depth
      - descendents
    */
    node->type = XG_NODE_TYPE_INTERNAL;
    node->depth = CL_MAX(child0->depth, child1->depth) + 1;
    node->descendants = child0->descendants + child1->descendants + 1;

    /*
      set new internal node
      - centroid
    */
    cluVertexAverage(&node->centroid,
		     &child0->centroid,
		     &child1->centroid,
		     child0->descendants,
		     child1->descendants);
    
    /*
      set new internal node
      - vertex_index
      - parent_index
    */    
    node->vertex_index = result_end;
    node->parent_index = (unsigned int)-1;
    
    /*
      set new internal node
      - siblings
    */
    node->sibling = (unsigned int) -1;
    
    /*
      set new internal node
      - children
    */
    node->children[0] = start_ancestor;
    node->children[1] = end_ancestor;
    
    /*
      set new internal node
      - normal
      - normal_cone
      - vertex_bound & triangle_bound
    */
    add_node_cones(node, child0, child1);
    add_node_spheres(node, child0, child1);

    /*
      set new internal node
      - collapsed_edge_index
      - collapsed_vertex_index
    */
    node->collapsed_edge_index = result;
    node->collapsed_vertex_index = result_start;
    
    /*
      set new internal node
      - collapsed_polygon_indices
    */
    if (!topology->half_edges[result].boundary)
    {
	node->collapsed_polygon_indices[0] = topology->half_edges[result].left_face;
    }
    if (!topology->half_edges[result_opposite].boundary)
    {
	node->collapsed_polygon_indices[1] = topology->half_edges[result_opposite].left_face;
    }
    
    /* update sibling indices of children */
    child0->sibling =  end_ancestor;
    child1->sibling = start_ancestor;
    
    /* update parent indices of children */
    child0->parent_index = node_index;
    child1->parent_index = node_index; 
    
}

/*!
  \brief Traverses the topology to find the region of influence around edge
  and removes these edges from the rbtree. Internal function used by
  xg_merge_tree_build()
  
  \param rb_tree The red-black tree from which to remove the edges.
  
  \param topology The topology in which to find the region of edges to be removed.
  
  \param edge The edge at the center of the region to find.
  
  \return The number of edges removed from the rb-tree.
*/
static unsigned int rbtree_remove_region(rb_red_blk_tree* rb_tree, const XGTopology* topology, unsigned int edge)
{
    XGList*       invalid_edges;            /* list of edges within the current edges region-of-influence */
    XGListLink*       iterator;                 /* an iterator for use with the invalid edge list */
    unsigned int region_removed_count = 0; /* how many edges from a given region were actually removed */
    
    /* determine the region of influence of this edge and remove duplicates from the list */
    invalid_edges = xg_topology_edge_region(topology, edge);
    if (!invalid_edges)
    {
	/* Batch 5: region NULL-report; nothing to remove for this edge */
	CL_ERROR("rbtree_remove_region: region walk failed for edge %u\n", edge);
	return 0;
    }

    XG_DEBUGPRINT("edge %u region of influence contains %u edges\n",
		  edge,
		  invalid_edges->length);
    
    /* remove all edges in the region of influence */
    for (iterator = invalid_edges->first ; iterator ; iterator = iterator->next)
    {
	/* if rb_tree_ptr is null, we have already removed it, if not, we remove and set to null */
	if (topology->half_edges[iterator->item].rb_tree_ptr)
	{
	    rbTreeDelete(rb_tree, topology->half_edges[iterator->item].rb_tree_ptr);
	    topology->half_edges[iterator->item].rb_tree_ptr = 0;
	    region_removed_count++;
	}
    }
    
    XG_DEBUGPRINT("removed %u of %u edges in region of influence, rest already removed\n",
		  region_removed_count,
		  invalid_edges->length);
    
    xg_list_delete(invalid_edges);
    
    return region_removed_count;
}

#if 0
/*! 
  \brief

  \param topology The topology in which the half_edge exists

  \param edge_index The index of the edge for whose start_vertex we are calculating a normal

  \param normal A pointer in which to store the calculated normal.

  \returns A pointer to the newly calculated normal.

  \note Internal function used by xg_merge_tree_build()

  \todo Brief description.
*/
static CLnormal* build_calculate_vertex_normal(XGTopology* topology, unsigned int edge_index, CLnormal* normal)
{
    unsigned int start_vertex_index;

    CLnormal*    polynorms;
    unsigned int normal_index;

    XGList*      adjacent_vertices; /* list of the vertices that are adjacent to the start of the result edge */
    XGListLink*  iterator;          /* iterates over adjacent_vertices */

    /* setup */
    start_vertex_index = topology->half_edges[topology->half_edges[edge_index].opposite].end_vertex;

    /* here we get every vertex surrounding the start vertex */
    adjacent_vertices = xg_topology_edge_get_adjacent_vertices_start_vertex(topology, edge_index);
    
    /* for every edge, we use it and the next edge in the list to generate a polygon normal and store */
    polynorms = (CLnormal*) CL_MALLOC (adjacent_vertices->length * sizeof(CLnormal));
    if (!polynorms)
    {
	CL_ERROR("build_calculate_vertex_normal() : ERROR : out of memory\n");
	return NULL;
    }
    
    normal_index = 0;
    for (iterator = adjacent_vertices->first ; iterator->next ; iterator = iterator->next)
    {
	cluSetNormalTriangle(&polynorms[normal_index],
			     &topology->mesh->vertices[iterator->item],
			     &topology->mesh->vertices[start_vertex_index],
			     &topology->mesh->vertices[iterator->next->item]);
	
	normal_index++;
    }
    
    /* calc the last one */
    cluSetNormalTriangle(&polynorms[normal_index],
			 &topology->mesh->vertices[iterator->item],
			 &topology->mesh->vertices[start_vertex_index],
			 &topology->mesh->vertices[adjacent_vertices->first->item]);
    
    /* add all the polynormals and normalise the sum */
    for (normal_index = 0 ; normal_index < adjacent_vertices->length ; normal_index++)
    {
	cluNormalAdd(normal, &polynorms[normal_index]);
    }
    cluNormalNormalise(normal);
    
    /* cleanup */
    xg_list_delete(adjacent_vertices);
    free(polynorms);

    return normal;
}
#endif

/*!
  Creates intra-generations links in the merge tree to join nodes of the
  same generation together.

  \note Internal function used by xg_merge_tree_build()

  \todo Better comments.
*/
static void build_intralink(XGMergeTree* mt)
{
    XGListLink* root_iterator;  /* iterator for use over the superroot children */
    XGList*     traversal;      /* */
    bool        end_of_tree;    /* */

    /* */
    for (root_iterator = mt->superroot_children->first ; root_iterator ; root_iterator = root_iterator->next)
    {
	unsigned int i;

	end_of_tree = false;
	i = 0;

	while (!end_of_tree)
	{
	    i++;
	    traversal = xg_list_default(xg_list_new());
	    xg_merge_tree_generation_n_children(mt, root_iterator->item, i, traversal); 
	    
	    if (traversal->length)
	    {
		XGListLink* traversal_iterator;
		XGNode*     current_node;  /* the node from traversal_iterator */
	
		for (traversal_iterator = traversal->first ; traversal_iterator ; traversal_iterator = traversal_iterator->next)
		{
		    /* debug */
		    if (traversal_iterator->item > mt->num_nodes)
		    {
			CL_ERROR("current_node (%u) too large (num_nodes = %u)\n",
				 traversal_iterator->item,
				 mt->num_nodes);
			return;   /* Batch 5: report, do not abort the host */
		    }
		    /* end - debug */

		    /* get the currently traversed node */
		    current_node = &mt->nodes[traversal_iterator->item];
		    
		    /* if at first */
		    if (traversal_iterator == traversal->first)
		    {
			current_node->span_link_right = traversal_iterator->next->item;
			continue;
		    }
		    
		    /* if at end */
		    if (!traversal_iterator->next)
		    {
			current_node->span_link_left = traversal_iterator->prev->item;
			continue;
		    }
		    
		    /* if at middle */
		    current_node->span_link_left = traversal_iterator->prev->item;
		    current_node->span_link_right = traversal_iterator->next->item;
		}
	    }
	    else
	    {
		end_of_tree = true;
	    }
	    
	    xg_list_delete(traversal);
	}
    }
    
    for (root_iterator = mt->superroot_children->first ; root_iterator ; root_iterator = root_iterator->next)
    {
	XGNode* current_node;  /* the node from root_iterator */
	
	/* get the currently traversed node */
	current_node = &mt->nodes[root_iterator->item];

	/* if at start */
	if (!root_iterator->prev)
	{
	    current_node->span_link_right = root_iterator->next->item;
	    continue;
	}
	
	/* if at end */
	if (!root_iterator->next)
	{
	    current_node->span_link_left = root_iterator->prev->item;
	    continue;
	}
	
	/* if at middle */
	current_node->span_link_left = root_iterator->prev->item;
	current_node->span_link_right = root_iterator->next->item;
    }
}

/*!
  \brief Given an XGTopology, this function generates the normals for all
  primitives in the mesh. The normals are stored in the normals_array.
  
  \param topology The topology from which to normals.

  \returns The array of normals.

  \note Internal function used by build_make_leaf_normal_cones().
*/
static CLnormal** calculate_normals(const XGTopology* topology)
{
    CLprimitiveset* primitiveset;      /* fast pointer to the primitive set for the input topology */
    unsigned int    num_primitives;    /* the number of primitives in the primitiveset */
    unsigned int    current_primitive; /* the index of the primitive we are looking at */
    
    CLnormal*       e1;		       /* an edge vector of the current triangle */
    CLnormal*       e2;		       /* other edge vector of the current triangle */
    CLvertex*       v1;                /* pointers to the three vertices of the current triangle */
    CLvertex*       v2;
    CLvertex*       v3;
    
    CLnormal**      normals_array;

    /* check that the XGTopology received was not null */
    if (!topology)
    {
        CL_ERROR("received a null topology argument\n");
        return NULL;   /* Batch 5: report, do not abort the host */
    }
    
    /* setup */
    primitiveset = topology->mesh->primitivesets[0];
    num_primitives = (unsigned int) primitiveset->num_indices / 3;
    
    /* create the array of centroids and the array of normals, one for each primitive */
    normals_array = (CLnormal**) CL_MALLOC (num_primitives * sizeof(CLnormal*));
    if (!normals_array)
    {
	CL_ERROR("calculate_normals() : ERROR : out of memory\n");
	return NULL;
    }

    /* create edge vectors */
    e1 = clNewNormal();
    e2 = clNewNormal();

    /* iterate through each primitive (triangle) in the topology */
    for (current_primitive = 0; current_primitive < num_primitives; current_primitive++ )
    {
	/* get pointers to the 3 verts of the current_primitive */
        v1 = &topology->mesh->vertices[ primitiveset->indices[current_primitive * 3    ] ];
        v2 = &topology->mesh->vertices[ primitiveset->indices[current_primitive * 3 + 1] ];
        v3 = &topology->mesh->vertices[ primitiveset->indices[current_primitive * 3 + 2] ];

	/* calulate primitive normal using cross product of two edges */
        /* edge (v1, v2) */
        cluSetNormal(e1,
                v2->x - v1->x,
                v2->y - v1->y,
                v2->z - v1->z );
        /* edge (v1, v3) */
        cluSetNormal(e2,
                v3->x - v1->x,
                v3->y - v1->y,
                v3->z - v1->z );
	
        /*
	  calculate the normal from the cross product: e2 x e1
	  note that the order is important; using e1 x e2 would
	  cause the normal to be facing the wrong way.
	*/
        normals_array[current_primitive] = clDefaultNormal(clNewNormal());
        cluNormalCrossProduct(normals_array[current_primitive], e1, e2);
	
        /* normalise the normal (just in case) */
        cluNormalNormalise(normals_array[current_primitive]);
    }
    
    clDeleteNormal(e1);
    clDeleteNormal(e2);

    return normals_array;
}


/*!
  \brief Given a merge_tree that contains the initialised leaf nodes, and a
  topology, this functions sets the normal cones of the leaf nodes.  The
  normal cone of each node is set to be the smallest cone that bounds the
  neighbouring facets (triangles).

  \param merge_tree The XGMergeTree for which normal cones will be produced.

  \param topology Geometry information about the nodes in the XGMergeTree.

  \todo Should take XGModel as input parameter? Could reduce to one input.

  \note Internal function used by xg_merge_tree_build().
*/
static void make_all_leaf_node_normal_cones(XGMergeTree* merge_tree, const XGTopology* topology)
{
    CLprimitiveset* primitiveset;                /* fast pointer to the
						    primitive set for the
						    input topology */

    unsigned int    num_primitives;
    unsigned int    current_primitive;           /* loop variable, index of current triangle */
    unsigned int    i;                           /* loop variable */ 

    /* the three nodes representing the verts of the current primitive */
    XGNode*         node0;
    XGNode*         node1;
    XGNode*         node2;

    /* indices of the three nodes */
    unsigned int    node0_index;
    unsigned int    node1_index;
    unsigned int    node2_index;

    CLnormal**      primitive_normals_array;     /* stores a normal for each
						    primitive in the topology
						    as generated by
						    calculate_normals() */

    CLUcone*        tri_normal_cone;             /* temporary storage for the
						    current primitive's normal
						    cone */
    
    CLUcone*        new_cone;                    /* temporary cone used to
						    avoid problems when
						    copying cones */
    
    
    bool*           node_visited;                /* record of whether each
						    node in the merge_tree has
						    already been visited */
    
    /* check merge tree argument */
    if (!merge_tree)
    {
        CL_ERROR("merge tree argument received was null\n");
        return;   /* Batch 5: report, do not abort the host */
    }

    /* check topology argument */
    if (!topology)
    {
        CL_ERROR("topology argument received was null\n");
        return;   /* Batch 5: report, do not abort the host */
    }

    /* setup */
    primitiveset = topology->mesh->primitivesets[0];
    num_primitives = (unsigned int) primitiveset->num_indices / 3;

    /* create normals_array */
    primitive_normals_array = calculate_normals(topology);
    if (!primitive_normals_array)
    {
	/* Batch D2: cones cannot be built without the normals - skip (reported) */
	return;
    }
    
    /* initialise the node_visited array */
    node_visited = (bool*) CL_MALLOC(merge_tree->num_nodes * sizeof(bool));
    if (!node_visited)
    {
	CL_ERROR("make_all_leaf_node_normal_cones() : ERROR : out of memory\n");
	return;
    }
    
    /*
      iterate through each node in the merge tree, setting it to unvisited
    */
    for (i = 0; i < merge_tree->num_nodes; i++)
    {
        node_visited[i] = false;
    }

    /* create a temporary normal cone */
    tri_normal_cone = cluDefaultCone(cluNewCone());
    new_cone = cluDefaultCone(cluNewCone());

    /*
      iterate over primitives, modify leaf node normal cone to include
      triangle normal
    */
    for (current_primitive = 0 ; current_primitive < num_primitives ; current_primitive++)
    {
        /*
	  get the index's of the 3 nodes that represent the vertices adjacent
	  to the current triangle
	*/
        node0_index = merge_tree->vertex_nodes[ primitiveset->indices[current_primitive * 3    ] ];
        node1_index = merge_tree->vertex_nodes[ primitiveset->indices[current_primitive * 3 + 1] ];
        node2_index = merge_tree->vertex_nodes[ primitiveset->indices[current_primitive * 3 + 2] ];
	
        /*
	  get pointers to the nodes representing the vertices in the current
	  triangle
	*/
        node0 = &merge_tree->nodes[ node0_index ];
        node1 = &merge_tree->nodes[ node1_index ];
        node2 = &merge_tree->nodes[ node2_index ];

        /*
	  set temporary normal cone's direction to be the triangle's normal
	  direction
	*/
        clCopyNormal(&tri_normal_cone->direction, primitive_normals_array[current_primitive]);

        /*
	  now we update the three node's normal cones

	  if the node hasn't yet been visited, we copy the temporary cone over
	  it. if it has already been visited, then we add the temporary cone
	  to it.
	*/
	
        /* update the normal cone of node 0 */
        if (node_visited[node0_index] == true)
        {
            /*
	      already visited this node; add the current triangle's cone to
	      the node's existing cone
	    */
            cluConeAddCone(new_cone, &node0->normal_cone, tri_normal_cone);
            cluCopyCone(&node0->normal_cone, new_cone);
        }
        else
        {
            /* node has not yet been visited;  set its normal cone direction and origin */
            cluCopyCone(&node0->normal_cone, tri_normal_cone);
            clCopyVertex(&node0->normal_cone.origin, &topology->mesh->vertices[node0->vertex_index]);
            /* mark it as visited */
            node_visited[node0_index] = true;
        }

        /* update the normal cone of node 1 */
        if (node_visited[node1_index] == true)
        {
            /*
	      already visited this node; add the current triangle's cone to
	      the node's existing cone
	    */
            cluConeAddCone(new_cone, &node1->normal_cone, tri_normal_cone);
            cluCopyCone(&node1->normal_cone, new_cone);
        }
        else
        {
            /* node has not yet been visited;  set its normal cone direction and origin */
            cluCopyCone(&node1->normal_cone, tri_normal_cone);
            clCopyVertex(&node1->normal_cone.origin, &topology->mesh->vertices[node1->vertex_index]);
            /* mark it as visited */
            node_visited[node1_index] = true;
        }

        /* update the normal cone of node 2 */
        if (node_visited[node2_index] == true)
        {
            /*
	      already visited this node; add the current triangle's cone to
	      the node's existing cone
	    */
            cluConeAddCone(new_cone, &node2->normal_cone, tri_normal_cone);
            cluCopyCone(&node2->normal_cone, new_cone);
        }
        else
        {
            /* node has not yet been visited;  set its normal cone direction and origin */
            cluCopyCone(&node2->normal_cone, tri_normal_cone);
            clCopyVertex(&node2->normal_cone.origin, &topology->mesh->vertices[node2->vertex_index]);
            /* mark it as visited */
            node_visited[node2_index] = true;
        }

    }

    /* clean up */
    cluDeleteCone(tri_normal_cone);
    cluDeleteCone(new_cone);
    free(node_visited);
    for (i = 0 ; i < topology->mesh->primitivesets[0]->num_indices / 3 ; i++)
    {
	clDeleteNormal(primitive_normals_array[i]);
    }
    free(primitive_normals_array);
}

/*!
  Loops through all nodes in the Merge Tree. Each node that has no
  parent is set to be a root node.
  
  INTERNAL nodes become ROOT nodes.
  LEAF nodes become LEAFROOT nodes.
  
  Then it removes the unused elements at the end of the nodes array.

  \note Internal function used by xg_merge_tree_build()

  \todo Better comments.
*/
static void set_roots(XGMergeTree* mt)
{
    unsigned int i;
    XGNode*      current_node;   /* a pointer to the node indexed by i */
    unsigned int root_count = 0; /* count for the number of roots */

    /*
      Find the first unused node. It will be the SUPERROOT.
    */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	if (mt->nodes[i].type == XG_NODE_TYPE_UNKNOWN)
	{
	    printf("superroot is node %u of %u\n", i, mt->num_nodes);
	    mt->nodes[i].type = XG_NODE_TYPE_SUPERROOT;
	    break;
	}
    }

    /*
      check all nodes
      if node has no parent then it is a root
       - add to superroot->children
    */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	current_node = &mt->nodes[i];
		
	if (current_node->parent_index == (unsigned int) -1)
	{
	    switch (current_node->type)
	    {
	    case XG_NODE_TYPE_SUPERROOT:
		/* the superroot should have no parent */
		continue;
		
	    case XG_NODE_TYPE_UNKNOWN:
		/* cant do anything with the unknown nodes, we'll get rid of them below */
		//printf("found an unknown node\n");
		continue;

	    case XG_NODE_TYPE_INTERNAL:
		current_node->type = XG_NODE_TYPE_ROOT;
		xg_list_add_item_end(mt->superroot_children, i);
		root_count++;
		XG_DEBUGPRINT("node %u is a ROOT\n", i);
		break;
		
	    case XG_NODE_TYPE_LEAF:
		current_node->type = XG_NODE_TYPE_LEAFROOT;
		xg_list_add_item_end(mt->superroot_children, i);
		root_count++;
		XG_DEBUGPRINT("node %u is a LEAFROOT\n", i);
		break;
		
	    default:
		CL_ERROR("node %u has no parent but is type %s\n", i, xg_define_translate(current_node->type));
		return;   /* Batch 5: report, do not abort the host */
	    }
	}
    }
    
    /* 
       Remove the nodes with type XG_NODE_TYPE_UNKNOWN

       these will occur at the end of the nodes array if the build was unable
       to build all the way to three roots if there are x roots, then x-3
       elements are unknown
    */
    printf("merge_tree has %u roots, so removing %u empty elements in the nodes array\n",
	   root_count,
	   root_count - 2);

    //printf("mt->num_nodes = %u\n", mt->num_nodes);
    mt->num_nodes = mt->num_nodes - (mt->superroot_children->length - 2);
    //printf("mt->num_nodes = %u\n", mt->num_nodes);

    if (mt->superroot_children->length != 2)
    {
        //printf("before realloc, nodes %p:\n", (void*) mt->nodes);
	mt->nodes = (XGNode*) realloc (mt->nodes, mt->num_nodes * sizeof(XGNode));
	//printf("after  realloc, nodes %p:\n", (void*) mt->nodes);

	if (!mt->nodes)
	{
	    CL_ERROR("realloc() failed\n");
	    return;   /* Batch 5: report, do not abort the host */
	}
    }

    /* set the superroot pointer */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
        if (mt->nodes[i].type == XG_NODE_TYPE_SUPERROOT)
	{
	    mt->superroot = &mt->nodes[i];
	    printf( "mt->superroot set to node %u (%p)\n",
		    i,
		    (void*) mt->superroot );
	}
    }
}

/*!
  \brief Creates a new node that has all the roots of the given XGMergeTree as
  its children.

  \param mt A pointer to the XGMergeTree for which to make a superroot.

  \note The superroot created has a list (children) of the ROOTs in the Merge
  Tree. However, these ROOTs do not have a pointer back to the SUPERROOT.
*/
static void create_superroot(const XGMergeTree* mt)
{
    XGListLink*  iterator;
    unsigned int child_index;

    /*
      for each SUPERROOT child:

       - take note of the childrens depth and update this node's depth accordingly
      
       - add the childrens normal_cone, vertex_bound
       and triangle_bound to the SUPERROOT
    */
    for (iterator = mt->superroot_children->first ; iterator ; iterator = iterator->next)
    {
	/* debug */
	if (iterator->item > mt->num_nodes)
	{
	    CL_ERROR("element in superroot_children list is too large (%u) (mt->num_nodes = %u)",
		     iterator->item,
		     mt->num_nodes);
	    return;   /* Batch 5: report, do not abort the host */
	}
	/* end debug */

	/* get the index of this child */
	child_index = iterator->item;
	
	/* update the depth of the superroot, if necessary */
#if 0
	mt->superroot->depth = CL_MAX(mt->superroot->depth, mt->nodes[child_index].depth + 1);
#else

	/*
	printf("child_index:%u\n", child_index);
	printf("node[%u].depth:%u\n", child_index, mt->nodes[child_index].depth);
	printf("mt:%p\n", (void*) mt);
	printf("mt->superroot:%p\n", (void*) mt->superroot);
	printf("mt->superroot->depth:%u\n", mt->superroot->depth);
	*/

	if (mt->superroot->depth < mt->nodes[child_index].depth + 1)
	{
	    mt->superroot->depth = mt->nodes[child_index].depth + 1;
	}
#endif

	{
	    CLUcone   new_normal_cone;
	    CLUsphere new_triangle_bound;
	    CLUsphere new_vertex_bound;

	    /* init the new volumes */
	    cluDefaultCone(&new_normal_cone);
	    cluDefaultSphere(&new_triangle_bound);
	    cluDefaultSphere(&new_vertex_bound);

	    /* update the superroot normal cone */
	    cluConeAddCone(&new_normal_cone,
			   &mt->superroot->normal_cone,
			   &mt->nodes[child_index].normal_cone);
	    
	    /* update the superroot triangle bound */
	    cluSphereAddSphere(&new_triangle_bound,
			       &mt->superroot->triangle_bound,
			       &mt->nodes[child_index].triangle_bound);
	    
	    /* update the superroot vertex bound */
	    cluSphereAddSphere(&new_vertex_bound,
			       &mt->superroot->vertex_bound,
			       &mt->nodes[child_index].vertex_bound);

	    /* copy the new volumes over the old */
	    cluCopyCone(&mt->superroot->normal_cone, &new_normal_cone);
	    cluCopySphere(&mt->superroot->triangle_bound, &new_triangle_bound);
	    cluCopySphere(&mt->superroot->vertex_bound, &new_vertex_bound);
	    
	}
    }
}

/*!
  \brief Used my xg_merge_tree_build() to initialise a new XGMergeTree
  struct.

  \return A pointer to the newly created and initialised XGMergeTree.
*/
static XGMergeTree* build_merge_tree(unsigned int num_vertices, unsigned int num_unused_vertices, unsigned int num_half_edges)
{
    XGMergeTree* mt; /* the new XGMergeTree to be returned */
    unsigned int i;

    /*
      create a default XGMergeTree
    */
    mt = xg_merge_tree_default(xg_merge_tree_new());
    
    /*
      set the number of nodes in this merge tree
      (num_verts - unused_verts) * 2 - 1
    */
    mt->num_nodes = (num_vertices - num_unused_vertices) * 2 - 1;
    
    /*
      malloc the nodes for this merge tree
    */
    mt->nodes = (XGNode*) CL_MALLOC (mt->num_nodes * sizeof(XGNode));
    if (mt->nodes)
    {
	XG_DEBUGPRINT("Allocated space for %u nodes in merge_tree (%p - %p)\n",
		      mt->num_nodes,
		      (void*) mt->nodes,
		      (void*) &mt->nodes[mt->num_nodes - 1]);
    }
    else
    {
	CL_ERROR("Unable to allocate space for %u nodes in merge_tree\n",
		 mt->num_nodes);
	return false;
    }
    
    /*
      initialise all merge tree nodes to default
    */
    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	xg_node_default(&mt->nodes[i]);
    }
    
    /*
      init merge_tree->edge_collapsers array
       - stores the node that collapses each edge in the topology
    */
    mt->size_edge_collapsers = num_half_edges;
    mt->edge_collapsers = (unsigned int *) CL_MALLOC (mt->size_edge_collapsers * sizeof(unsigned int));
    if (!mt->edge_collapsers)
    {
	CL_ERROR("build_merge_tree() : ERROR : out of memory\n");
	free(mt->nodes);
	free(mt->edge_collapsers);
	free(mt->vertex_nodes);
	free(mt);
	return NULL;
    }
    for (i = 0 ; i < mt->size_edge_collapsers ; i++)
    {
	mt->edge_collapsers[i] = (unsigned int) -1;
    }
    
    /*
      init local vertex_nodes array
       - stores the leaf node of each original mesh vertex
    */
    mt->size_vertex_nodes = num_vertices;
    mt->vertex_nodes = (unsigned int *) CL_MALLOC (mt->size_vertex_nodes * sizeof(unsigned int));
    if (!mt->vertex_nodes)
    {
	CL_ERROR("build_merge_tree() : ERROR : out of memory\n");
	free(mt->nodes);
	free(mt->edge_collapsers);
	free(mt->vertex_nodes);
	free(mt);
	return NULL;
    }
    for (i = 0 ; i < mt->size_vertex_nodes ; i++)
    {
    	mt->vertex_nodes[i] = (unsigned int) -1;
    }
    
    return mt;
}     

/*!
  \brief Used my xg_merge_tree_build() to initialise a new rb_red_blk_tree
  struct.
  
  \param topology The topology of half_edges to add to the red-black tree

  \param mt The partially built merge tree, so far as it is currently built.

  \param cost_metric_type The type of cost metric, for example,
  XG_COST_METRIC_RANDOM or XG_COST_METRIC_CENTROID.

  \param entry_count Count of the number of edges added.

  \param good_build Status of the XGMergeTree build. True, if no problems.

  \return A pointer to the newly created and initialised rb_red_blk_tree.
*/
static rb_red_blk_tree* build_red_black_tree(XGTopology* topology, XGMergeTree* mt, unsigned int cost_metric_type, unsigned int* entry_count, bool* good_build)
{
    rb_red_blk_tree* rb_tree; /* ptr to a newly created red-black tree */
    unsigned int     i;
    
    /*
      calculate costs for XGHalfEdges
    */
    xg_topology_cost_edges(topology, mt, cost_metric_type);
    
    /*
      check the cost of each edge is positive
    */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	if (topology->half_edges[i].cost <= 0.0f)
	{
	    CL_ERROR("edge %u cost = %f\n",
		     i,
		     topology->half_edges[i].cost);
	}
    }
    
    /*
      make the red-black tree in which to store all the edge costs
    */
    rb_tree = rbTreeCreate(rbFloatCompare,
			   rbFloatDestroy,
			   rbInfoDestroy,
			   rbFloatPrint,
			   rbInfoPrint);
    
    /*
      add uncollapsed edges to rb_tree
    */
    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
	if (!topology->half_edges[i].collapsed)
	{
	    topology->half_edges[i].rb_tree_ptr = rbTreeInsert(rb_tree,
							       (void *) &topology->half_edges[i].cost,
							       (void *) &topology->half_edges[i]);
	    (*entry_count)++;
	}
    }
    
    /*
      check number of edges that were added
    */
    if (!*entry_count)
    {
	good_build = false;
	CL_PRINTF("%u edges added to merge_tree, good_build set to false\n",
		  *entry_count);
	return NULL;   /* Batch 5: report, do not abort the host */
    }
    
    return rb_tree;
}

/*!
  \brief Perform the standard tests to make sure the collapse occurred
  correctly.
*/
static void post_collapse_tests(XGTopology* topology, XGMergeTree* mt, unsigned int edge_index, unsigned int node_count)
{
    /* test to see if the collapse was problematic */
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	/*
	  test the integrity of the topology straight after we
	  collapse the result edge
	*/
	if (!xg_topology_test(topology))
	{
	    CL_ERROR("collapse (edge %u, node %u) introduced errors into topology\n",
		     edge_index,
		     node_count);
	    return;   /* Batch 5: report, do not abort the host */
	}
	
	/*
	  test to see if now that we have collapsed, splitting back to
	  the previous state is valid (should be)
	*/
	if (xg_topology_edge_test_invalid_split(topology, edge_index) != (unsigned int)-1)
	{
	    CL_ERROR("cant split back after collapsing edge %u, node %u\n",
		     edge_index,
		     node_count);
	    return;   /* Batch 5: report, do not abort the host */
	}
	
	/*
	  Test to make sure the hierarchy of the merge-tree is
	  correct
	*/
	if (!xg_merge_tree_test_hierarchy(mt))
	{
	    CL_ERROR("creating new node (edge %u, node %u) introduced mergetree hierarchy errors\n",
		     edge_index,
		     node_count);
	    return;   /* Batch 5: report, do not abort the host */
	}
    }
}

/*!
  \brief Builds a merge-tree from a half_edge topology. Already checks for
  sub-zero or zero edge cost. This function uses a red-black tree in order to
  rank the edges in a half-edge topology according to length. Then it chooses
  the shortest edge and records this collapse as a new node in the
  merge_tree. This process is repeated to build the merge-tree bottom-up.

  \param xgmodel The XGmodel that will hold the completed merge-tree. The
  half-edge topology to be collapsed should be stored in this XGmodel.

  \param clmodel The CLmodel containing the geometry from which a half-edge
  topology will be built.

  \param cost_metric_type The type of cost metric to use to generate the merge
  tree. For example, XG_COST_METRIC_RANDOM or XG_COST_METRIC_CENTROID.

  \return True, if the build completed correctly.
  
  \todo Long function, consider splitting. Function is more than 300 lines long.

  \todo Make sure printouts and behaviours are consistent for different invalid reasons.

  \todo More commenting for use of dummy parent.
*/
bool xg_merge_tree_build(XGModel* xgmodel, CLmodel* clmodel, unsigned int cost_metric_type)
{
    rb_red_blk_tree* rb_tree;                     /* rb-tree to determine the edge with the lowest collapse cost */
    
    XGTopology*      topology;                    /* ptr to xgmodel->base_topology, saves lookups */
    XGHalfEdge*      half_edges;                  /* ptr to xgmodel->base_topology->half_edges, saves lookups */
    XGMergeTree*     mt;                          /* ptr to xgmodel->merge_tree, saves lookups */
    CLmesh*          mesh;                        /* ptr to clmodel->meshes[0], saves lookups */
    
    unsigned int     node_count = 0;              /* the next node to be built */
    unsigned int     round_count = 0;             /* counts the number of rounds (the number of rb-tree) */
    unsigned int     entry_count = 0;             /* the number of edges entered into the rb-tree this round */
    unsigned int     query_count = 0;             /* the number of lowest cost queries made of rb-tree this round */
    unsigned int     total_removed_count = 0;     /* the number of edges removed from the rb-tree this round */
    unsigned int     merge_count = 0;             /* the number of vertex pairs merged this round */
    unsigned int     total_merge_count = 0;       /*                                   in total */

    unsigned int     tecc_edge_count = 0;         /* count of candidate edges that fail the TECC test */
    unsigned int     foldover_collapse_count = 0; /*                                        foldover test */
    unsigned int     tecc_collapse_count = 0;     /*                                        TECC collapse test */

    /* instrumentation */
    float*           edge_costs;
    unsigned int*    edge_passes;
    unsigned int*    edge_teccs;
    unsigned int*    edge_uncollapsed_edges;
    unsigned int     original_edge_count;
    unsigned int*    pass_tecc_edges;
    unsigned int*    pass_tecc_collapses;
    unsigned int*    pass_foldover_collapses;

    bool             good_build = true;           /* true until problem with the build, then false */
    
    unsigned int     result;                      /* the index of the edge with lowest cost */
    unsigned int     result_opposite;             /* the index of the edge opposite the result edge */

    unsigned int     i;

    CL_FUNCENTRY();

    XG_DEBUGPRINT("Found %u vertices (%u unused)\n",
		  (unsigned int) clmodel->meshes[0]->num_vertices,
		  xgmodel->coarse_topology->unused_vertices->length);
    
    /* initialise variables */
    result = (unsigned int) -1;
    result_opposite = (unsigned int) -1;

    /* initialise array for logging edge costs */
    edge_costs = (float*) malloc (clmodel->meshes[0]->num_vertices * sizeof(float));
    if (!edge_costs)
    {
	CL_ERROR("xg_merge_tree_build() : ERROR : out of memory\n");
	return false;
    }
    edge_passes = (unsigned int*) malloc (clmodel->meshes[0]->num_vertices * sizeof(unsigned int));
    edge_teccs = (unsigned int*) malloc (clmodel->meshes[0]->num_vertices * sizeof(unsigned int));
    edge_uncollapsed_edges = (unsigned int*) malloc (clmodel->meshes[0]->num_vertices * sizeof(unsigned int));
    if (!edge_costs || !edge_passes || !edge_teccs || !edge_uncollapsed_edges)
    {
	CL_ERROR("xg_merge_tree_build() : ERROR : out of memory\n");
	free(edge_costs);
	free(edge_passes);
	free(edge_teccs);
	free(edge_uncollapsed_edges);
	return false;
    }
    for (i = 0 ; i < clmodel->meshes[0]->num_vertices ; i++)
    {
	edge_costs[i] = 0.0f;
	edge_passes[i] = (unsigned int) -1;
	edge_teccs[i] = (unsigned int) -1;
	edge_uncollapsed_edges[i] = (unsigned int) -1;
    }

    pass_tecc_edges = (unsigned int*) malloc (64 * sizeof(unsigned int));
    pass_tecc_collapses = (unsigned int*) malloc (64 * sizeof(unsigned int));
    pass_foldover_collapses = (unsigned int*) malloc (64 * sizeof(unsigned int));
    if (!pass_tecc_edges || !pass_tecc_collapses || !pass_foldover_collapses)
    {
	CL_ERROR("xg_merge_tree_build() : ERROR : out of memory\n");
	free(pass_tecc_edges);
	free(pass_tecc_collapses);
	free(pass_foldover_collapses);
	return false;
    }
    for (i = 0 ; i < 64 ; i++)
    {
	pass_tecc_edges[i] = 0;
	pass_tecc_collapses[i] = 0;
	pass_foldover_collapses[i] = 0;
    }

    /*
      create the new merge_tree
      and keep a short-name pointer to it
    */
    xgmodel->merge_tree = build_merge_tree(clmodel->meshes[0]->num_vertices,
					   xgmodel->coarse_topology->unused_vertices->length,
					   xgmodel->coarse_topology->num_half_edges);

    /*
      setup some pointers to save time
    */
    mt = xgmodel->merge_tree;
    if (!mt)
    {
	/* Batch D2: build_merge_tree reported OOM - refuse this build */
	return false;
    }
    topology = xgmodel->coarse_topology;
    half_edges = topology->half_edges;
    mesh = clmodel->meshes[0];
    
    /* get number of edges in original topology */
    original_edge_count = xg_topology_get_num_uncollapsed_edges(topology);
    printf("original edge count = %u\n", original_edge_count);

    /*
      add (used) mesh vertices to merge tree as leaf nodes
      - if the the vertex is not used (ie appears in
        topology->unused_vertices) then we dont add it
    */
    for (i = 0 ; i < mesh->num_vertices ; i++)
    { 
	if (!xg_list_contains(topology->unused_vertices, i))
	{
	    mt->vertex_nodes[i] = node_count;
	    
	    make_leaf_node(&mt->nodes[node_count], i, topology);
	    
	    node_count++;
	}
    }
    CL_PRINTF("Built %u leaf nodes\n", node_count);

    /*
      build the leaf node normal cones
    */
    make_all_leaf_node_normal_cones(mt, topology);
    
    /*
      build the leaf node triangle bounds
    */
    make_all_leaf_node_triangle_bounds(mt, topology); 
    
    /*
      begin a round of merging
      all non-leaf nodes are produced in this while

      (the -1 here refers to the fact that there is one superroot node that
      cannot be created by this stage of the algorithm)
    */
    while ((node_count < mt->num_nodes - 1) && good_build)
    {
	CL_PRINTF("** Beginning round %u (%u/%u) **\n",
		  round_count,
		  node_count,
		  mt->num_nodes);
	
	/*
	  count the tecc edges present in the topology
	*/
#if 1
	pass_tecc_edges[round_count] = xg_topology_count_TECC_edges(topology);
	CL_PRINTF("%u tecc edges in topology at start of round %u\n",
		  pass_tecc_edges[round_count],
		  round_count);
#endif

	/*
	  make a red-black tree from this topology
	*/
	rb_tree = build_red_black_tree(topology,
				       mt,
				       cost_metric_type,
				       &entry_count,
				       &good_build);
	
	/*
	  while the red-black tree is not empty, get the shortest edge and
	  collapse it
	*/
	while (!rbTreeEmpty(rb_tree))
	{
	    /*
	      turn on testing or verbose messages? using -t# or -v# at cmd
	      line
	    */
	    if (node_count >= xg_params_testing_start())
	    {
		xg_params_enable(XG_PARAMS_TESTING);
	    }
	    if (node_count >= xg_params_verbose_start())
	    {
		xg_params_enable(XG_PARAMS_VERBOSE);
	    }
	    
	    /*
	      check if we have reached the user defined minimum number of
	      roots
	    */
	    if (node_count == xgmodel->merge_tree->num_nodes)
	    {
		CL_PRINTF("Reached user specified minimum number of roots (%u)\n",
			  xg_params_min_roots());
		break;
	    }
	    
	    /*
	      find edge with lowest cost and determine the index
	    */
	    while (!rbTreeEmpty(rb_tree))
            {
		bool double_boundary_test   = false; /* result of double boundary   test on this edge */
		bool tecc_edge_test         = false; /*           tecc edge                           */
		bool foldover_collapse_test = false; /*           collapse foldover                   */
		bool tecc_collapse_test     = false; /*           collapse tecc                       */

		/*
		  get the edge with the lowest cost from the rb-tree
		  update the query count
		*/
		result = ( (XGHalfEdge*) (rbTreeLowestQuery(rb_tree)->info) ) - half_edges;
		result_opposite = half_edges[result].opposite;
		
		XG_DEBUGPRINT("edge %u (opp. %u) lowest in rb-tree, cost %.3f, %u of %u edges remain\n",
			      result,
			      result_opposite,
			      half_edges[result].cost,
			      (entry_count - total_removed_count),
			      entry_count);
		query_count++;

#if 0		
		/*
		  check if both result and result_opposite are boundaries
		*/
		if (half_edges[result].boundary && half_edges[result_opposite].boundary)
		{
		    XG_DEBUGPRINT("INVALID : result(%u) and result_opposite(%u) both boundaries\n",
				  result,
				  result_opposite);
		    double_boundary_test = true;
		}
#endif

#if 1
		/*
		  check if this edge is a tecc edge
		*/
		tecc_edge_test = xg_topology_edge_test_TECC(topology, result);
		if (tecc_edge_test)
		{
		    tecc_edge_count++;
		}
#endif

#if 0
		/*
		  check to make sure that when the collapse is done there
		  arent any folovers
		*/
		foldover_collapse_test = xg_topology_edge_test_foldover_collapse(topology, result);
		if (foldover_collapse_test)
		{
		    foldover_collapse_count++;
		}
#endif
		
#if 0
		/*
		  check to make sure that when the collapse is done there
		  arent any tecc edges
		*/
		tecc_collapse_test = xg_topology_edge_test_TECC_collapse(topology, result);
		if (tecc_collapse_test)
		{
		    tecc_collapse_count++;
		}
#endif

		/*
		  if the tests pass and the edge is valid, break out of the
		  edge-choosing while so we can start processing this edge
		*/
		if (!double_boundary_test && !tecc_edge_test && !foldover_collapse_test && !tecc_collapse_test)
                {
		    XG_DEBUGPRINT("edge %u VALID, node %u\n",
				  result,
				  node_count);
		    break;    
		}

		/*
		  since we didnt break after the previous test, we must have a
		  bad edge, remove this edge (and opposite) from the rb-tree
		  and loop again
		*/
		if (half_edges[result].rb_tree_ptr)
		{
		    rbTreeDelete(rb_tree, half_edges[result].rb_tree_ptr);
		    half_edges[result].rb_tree_ptr = 0;
		    total_removed_count++;
		}
		if (half_edges[result_opposite].rb_tree_ptr)
		{
		    rbTreeDelete(rb_tree, half_edges[result_opposite].rb_tree_ptr);
		    half_edges[result_opposite].rb_tree_ptr = 0;
		    total_removed_count++;;
		}

#if 0
		XG_DEBUGPRINT("edge %u INVALID, removed edge and opposite %u (total_removed = %u)\n",
			      result,
			      result_opposite,
			      total_removed_count);
		XG_DEBUGPRINT("double_boundary = %s\n",
			      xg_bool_translate(double_boundary_test));
		XG_DEBUGPRINT("tecc = %s\n",
			      xg_bool_translate(tecc_edge_test));
		XG_DEBUGPRINT("foldover = %s\n",
			      xg_bool_translate(foldover_collapse_test));
		XG_DEBUGPRINT("tecc_collapse = %s\n",
			      xg_bool_translate(tecc_collapse_test));
#endif
	    }
	    
	    /*
	      if rb_tree is empty, we cant make any further collapses this
	      round
	    */
	    if (rbTreeEmpty(rb_tree))
	    {
		/*
		  if we werent able to make ANY collapses this round,
		  something is wrong
		*/
		if (merge_count == 0)
                {
		    good_build = false;
		    CL_ERROR("Topology in round %u does not allow any merges, build failed.\n",
			     round_count);
		}
		CL_PRINTF("rb-tree empty, finished round %u\n",
			  round_count);
		break;
            }

	    /* record the edge cost of this good edge */
	    edge_costs[total_merge_count + merge_count] = half_edges[result].cost;
	    edge_passes[total_merge_count + merge_count] = round_count;
	    //edge_teccs[total_merge_count + merge_count] = xg_topology_count_TECC_edges(topology);
	    //edge_uncollapsed_edges[total_merge_count + merge_count] = xg_topology_get_num_uncollapsed_edges(topology);
	    //printf("edge_costs[%i] = half_edges[%i].cost = %f\n", total_merge_count + merge_count, result, half_edges[result].cost);

	    /*
	      remove edges in the region of influence around result from the
	      rbtree
	    */
	    total_removed_count += rbtree_remove_region(rb_tree, topology, result);
	    
	    /*
	      update merge_tree->edge_collapsers
	    */
	    xgmodel->merge_tree->edge_collapsers[result] = node_count;
	    if (!half_edges[result].boundary)
	    {
		xgmodel->merge_tree->edge_collapsers[half_edges[result].next] = node_count;
		xgmodel->merge_tree->edge_collapsers[half_edges[result].prev] = node_count;
	    }
	    xgmodel->merge_tree->edge_collapsers[result_opposite] = node_count;
	    if (!half_edges[result_opposite].boundary)
	    {
		xgmodel->merge_tree->edge_collapsers[half_edges[result_opposite].next] = node_count;
		xgmodel->merge_tree->edge_collapsers[half_edges[result_opposite].prev] = node_count;
	    }

	    /*
	      create the newest node in the merge-tree using the information
	      from the collapse
	    */
	    make_internal_node(xgmodel->merge_tree,
			       node_count,
			       topology,
			       result);

	    /*
	      collapse the result edge
	    */
	    xg_topology_edge_collapse(topology, &xgmodel->merge_tree->nodes[node_count]);

	    /*
	      test the topology and merge_tree after the collapse
	    */
	    post_collapse_tests(topology, xgmodel->merge_tree, result, node_count);
	    
	    node_count++;
	    merge_count++;
        }

	/*
	  end of round
	*/
	CL_PRINTF("Round %u done. Queried rb-tree %u times for %u merges (merge total = %u) this round. %u of %u nodes complete (avoided %u edge tecc, %u collapse foldover, %u collapse tecc). %u no-parent nodes remain.\n",
		  round_count,
		  query_count,
		  merge_count,
		  total_merge_count,
		  node_count,
		  xgmodel->merge_tree->num_nodes,
		  tecc_edge_count,
		  foldover_collapse_count,
		  tecc_collapse_count,
		  xg_merge_tree_count_no_parent_nodes(xgmodel->merge_tree));

	/* update */
	pass_tecc_collapses[round_count] = tecc_collapse_count;
	pass_foldover_collapses[round_count] = foldover_collapse_count;	

	/* clear */
	entry_count = 0;
	query_count = 0;
	total_merge_count += merge_count;
	merge_count = 0;
	total_removed_count = 0;
	tecc_edge_count = 0;
	foldover_collapse_count = 0;
	tecc_collapse_count = 0;
	round_count++;

	/*
	  end of round - free the red-black tree
	*/
	rbTreeDestroy(rb_tree);
	
	/*
	  end of round - always test the topology
	*/
	if (xg_params_is_enabled(XG_PARAMS_TESTING))
	{
	    if (!(xg_topology_test(topology)))
	    {
		CL_ERROR("Errors in topology at end of round %u\n",
			 round_count);
	    }
	}
    }

    /*
      set the roots in the completed merge_tree
    */
    CL_PRINTF("setting roots\n");
    set_roots(xgmodel->merge_tree);
    
    /*
      create a superroot for this merge tree
    */
    CL_PRINTF("creating superroot\n");
    create_superroot(xgmodel->merge_tree);

    /*
      calculate the max and min detail levels
    */
    xgmodel->merge_tree->max_level = mesh->num_vertices;
    printf("%s() : xgmodel->merge_tree->max_level = %u\n", __FUNCTION__, xgmodel->merge_tree->max_level);
    xgmodel->merge_tree->min_level = mt->superroot_children->length;
    printf("%s() : xgmodel->merge_tree->min_level = %u\n", __FUNCTION__, xgmodel->merge_tree->min_level);
    
    /*
      intralink the merge-tree
    */
    build_intralink(xgmodel->merge_tree);


#if 0
    /*
      output edge costs
    */
    {
	float cumulative_cost = 0.0f;

	printf("edge costs (%u edges)\n", clmodel->meshes[0]->num_vertices);
	for (i = 0 ; i < clmodel->meshes[0]->num_vertices ; i++)
	{
	    cumulative_cost += edge_costs[i];
	    printf("%u %f %f \n", i, edge_costs[i], cumulative_cost);
#if 0
	    printf("%u %f %u %f %f\n",
		   i,
		   (float) i / (float) (total_merge_count - 1) * 100.0f,
		   edge_teccs[i],
		   (float) edge_teccs[i] / (float) edge_uncollapsed_edges[i] * 100.0f,
		   (float) edge_teccs[i] / (float) original_edge_count * 100.0f); 
#endif
	}
    }
#endif

#if 0
    /* edge cost stats */
    {
	unsigned int     j;
	unsigned int     num_passes = 64;
	unsigned int     total_merges = 0;
	unsigned int*    pass_merges;
	float*           pass_avg_cost;
	float*           pass_sd_cost;
	float*           pass_min_cost;
	float*           pass_max_cost;
	

	/* initialise pass arrays */
	pass_merges = (unsigned int*) malloc (num_passes * sizeof(unsigned int));
	pass_avg_cost = (float*) malloc (num_passes * sizeof(float));
	pass_sd_cost = (float*) malloc (num_passes * sizeof(float));
	pass_min_cost = (float*) malloc (num_passes * sizeof(float));
	pass_max_cost = (float*) malloc (num_passes * sizeof(float));
	if (!pass_merges || !pass_avg_cost || !pass_sd_cost || !pass_min_cost || !pass_max_cost)
	{
	    CL_ERROR("xg_merge_tree_build() : ERROR : out of memory\n");
	    free(pass_merges);
	    free(pass_avg_cost);
	    free(pass_sd_cost);
	    free(pass_min_cost);
	    free(pass_max_cost);
	    return false;
	}
	for (i = 0 ; i < num_passes ; i++)
	{
	    pass_merges[i] = 0;
	    pass_avg_cost[i] = 0.0f;
	    pass_sd_cost[i] = 0.0f;
	    pass_min_cost[i] = FLT_MAX;
	    pass_max_cost[i] = 0.0f;
	}
	
	/* make stats */
	for (i = 0 ; i < num_passes ; i++)
	{
	    float pass_cost_total = 0.0f;

	    for (j = 0 ; j < clmodel->meshes[0]->num_vertices ; j++)
	    {
		if (edge_passes[j] == i)
		{
		    /* increment merges count */
		    pass_merges[i] = pass_merges[i] + 1;

		    /* new max? */
		    if (edge_costs[j] > pass_max_cost[i])
		    {
			pass_max_cost[i] = edge_costs[j];
		    }
		    
		    /* new min? */
		    if (edge_costs[j] < pass_min_cost[i])
		    {
			pass_min_cost[i] = edge_costs[j];
		    }

		    /* avg tally */
		    pass_cost_total += edge_costs[j];
		}
	    }
	    
	    /* avg compute */
	    pass_avg_cost[i] = pass_cost_total / (float) pass_merges[i];
	}

	/* total merges */
	for (j = 0 ; j < clmodel->meshes[0]->num_vertices ; j++)
	{
	    if (edge_passes[j] != ((unsigned int) -1))
	    {
		total_merges++;
	    }
	}

	/* sd pass (now that we know the average */
	for (i = 0 ; i < num_passes ; i++)
	{
	    float sum_of_squared_deviations = 0.0f;

	    for (j = 0 ; j < clmodel->meshes[0]->num_vertices ; j++)
	    {
		float deviation;

		if (edge_passes[j] == i)
		{
		    deviation = edge_costs[j] - pass_avg_cost[i];
		    sum_of_squared_deviations += deviation * deviation;
		}
	    }
	    
	    /* sd compute */
	    pass_sd_cost[i] = sqrt(sum_of_squared_deviations / (pass_merges[i] - 1));
	}
	

	/* print stats */
	for (i = 0 ; i < num_passes ; i++)
	{
#if 0
	    /* pass no, no. merges, avg cost, sd cost, min cost, max cost */
	    printf("%u & %u & %f & %f & %f & %f\n",
		   i,
		   pass_merges[i],
		   pass_avg_cost[i],
		   pass_sd_cost[i],
		   pass_min_cost[i],
		   pass_max_cost[i]);
#endif

#if 0
	    /* pass no, avg cost, avg - sd, avg + sd */
	    printf("%u & %f & %f & %f\n",
		   i,
		   pass_avg_cost[i],
		   pass_avg_cost[i] - pass_sd_cost[i],
		   pass_avg_cost[i] + pass_sd_cost[i]);
#endif

#if 0
	    /* pass no, no. merges as % of total merges */
	    printf("%u & %f\n",
		   i,
		   (float) pass_merges[i] / (float) total_merges * 100.0f);
#endif

	    /* pass no, tecc edges, tecc collapses, foldover collapses */
	    printf("%u & %u & %u & %u\n",
		   i,
		   pass_tecc_edges[i],
		   pass_tecc_collapses[i],
		   pass_foldover_collapses[i]);
    
	}
    }
#endif
    
    CL_FUNCEXIT();

    return good_build;
}

/*!
  \brief Single pass build
 */
bool xg_merge_tree_build_single_pass(XGModel* xgmodel, CLmodel* clmodel, unsigned int cost_metric_type)
{
    rb_red_blk_tree* rb_tree;                     /* rb-tree to determine the edge with the lowest collapse cost */
    
    XGTopology*      topology;                    /* ptr to xgmodel->base_topology, saves lookups */
    XGHalfEdge*      half_edges;                  /* ptr to xgmodel->base_topology->half_edges, saves lookups */
    XGMergeTree*     mt;                          /* ptr to xgmodel->merge_tree, saves lookups */
    CLmesh*          mesh;                        /* ptr to clmodel->meshes[0], saves lookups */
    
    unsigned int     node_count = 0;              /* the next node to be built */
    unsigned int     entry_count = 0;             /* the number of edges entered into the rb-tree this round */
    unsigned int     query_count = 0;             /* the number of lowest cost queries made of rb-tree this round */
    unsigned int     total_removed_count = 0;     /* the number of edges removed from the rb-tree this round */
    unsigned int     merge_count = 0;             /* the number of vertex pairs merged this round */

    unsigned int     tecc_edge_count = 0;         /* count of candidate edges that fail the TECC test */
    //unsigned int     foldover_collapse_count = 0; /*                                        foldover test */
    //unsigned int     tecc_collapse_count = 0;     /*                                        TECC collapse test */

    bool             good_build = true;           /* true until problem with the build, then false */
    
    unsigned int     result;                      /* the index of the edge with lowest cost */
    unsigned int     result_opposite;             /* the index of the edge opposite the result edge */

    XGList*          result_region;

    unsigned int     i;

    float*           edge_costs;

    CL_FUNCENTRY();
    CL_FUNCENTRY();
    CL_FUNCENTRY();
    CL_FUNCENTRY();

    XG_DEBUGPRINT("Found %u vertices (%u unused)\n",
		  (unsigned int) clmodel->meshes[0]->num_vertices,
		  xgmodel->coarse_topology->unused_vertices->length);
    
    /* initialise variables */
    result = (unsigned int) -1;
    result_opposite = (unsigned int) -1;

    /* initialise array for logging edge costs */
    edge_costs = (float*) malloc (clmodel->meshes[0]->num_vertices * sizeof(float));
    if (!edge_costs)
    {
	CL_ERROR("xg_merge_tree_build_single_pass() : ERROR : out of memory\n");
	return false;
    }
    for (i = 0 ; i < clmodel->meshes[0]->num_vertices ; i++)
    {
	edge_costs[i] = 0.0f;
    }
    
    /*
      create the new merge_tree
      and keep a short-name pointer to it
    */
    xgmodel->merge_tree = build_merge_tree(clmodel->meshes[0]->num_vertices,
					   xgmodel->coarse_topology->unused_vertices->length,
					   xgmodel->coarse_topology->num_half_edges);

    /*
      setup some pointers to save time
    */
    mt = xgmodel->merge_tree;
    if (!mt)
    {
	/* Batch D2: build_merge_tree reported OOM - refuse this build */
	return false;
    }
    topology = xgmodel->coarse_topology;
    half_edges = topology->half_edges;
    mesh = clmodel->meshes[0];
    
    /*
      add (used) mesh vertices to merge tree as leaf nodes
      - if the the vertex is not used (ie appears in
        topology->unused_vertices) then we dont add it
    */
    for (i = 0 ; i < mesh->num_vertices ; i++)
    { 
	if (!xg_list_contains(topology->unused_vertices, i))
	{
	    mt->vertex_nodes[i] = node_count;
	    
	    make_leaf_node(&mt->nodes[node_count], i, topology);
	    
	    node_count++;
	}
    }
    CL_PRINTF("Built %u leaf nodes\n", node_count);

    /*
      build the leaf node normal cones
    */
    make_all_leaf_node_normal_cones(mt, topology);
    
    /*
      build the leaf node triangle bounds
    */
    make_all_leaf_node_triangle_bounds(mt, topology); 
    
    /*
      make a red-black tree from this topology
    */
    CL_PRINTF("build_rb_tree\n");
    rb_tree = build_red_black_tree(topology,
				   mt,
				   cost_metric_type,
				   &entry_count,
				   &good_build);
    CL_PRINTF("done\n");

    /*
      find edge with lowest cost and determine the index
    */
    while (!rbTreeEmpty(rb_tree))
    {
	bool double_boundary_test   = false; /* result of double boundary   test on this edge */
	bool tecc_edge_test         = false; /*           tecc edge                           */
	bool foldover_collapse_test = false; /*           collapse foldover                   */
	bool tecc_collapse_test     = false; /*           collapse tecc                       */

	bool good_edge              = false; /* false until a valid edge is found */
	int  attempt_number         = 0;

	/*
	  turn on testing or verbose messages? using -t# or -v# at cmd
	  line
	*/
	if (node_count >= xg_params_testing_start())
	{
	    xg_params_enable(XG_PARAMS_TESTING);
	}
	if (node_count >= xg_params_verbose_start())
	{
	    xg_params_enable(XG_PARAMS_VERBOSE);
	}

#if 1
	if ((merge_count % 500) == 0)
	{
	    CL_PRINTF("** Beginning merge %u (%u/%u nodes) (%u query) **\n",
		      merge_count,
		      node_count,
		      mt->num_nodes,
		      query_count);
	}
#endif
	
	if ((merge_count % 500) == 0)
	{
	    CL_PRINTF("(%u edges left, %u tecc)\n",
		      xg_topology_get_num_uncollapsed_edges(topology),
		      xg_topology_count_TECC_edges(topology));
	}

	while (!rbTreeEmpty(rb_tree) && !good_edge)
	{
	    if (attempt_number >= ((entry_count - total_removed_count) / 2))
	    {
		printf("Tree exhausted from %d attempts (entry_count = %u, total_removed_count = %u)\n",
		       attempt_number,
		       entry_count,
		       total_removed_count);
		good_build = false;
		break;
	    }

	    //CL_PRINTF("Request an edge from the rb tree\n");

	    /* debug */
	    //xg_topology_cost_edges_stats(topology, mt, cost_metric_type);
	    /* end debug */

	    /*
	      get the edge with the lowest cost from the rb-tree
	      update the query count
	    */
	    result = ( (XGHalfEdge*) (rbTreeLowestQuery(rb_tree)->info) ) - half_edges;
	    result_opposite = half_edges[result].opposite;
	    
#if 0
	    CL_PRINTF("edge %u (opp. %u) lowest in rb-tree, cost %.3f, %u of %u edges remain\n",
		      result,
 		      result_opposite,
		      half_edges[result].cost,
		      (entry_count - total_removed_count),
		      entry_count);
#endif

	    query_count++;

	    /* increment attempt number */
	    attempt_number++;
	    //printf("attempts = %d\n", attempt_number);
	    if (attempt_number > XG_MAX_EDGE_ATTEMPTS)
	    {
		printf("too many attempts (%d/%d)\n", attempt_number, XG_MAX_EDGE_ATTEMPTS);
		return false;   /* Batch 5: report, do not abort the host */
	    }
	    

	    /* remove edge and opposite from rbtree */
	    //CL_PRINTF("Remove edge and opposite from rb-tree\n");
	    if (half_edges[result].rb_tree_ptr)
	    {
		rbTreeDelete(rb_tree, half_edges[result].rb_tree_ptr);
		half_edges[result].rb_tree_ptr = 0;
		total_removed_count++;
	    }

	    
	    if (half_edges[result_opposite].rb_tree_ptr)
	    {
		rbTreeDelete(rb_tree, half_edges[result_opposite].rb_tree_ptr);
		half_edges[result_opposite].rb_tree_ptr = 0;
		total_removed_count++;
	    }
	    
	    /*
	      check if this edge is a tecc edge
	    */
	    tecc_edge_test = xg_topology_edge_test_TECC(topology, result);
	    if (tecc_edge_test)
	    {
		tecc_edge_count+=2;
		//CL_PRINTF("%u and %u are tecc edges\n", result, result_opposite);
	    }
	    
	    /*
	      check for a bad edge, remove this edge (and opposite) from the
	      rb-tree and loop again
	    */
	    if (double_boundary_test || tecc_edge_test || foldover_collapse_test || tecc_collapse_test)
	    {
#if 0
		CL_PRINTF("edge %u INVALID, node %u\n",
			  result,
			  node_count);
#endif
		
		/* not a good edge */
		good_edge = false;

#if 0
		/* add edge and opposite back to rb tree with with max cost */
		printf("edge %u cost changed, old = %f, new = %f\n",
		       result,
		       topology->half_edges[result].cost,
		       XG_MAX_EDGE_COST);
		half_edges[result].cost = XG_MAX_EDGE_COST;
		half_edges[result].rb_tree_ptr = rbTreeInsert(rb_tree,
							      (void *) &half_edges[result].cost,
							      (void *) &half_edges[result]);
		printf("edge %u cost changed, old = %f, new = %f\n",
		       result_opposite,
		       topology->half_edges[result_opposite].cost,
		       XG_MAX_EDGE_COST);
		half_edges[result_opposite].cost = XG_MAX_EDGE_COST;
		half_edges[result_opposite].rb_tree_ptr = rbTreeInsert(rb_tree,
								       (void *) &half_edges[result_opposite].cost,
								       (void *) &half_edges[result_opposite]);

		total_removed_count -= 2;
#endif
	    }
	    else
	    {
		/*
		  CL_PRINTF("edge %u valid, node %u\n",
		  result,
		  node_count);
		*/

		/* a good edge */
		good_edge = true;
	    }
	    

	}
	
	if (!good_build)
	{
	    break;
	}

	/*
	  once sure the edge is valid, find the region surrounding the edge

	  - we need this for later when we recalculate edges
	*/
	result_region = xg_topology_edge_extended_region(topology, result);
	if (!result_region)
	{
	    /* Batch 5: NULL-report -> substitute an empty list so the
	     * re-costing step iterates over nothing and the builder
	     * continues its round */
	    CL_ERROR("merge build: extended_region walk failed for edge %u\n", result);
	    result_region = xg_list_default(xg_list_new());
	}

	/* record edge cost */
	edge_costs[merge_count] = half_edges[result].cost;

	//CL_PRINTF("Remove edge and opposite next and prev from rb-tree\n");
	/* remove next and prev edges from rb tree */
	if (!half_edges[result].boundary)
	{
	    //CL_PRINTF("edge %u is not boundary\n", result);
	    //CL_PRINTF("remove next (%u) %p\n", half_edges[result].next, (void*) half_edges[half_edges[result].next].rb_tree_ptr);
	    if (half_edges[half_edges[result].next].rb_tree_ptr)
	    {
		rbTreeDelete(rb_tree, half_edges[half_edges[result].next].rb_tree_ptr);
		half_edges[half_edges[result].next].rb_tree_ptr = 0;
		total_removed_count++;
	    }
	    //CL_PRINTF("remove prev (%u) %p\n", half_edges[result].prev, (void*) half_edges[half_edges[result].prev].rb_tree_ptr);
	    if (half_edges[half_edges[result].prev].rb_tree_ptr)
	    {
		rbTreeDelete(rb_tree, half_edges[half_edges[result].prev].rb_tree_ptr);
		half_edges[half_edges[result].prev].rb_tree_ptr = 0;
		total_removed_count++;
	    }
	}
	if (!half_edges[result_opposite].boundary)
	{
	    //CL_PRINTF("edge %u is not boundary\n", result_opposite);
	    //CL_PRINTF("remove next (%u) %p\n", half_edges[result_opposite].next, (void*) half_edges[half_edges[result_opposite].next].rb_tree_ptr);
	    if (half_edges[half_edges[result_opposite].next].rb_tree_ptr)
	    {
		rbTreeDelete(rb_tree, half_edges[half_edges[result_opposite].next].rb_tree_ptr);
		half_edges[half_edges[result_opposite].next].rb_tree_ptr = 0;
		total_removed_count++;
	    }
	    //CL_PRINTF("remove prev (%u) %p\n", half_edges[result_opposite].prev, (void*) half_edges[half_edges[result_opposite].prev].rb_tree_ptr);
	    if (half_edges[half_edges[result_opposite].prev].rb_tree_ptr)
	    {
		rbTreeDelete(rb_tree, half_edges[half_edges[result_opposite].prev].rb_tree_ptr);
		half_edges[half_edges[result_opposite].prev].rb_tree_ptr = 0;
		total_removed_count++;
	    }
	}


	/*
	  update merge_tree->edge_collapsers
	*/
	/* CL_PRINTF("update edge collapsers\n"); */
	xgmodel->merge_tree->edge_collapsers[result] = node_count;
	if (!half_edges[result].boundary)
	{
	    xgmodel->merge_tree->edge_collapsers[half_edges[result].next] = node_count;
	    xgmodel->merge_tree->edge_collapsers[half_edges[result].prev] = node_count;
	}
	xgmodel->merge_tree->edge_collapsers[result_opposite] = node_count;
	if (!half_edges[result_opposite].boundary)
	{
	    xgmodel->merge_tree->edge_collapsers[half_edges[result_opposite].next] = node_count;
	    xgmodel->merge_tree->edge_collapsers[half_edges[result_opposite].prev] = node_count;
	}
	
	/*
	  create the newest node in the merge-tree using the information
	  from the collapse
	*/
	/* CL_PRINTF("create node %u from edge %u\n", node_count, result); */
	make_internal_node(xgmodel->merge_tree,
			   node_count,
			   topology,
			   result);

	/*
	  collapse the result edge
	*/
	/* CL_PRINTF("COLLAPSE\n"); */
	xg_topology_edge_collapse(topology, &xgmodel->merge_tree->nodes[node_count]);
	
	/*
	  test the topology and merge_tree after the collapse
	*/
	post_collapse_tests(topology, xgmodel->merge_tree, result, node_count);

	/* now that the half edge topology has been collapsed we can recalculate edge costs */
#if 1
	xg_topology_cost_edges_list(topology, mt, cost_metric_type, result_region, rb_tree, &total_removed_count);
#else
	xg_topology_cost_edges_list_debug(topology, mt, cost_metric_type, result_region, rb_tree);
#endif
		
	node_count++;
	merge_count++;
    }

    
    /*
      end of merge - free the red-black tree
    */
    rbTreeDestroy(rb_tree);
    
    /*
      end of merge - always test the topology
    */
    if (!(xg_topology_test(topology)))
    {
	CL_ERROR("Errors in topology at end of merge\n");
    }

    /*
      take a look at the number of edges left in the topology, how many are tecc?
    */
    CL_PRINTF("%u uncollapsed edges remain in topology after merge (%u tecc)\n",
	      xg_topology_get_num_uncollapsed_edges(topology),
	      xg_topology_count_TECC_edges(topology));
    
    /*
      set the roots in the completed merge_tree
    */
    CL_PRINTF("setting roots\n");
    set_roots(xgmodel->merge_tree);

    /*
      create a superroot for this merge tree
    */
    CL_PRINTF("creating superroot\n");
    create_superroot(xgmodel->merge_tree);
    
    /*
      calculate the max and min detail levels
    */
    xgmodel->merge_tree->max_level = mesh->num_vertices;
    printf("%s() : xgmodel->merge_tree->max_level = %u\n", __FUNCTION__, xgmodel->merge_tree->max_level);
    xgmodel->merge_tree->min_level = mt->superroot_children->length;
    printf("%s() : xgmodel->merge_tree->min_level = %u\n", __FUNCTION__, xgmodel->merge_tree->min_level);
    
    /*
      intralink the merge-tree
    */
    build_intralink(xgmodel->merge_tree);

#if 1
    /*
      output edge costs
    */
    {
	float cumulative_cost = 0.0f;

	printf("edge costs (%u edges)\n", clmodel->meshes[0]->num_vertices);
	for (i = 0 ; i < clmodel->meshes[0]->num_vertices ; i++)
	{
	    cumulative_cost += edge_costs[i];
	    printf("%u %f %f \n", i, edge_costs[i], cumulative_cost);
#if 0
	    printf("%u %f %u %f %f\n",
		   i,
		   (float) i / (float) (total_merge_count - 1) * 100.0f,
		   edge_teccs[i],
		   (float) edge_teccs[i] / (float) edge_uncollapsed_edges[i] * 100.0f,
		   (float) edge_teccs[i] / (float) original_edge_count * 100.0f); 
#endif
	}
    }
#endif

    CL_FUNCEXIT();

    return good_build;
}

