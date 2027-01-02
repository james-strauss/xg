/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 534 $
  $Date: 2014-07-25 01:22:38 +0800 (Fri, 25 Jul 2014) $

  Purpose : Functions for use with the XGSilhouette struct.

  Usage:
  1. load up an XGmodel.
  2. create a new XGSilhouette instance using xg_silhouette_build().
  3. each frame:
  3.1. update the viewpoint by modifying the view_cone member in the XGSilhouette struct.
  3.2. call xg_silhouette_refine() to update the silhouette.
  4. render the silhouette edges.
*/

#include <xg.h>

/*!
  \brief Silhouette edges of an arbitrary topology w.r.t. an arbitrary
  viewpoint (P2.5, doc/FIX-PLAN.md): lifted verbatim from the private
  copies in demos/xgsilhouette.c (single light), demos/xgmultisilhouette.c
  (per-light merge is left to the caller) and demos/slodsilhouette.c.

  See declaration in xg.h for the contract; both half edges of a
  silhouette geometric edge are marked 1; returns the count of silhouette
  edges, counted once per geometric edge.
*/
unsigned int xg_topology_silhouette_edges(XGTopology* topology,
                                          const CLvertex* viewpoint,
                                          unsigned char* silhouette)
{
    unsigned int     i;
    unsigned int     t;
    unsigned int     num_triangles;
    unsigned int     count = 0;
    unsigned int     v0_index, v1_index, v2_index;
    CLprimitiveset*  primset;
    CLnormal*        triangle_normals;
    CLvertex*        triangle_centroids;
    CLnormal         view_vector;
    CLvertex*        vertex0;
    CLvertex*        vertex1;
    CLvertex*        vertex2;

    if (!topology || !viewpoint || !silhouette)
    {
        CL_ERROR("received null argument\n");
        return 0;   /* Batch 5: report, do not abort the host */
    }

    primset = topology->mesh->primitivesets[0];
    if (!primset)
    {
        CL_ERROR("topology mesh has no primitive set 0\n");
        return 0;   /* Batch 5: report, do not abort the host */
    }

    /* the demo version indexed raw triangles of primitiveset 0 */
    num_triangles = primset->num_indices / 3;

    triangle_normals   = (CLnormal*) malloc(num_triangles * sizeof(CLnormal));
    triangle_centroids = (CLvertex*) malloc(num_triangles * sizeof(CLvertex));
    if (!triangle_normals || !triangle_centroids)
    {
        CL_ERROR("couldn't allocate triangle scratch arrays\n");
        return 0;   /* Batch 5: report, do not abort the host */
    }

    for (t = 0 ; t < num_triangles ; t++)
    {
        vertex0 = &topology->mesh->vertices[primset->indices[3 * t + 0]];
        vertex1 = &topology->mesh->vertices[primset->indices[3 * t + 1]];
        vertex2 = &topology->mesh->vertices[primset->indices[3 * t + 2]];

        triangle_centroids[t].x = (vertex0->x + vertex1->x + vertex2->x) / 3.0f;
        triangle_centroids[t].y = (vertex0->y + vertex1->y + vertex2->y) / 3.0f;
        triangle_centroids[t].z = (vertex0->z + vertex1->z + vertex2->z) / 3.0f;

        cluSetNormalTriangle(&triangle_normals[t], vertex0, vertex1, vertex2);
    }

    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
        silhouette[i] = 0;
    }

    for (i = 0 ; i < topology->num_half_edges ; i++)
    {
        XGHalfEdge*  half_edge = &topology->half_edges[i];
        unsigned int f0 = half_edge->left_face;
        unsigned int f1 = topology->half_edges[half_edge->opposite].left_face;
        bool         facing0, facing1;

        /* demo semantics: collapsed edges are skipped entirely */
        if (half_edge->collapsed == true)
        {
            continue;
        }

        /* pair already resolved from the other side? */
        if (silhouette[i])
        {
            continue;
        }

        /* demo semantics: an edge with a missing left_face on either
         * side is NOT a silhouette (contrast XGSilhouette::edge_visibility) */
        if (f0 == (unsigned int) -1 || f1 == (unsigned int) -1)
        {
            continue;
        }

        /* demo facingness: angle of (centroid - viewpoint) vs the normal
         * below 90 degrees, i.e. dot > 0 (their acos/gamma form) */
        view_vector.i = triangle_centroids[f0].x - viewpoint->x;
        view_vector.j = triangle_centroids[f0].y - viewpoint->y;
        view_vector.k = triangle_centroids[f0].z - viewpoint->z;
        facing0 = (cluNormalDotProduct(&view_vector, &triangle_normals[f0]) > 0.0f);

        view_vector.i = triangle_centroids[f1].x - viewpoint->x;
        view_vector.j = triangle_centroids[f1].y - viewpoint->y;
        view_vector.k = triangle_centroids[f1].z - viewpoint->z;
        facing1 = (cluNormalDotProduct(&view_vector, &triangle_normals[f1]) > 0.0f);

        if (facing0 != facing1)
        {
            silhouette[i] = 1;
            silhouette[half_edge->opposite] = 1;
            count++;
        }
    }

    free(triangle_normals);
    free(triangle_centroids);

    return count;
}

/*!
  \brief Allocates memory for and returns a pointer to a new XGSilhouette
  struct instance.  The attributes are not initialised (use
  xg_silhouette_default()

  \returns The newly allocated XGSilhouette struct.
*/
XGSilhouette* xg_silhouette_new()
{
    XGSilhouette *sil;
    
    CL_FUNCENTRY();
    
    /* malloc a new XGSilhouette struct instance and check 
       that the malloc was successful */
    sil = (XGSilhouette*) CL_MALLOC(sizeof(XGSilhouette));
    if (!sil)
    {
        CL_ERROR("couldn't allocate memory for new XGSilhouette struct\n");
        return NULL;   /* Batch 5: report, do not abort the host */
    }
    
    CL_FUNCEXIT();
    
    return sil;
}

/*! 
  /brief Sets all the attributes of a XGSilhouette struct to "safe" defaults.
  
  /params sil A pointer to a previously created XGSilhouette struct.

  /returns A pointer to the defaulted XGSilhouette struct.
*/
XGSilhouette* xg_silhouette_default(XGSilhouette *sil)
{
    /* check args */
    if (!sil)
    {
        CL_ERROR("received null XGSilhouette arugment\n");
        return NULL;   /* Batch 5: report, do not abort the host */
    }
    
    /* set attributes of the silhouette to defaults */
    sil->creator = NULL;
    sil->num_vertices = 0;
    sil->num_nodes = 0;
    sil->num_half_edges = 0;
    sil->num_primitives = 0;
    sil->vertex_adjacent_half_edges = NULL;
    sil->half_edge_adjacent_vertices = NULL;
    sil->half_edge_adjacent_primitives = NULL;
    sil->primitive_normals = NULL;
    sil->primitive_centroids = NULL;
    sil->node_visibilities = NULL;
    sil->half_edge_visibilities = NULL;
    sil->primitive_facings = NULL;
    sil->visible_nodes = NULL;
    sil->visible_edges = NULL;
    sil->stack = NULL;
    sil->view_cone = NULL;

    /* return a pointer to the same (modified) struct */
    return sil;
}


/*!
  /brief Frees up all memory associated with the struct
  
  /param sil A pointer to the XGSilhouette struct to free.
*/ 
void xg_silhouette_delete(XGSilhouette* sil)
{
    /* if the pointer is already null we don't need to do anything */
    if (!sil)
    {
        return;
    }

    /* we shouldn't free the memory for all attributes because some of them
     * weren't created by us; they point to existing data in the applciation
     * program. */

    /* delete the vertex adjacent half edges array of linked lists */
    if (sil->vertex_adjacent_half_edges)
    {
        unsigned int i;          /* loop variable */
	
        /* delete each element (QUIRK FIX A1 follow-up: elements are real
         * XGLists now, so free their links via xg_list_delete, not free()) */
        for (i = 0; i < sil->num_vertices; i++)
        {
            if (sil->vertex_adjacent_half_edges[i])
            {
                xg_list_delete(sil->vertex_adjacent_half_edges[i]);
                sil->vertex_adjacent_half_edges[i] = NULL;
            }
        }

        /* delete the array itself */
        free(sil->vertex_adjacent_half_edges);
        sil->vertex_adjacent_half_edges = NULL;
    }

    /* delete the half edge adjacent vertices array of linked lists */
    if (sil->half_edge_adjacent_vertices)
    {
        unsigned int i;          /* loop variable */
    
        /* delete each element (xg_list_delete frees links; see A1 note) */
        for (i = 0; i < sil->num_half_edges; i++)
        {
            if (sil->half_edge_adjacent_vertices[i])
            {
                xg_list_delete(sil->half_edge_adjacent_vertices[i]);
                sil->half_edge_adjacent_vertices[i] = NULL;
            }
        }

        /* delete the array itself */
        free(sil->half_edge_adjacent_vertices);
        sil->half_edge_adjacent_vertices = NULL;
    }
   
    /* delete the half edge adjacent primitives array of linked lists */
    if (sil->half_edge_adjacent_primitives)
    {
        unsigned int i;          /* loop variable */

        /* delete each element (xg_list_delete frees links; see A1 note) */
        for (i = 0; i < sil->num_half_edges; i++)
        {
            if (sil->half_edge_adjacent_primitives[i])
            {
                xg_list_delete(sil->half_edge_adjacent_primitives[i]);
                sil->half_edge_adjacent_primitives[i] = NULL;
            }
        }

        /* delete the array itself */
        free(sil->half_edge_adjacent_primitives);
        sil->half_edge_adjacent_primitives = NULL;
    }
    
    /* delete primitive normals array */
    if (sil->primitive_normals)
    {
        free(sil->primitive_normals);
        sil->primitive_normals = NULL;
    }
    
    /* delete primitive centroids array */
    if (sil->primitive_centroids)
    {
        free(sil->primitive_centroids);
        sil->primitive_centroids = NULL;
    }
    
    /* delete node visibilities array */
    if (sil->node_visibilities)
    {
        free(sil->node_visibilities);
        sil->node_visibilities = NULL;
    }

    /* delete the half edge visibilities array */
    if (sil->half_edge_visibilities)
    {
        free(sil->half_edge_visibilities);
        sil->half_edge_visibilities = NULL;
    }

    /* delete the primitive facings array */
    if (sil->primitive_facings)
    {
        free(sil->primitive_facings);
        sil->primitive_facings = NULL;
    }
    
    /* delete visible nodes and edges lists */
    if (sil->visible_nodes)
    {
        xg_list_delete(sil->visible_nodes);
    }
    if (sil->visible_edges)
    {
	xg_list_delete(sil->visible_edges);
    }
    
    /* delete stack */
    DeleteStack(sil->stack);

    /* delete view cone */
    cluDeleteCone(sil->view_cone);

    /* set creator to null */
    sil->creator = NULL;
   
    /* set number of vertices, nodes, etc. to 0 */
    sil->num_vertices = 0;
    sil->num_nodes = 0;
    sil->num_half_edges = 0;
    sil->num_primitives = 0;
    
    /* free the struct itself */
    free(sil);
    sil = NULL;
}

/*!
  /brief Takes a (semi) initialised XGSilhouette pointer and fills in the
  neighbourhood/adjacency information. It creates the following member arrays
  in the XGSilhouette struct:
  <ul>
  <li>vertex_adjacent_half_edges</li>
  <li>half_edge_adjacent_vertices</li>
  <li>half_edge_adjacent_primitives</li>
  </ul>
  
  /params sil A pointer to the XGSilhouette for which the adjacency information will be built.
  
  /note Internal function used by xg_silhouette_build().

  /todo Needs cleaning up.
*/
static void build_adjacency_info(XGSilhouette *sil)
{
    unsigned int i;
    XGTopology*  topology;           /* fast pointer to topology */
    bool*        half_edge_visited;  /* which half edges have been visited */
    
    CL_FUNCENTRY();
    
    /* check that arg wasn't null */
    if (!sil)
    {
        CL_ERROR("received null XGSilhouette argument\n");
        return;   /* Batch 5: report, do not abort the host */
    }

    /* check if the vertex_adjacent_half_edges array already exists... */
    if (sil->vertex_adjacent_half_edges)
    {
        CL_ERROR("vertex_adjacent_half_edges array already exists!\n");
        /* delete each element */
        /* delete the array itself */
    }
    
    /* malloc the vertex_adjacent_half_edges array and check that the malloc was successful */
    sil->vertex_adjacent_half_edges = (XGList**) CL_MALLOC(sil->num_vertices * sizeof(XGList*));
    if (!sil->vertex_adjacent_half_edges)
    {
	CL_ERROR("couldn't allocate memory for vertex edges array\n");
        return;   /* Batch 5: report, do not abort the host */
    }

    /* QUIRK FIX A1 (doc/XG-REVIEW.md): this loop always promised to
     * "create a new XGList as each array element" but assigned NULL, so
     * the first xg_list_add_item_end() aborted the process. */
    for (i = 0; i < sil->num_vertices; i++)
    {
        sil->vertex_adjacent_half_edges[i] = xg_list_default(xg_list_new());
    }
    
    /* check if the half_edge_adjacent_vertices array already exists */
    if (sil->half_edge_adjacent_vertices)
    {
        CL_ERROR("half_edge_adjacent_vertices array already exists!\n");
        /* delete each element */
        /* delete the array itself */
    }

    /*
      malloc the half_edge_adjacent_vertices array and check that the malloc
      was successful
    */
    sil->half_edge_adjacent_vertices = (XGList**) CL_MALLOC(sil->num_half_edges * sizeof(XGList*));
    if (!sil->half_edge_adjacent_vertices)
    {
        CL_ERROR("couldn't allocate memory for half edge adjacency array\n");
        return;   /* Batch 5: report, do not abort the host */
    }
    
    /* create a new XGlist at each array element (QUIRK FIX A1) */
    for (i = 0; i < sil->num_half_edges; i++)
    {
        sil->half_edge_adjacent_vertices[i] = xg_list_default(xg_list_new());
    }
   
    /* check if the half_edge_adjacent_primitives array already exists */
    if (sil->half_edge_adjacent_primitives)
    {
        CL_ERROR("half_edge_adjacent_primitives array already exists!\n");
        /* delete each element */
        /* delete the array itself */
    }
    
    /*
      malloc the half_edge_adjacent_primitives array and check that the malloc
      was successful
    */
    sil->half_edge_adjacent_primitives = (XGList**) CL_MALLOC(sil->num_half_edges * sizeof(XGList*));
    if (!sil->half_edge_adjacent_primitives)
    {
        CL_ERROR("couldn't allocate memory for half edge adjacent primitives array\n");
        return;   /* Batch 5: report, do not abort the host */
    }
    
    /* create a new list at each array element (QUIRK FIX A1;
     * original comment said "GList" - pre-port leftover) */
    for (i = 0; i < sil->num_half_edges; i++)
    {
        sil->half_edge_adjacent_primitives[i] = xg_list_default(xg_list_new());
    }
    
    /* now we should have our 3 arrays of linked lists:
     *      vertex_adjacent_half_edges
     *      half_edge_adjacent_vertices
     *      half_edge_adjacent_primitives  */

    XG_DEBUGPRINT("%s: created the 3 arrays.\n", __FUNCTION__);
    
    /* get a pointer to the topology */
    topology = sil->creator->fine_topology;
    
    /*
      create the half edge visited array and check that the malloc was
      successful
    */
    half_edge_visited = (bool*) CL_MALLOC(sizeof(bool) * topology->num_half_edges);
    if (!half_edge_visited)
    {
        CL_ERROR("couldn't allocate memory for half edge visited array\n");
        return;   /* Batch 5: report, do not abort the host */
    }
    
    /* set all half edges to unvisited */
    for (i = 0; i < topology->num_half_edges; i++)
    {
        half_edge_visited[i] = false;
    }
    
    /* iterate through each half edge in the model */
    for (i = 0; i < topology->num_half_edges; i++)
    {
        XGHalfEdge* half_edge;
	XGHalfEdge* half_edge_opposite;
        unsigned int v1_index;
	unsigned int v2_index;
        unsigned int p1_index;
	unsigned int p2_index;
	
        /* if this edge has already been visited, skip to the next edge */
        if (half_edge_visited[i] == true)
        {
            /* XG_DEBUGPRINT("\thalf edge %d is already visited, skipping.\n", h);*/
            continue;
        }
        
        /* get pointer to this half edge and its opposite */
        half_edge = &topology->half_edges[i];
        half_edge_opposite = &topology->half_edges[half_edge->opposite];

        /* get indices of the two vertices at the ends of this half edge*/
        v1_index = half_edge->end_vertex;
        v2_index = half_edge_opposite->end_vertex;

        /* get the indices of the two primitives adjacent to this half edge */
        p1_index = half_edge->left_face;
        p2_index = half_edge_opposite->left_face;
        
        /* XG_DEBUGPRINT("\thalf edge %d (opposite to %d) is adjacent to vertices %d and %d, and primitives %d and %d.\n",
                h, half_edge->opposite, v1_index, v2_index, p1_index, p2_index);*/
        
        /* add the two vertices to the half edges' adjacency lists */
        xg_list_add_item_end( sil->half_edge_adjacent_vertices[i], v1_index );
        xg_list_add_item_end( sil->half_edge_adjacent_vertices[ half_edge->opposite ], v2_index );

        /* add the half edge's index, and its opposite's index, to the vertices' adjacency list */
        xg_list_add_item_end( sil->vertex_adjacent_half_edges[v1_index], i);
        xg_list_add_item_end( sil->vertex_adjacent_half_edges[v1_index], half_edge->opposite);        
        /* and do the same for the second vertex */
        xg_list_add_item_end( sil->vertex_adjacent_half_edges[v2_index], i);
        xg_list_add_item_end( sil->vertex_adjacent_half_edges[v2_index], half_edge->opposite);        

        /* add the primitive indices to the half edge's primitive adjacency
         * lists. QUIRK FIX C2 (doc/XG-REVIEW.md): the original test was
         * "pN_index > 0", which both DROPPED face 0 from every adjacency
         * list and ADMITTED the (unsigned int)-1 boundary sentinel as a
         * bogus face index. Test against the sentinel explicitly. */
        if (p1_index != (unsigned int) -1)
        {
            xg_list_add_item_end( sil->half_edge_adjacent_primitives[i], p1_index);
            xg_list_add_item_end( sil->half_edge_adjacent_primitives[half_edge->opposite], p1_index);
        }
        if (p2_index != (unsigned int) -1)
        {
            xg_list_add_item_end( sil->half_edge_adjacent_primitives[i], p2_index);
            xg_list_add_item_end( sil->half_edge_adjacent_primitives[half_edge->opposite], p2_index);
        }
        
        /* set this half edge and its opposite to visited */
        half_edge_visited[i] = true;
        half_edge_visited[half_edge->opposite] = true;        
    }

    /* the visited array was local scratch; the original leaked it */
    free(half_edge_visited);
    half_edge_visited = NULL;

    /* now the XGSilhouette struct should have its vertex_adjacent_half_edges member
     * filled in as an array, where each element is a pointer to an XGlist,
     * and the items in each list are the indices of the half edges that the
     * vertex is adjacent to.
     *
     * the vertex_adjacent_half_edges should be an array of linked lists, one for
     * each half edge, and the items in the linked list are the indices of vertices
     * that are adjacent to that linked list. */
    
    CL_FUNCEXIT();
}

/*!
  /brief  Goes through the primitive set in the creator's fine topology's mesh.
  It fills in:
  <ul>
  <li>the number of primitives in the model (stored in the num_primitives attribute)</li>
  <li>the centroid of each primitive (stored in the primitive_centroids array)</li>
  <li>the normal of each primitive (stored in the primitive_normals array)</li>
  </ul>

  /params sil A pointer to an XGSilhouette that has its creator filled in.

  /note This function is called from within xg_silhouette_build().
 */
static void build_primitive_info(XGSilhouette* sil)
{
    unsigned int    i;
    unsigned int    p;
    CLprimitiveset* primset;
    XGTopology*     topology;
    CLnormal*       e1;
    CLnormal*       e2;
    
    CL_FUNCENTRY();
    
    /* check args */
    if (!sil)
    {
        printf("%s: received null XGSilhouette argument!\n", __FUNCTION__);
        return;   /* Batch 5: report, do not abort the host */
    }

    /* get a pointer to the primitive set */
    primset = sil->creator->fine_topology->mesh->primitivesets[0];
    if (!primset)
    {
        printf("%s: primitive set in fine topology's mesh is null.\n", __FUNCTION__);
        return;   /* Batch 5: report, do not abort the host */
    }
        
    /* check that primitives are triangles */
    if (primset->mode != GL_TRIANGLES)
    {
        printf("%s: the primitives in the primitive set must be of type GL_TRIANGLES.\n", __FUNCTION__);
        return;   /* Batch 5: report, do not abort the host */
    }
    
    /* get pointer to topology */
    topology = sil->creator->fine_topology;
    
    /* get the number primitives in the primitive set */
    sil->num_primitives = (int) floor( primset->num_indices / 3 );
    
    /* create the primitive facings array and check that malloc was successfull */
    sil->primitive_facings = (unsigned int*) CL_MALLOC(sizeof(unsigned int) * sil->num_primitives);
    if (!sil->primitive_facings)
    {
        printf("%s: couldn't allocate array to store primitive facings.\n", __FUNCTION__);
        return;   /* Batch 5: report, do not abort the host */
    }
    
    /* set the elements to unknown facingness */
    for (i = 0; i < sil->num_primitives; i++)
    {
        sil->primitive_facings[i] = XG_PRIMITIVE_FACING_UNKNOWN;
    }
    
    /*
      create the arrays to store the centroids and normals and check that
      mallocs were successful
    */
    sil->primitive_normals = (CLnormal*) CL_MALLOC(sizeof(CLnormal) * sil->num_primitives);
    sil->primitive_centroids = (CLvertex*) CL_MALLOC(sizeof(CLvertex) * sil->num_primitives);
    if (!sil->primitive_normals)
    {
        CL_ERROR("couldnt allocate array to store primitive normals\n");
        return;   /* Batch 5: report, do not abort the host */
    }
    if (!sil->primitive_centroids)
    {
	CL_ERROR("couldnt allocate array to store primitive centroids\n");
        return;   /* Batch 5: report, do not abort the host */
    }
    
    /* create the two edge vectors for the current primitive.
     * these will be re-filled for each primitive. */
    e1 = clDefaultNormal(clNewNormal());
    e2 = clDefaultNormal(clNewNormal());
    
    /* iterate through each primitive */
    for (p = 0; p < sil->num_primitives; p++)
    {
        int v1_index, v2_index, v3_index;
        CLvertex *v1, *v2, *v3;
        
        /* get the indices of the 3 vertices in the triangle */
        v1_index = primset->indices[p*3];
        v2_index = primset->indices[p*3+1];
        v3_index = primset->indices[p*3+2];

        /* get the 3 vertices of the triangle #p */
        v1 = &topology->mesh->vertices[ primset->indices[p*3]   ];
        v2 = &topology->mesh->vertices[ primset->indices[p*3+1] ];
        v3 = &topology->mesh->vertices[ primset->indices[p*3+2] ];

        /* work out centroid of triangle by averaging the 3 vertex positions */        
        cluSetVertex( &sil->primitive_centroids[p],
                (v1->x + v2->x + v3->x ) / 3.0f,
                (v1->y + v2->y + v3->y ) / 3.0f,
                (v1->z + v2->z + v3->z ) / 3.0f );

        /* work out normal of triangle by taking cross product of two of its edges. */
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
        /* calculate the normal from the cross product: e2 x e1
         * note that the order is important; using e1 x e2 would
         * cause the normal to be facing the wrong way. */
        cluNormalCrossProduct(&sil->primitive_normals[p], e1, e2);

        /* work out normal of triangle by averaging the 3 vertex normals */
        /*tri->normal = clNewNormal();
          tri->normal->i = (tri->n1->i + tri->n2->i + tri->n3->i ) / 3.0f;
          tri->normal->j = (tri->n1->j + tri->n2->j + tri->n3->j ) / 3.0f;
          tri->normal->k = (tri->n1->k + tri->n2->k + tri->n3->k ) / 3.0f;*/

        /* normalise the normal (just in case!) */
        cluNormalNormalise( &sil->primitive_normals[p] );
       
    }
   
    /* now the silhouette struct should have its primitive_centroids
     * and primitive_normals arrays filled. */
    
    CL_FUNCEXIT();
}

/*!
  /brief Creates a new XGSilhouette struct, and fills in all the static
  data that can be calculated from the XGmodel.

  /params The XGModel from which to build a XGSilhouette

  /returns A pointer to the newly created XGSilhouette struct.
*/
XGSilhouette* xg_silhouette_build(XGModel* xgmodel)
{
    XGSilhouette *sil;
    unsigned int i;

    CL_FUNCENTRY();
 
    /* check args */
    if (!xgmodel)
    {
	CL_ERROR("argument received is null\n");
        return NULL;   /* Batch 5: report, do not abort the host */
    }
    
    /* malloc a new silhouette struct instance */
    sil = xg_silhouette_default(xg_silhouette_new());
    
    /* set the creator, number of vertices, number of nodes, and number of half edges */
    sil->creator = xgmodel;
    sil->num_vertices = xgmodel->fine_topology->mesh->num_vertices;
    sil->num_nodes = xgmodel->merge_tree->num_nodes;
    sil->num_half_edges = xgmodel->fine_topology->num_half_edges;
    
    /* create the node visibilites array and initialise the elements to unknown visibility */
    sil->node_visibilities = (unsigned int*) CL_MALLOC(sizeof(unsigned int) * sil->num_nodes);
    if (!sil->node_visibilities)
    {
	/* OOM during build: report and fail the build (partial sil leaks - deliberate under OOM) */
	CL_ERROR("xg_silhouette_build() : ERROR : out of memory\n");
	return NULL;
    }
    for (i = 0; i < sil->num_nodes; i++)
    {
        sil->node_visibilities[i] = XG_VIS_UNKNOWN;
    }
    
    /* create the half edge visibilites array and initialise the elements to unknown visibility */
    sil->half_edge_visibilities = (unsigned int*) CL_MALLOC(sizeof(unsigned int) * sil->num_half_edges);
    if (!sil->half_edge_visibilities)
    {
	/* OOM during build: report and fail the build (partial sil leaks - deliberate under OOM) */
	CL_ERROR("xg_silhouette_build() : ERROR : out of memory\n");
	return NULL;
    }
    for (i = 0; i < sil->num_half_edges; i++)
    {
        sil->half_edge_visibilities[i] = XG_EDGE_VISIBILITY_UNKNOWN;
    }

    /* create a view cone */
    sil->view_cone = cluDefaultCone(cluNewCone());
    
    /* create node and edge visibility lists */
    sil->visible_nodes = NULL;
    sil->visible_edges = NULL;
    
    /* build up adjacency information */
    build_adjacency_info(sil);
    
    /* build up primitive normals and centroids arrays */
    build_primitive_info(sil);
    
    /*
      create the stack, which is used to hold nodes in depth-first search of
      the merge tree.  Make it big enough to hold all the nodes at once.
    */
    sil->stack = CreateStack(sil->num_nodes);
    
    CL_FUNCEXIT();

    /* return a pointer to the newly created silhouette struct instance */
    return sil;
}


/*!
  \brief Determine the visibility of a given XGNode according to the given viewpoint.

  \param node The node for which to check visibility.

  \param view_cone The viewpoint from which to check visibility.
  
  \returns The visibility of the XGNode encoded as one of the #define XG_VIS_* from xg.h
*/
static unsigned int node_visibility(XGNode* node, CLUcone* view_cone)
{
    CLnormal view_vector;   /* the vector from the viewpoint to the node */
    float    cos_gamma;     /* cosine of the angle between the view vector and the node's normal cone direction */
    float    gamma;         /* angle between the view vector and the node's normal cone direction */
    
    /* check node argument */
    if (!node)
    {
        CL_ERROR("received null node argument\n");
        return XG_VIS_UNKNOWN;   /* Batch 5: report, do not abort the host */
    }

    /* check node argument */
    if (!view_cone)
    {
        CL_ERROR("received null view cone\n");
        return XG_VIS_UNKNOWN;   /* Batch 5: report, do not abort the host */
    }
    
    /* compute the view vector */
    view_vector.i = node->normal_cone.origin.x - view_cone->origin.x;
    view_vector.j = node->normal_cone.origin.y - view_cone->origin.y;
    view_vector.k = node->normal_cone.origin.z - view_cone->origin.z;

    /* handle the special case when the view cone origin is the same as the node position...
     * In this case, just return not visible. */
    if (cluNormalMagnitude(&view_vector) == 0.0f)
    {
        printf("%s: warning: special case where viewing position is same as a node position has occured.\n", __FUNCTION__);
        return XG_VIS_INVISIBLE_NOT_SILHOUETTE;
    }
    
    /* normalise the view vector (i.e. make it unit length) */
    cluNormalNormalise (&view_vector);

    /* compute cosine of the angle between the view vector and the normal cone direction */
    cos_gamma = cluNormalDotProduct (&view_vector, &node->normal_cone.direction);

    /* make sure the dot product returned a value between -1 and 1 */
    if (cos_gamma < -1.0f)
    {
	cos_gamma = -1.0f;
    }
    if (cos_gamma > 1.0f)
    {
        cos_gamma = 1.0f;
    }

    /* compute gamma (the angle between the view vector and the normal cone direction) */
    gamma = CL_RAD2DEG (xg_acos (cos_gamma));

    XG_DEBUGPRINT("\tgamma = %.3f\n", gamma);
    
    /* if the angle from the node normal to the view vector is less than the node's
    normal cone's half angle, deem the node as visible. */
    /*if ( (gamma - 90.0f < node->normal_cone.half_angle)
    && (gamma - 90.0f > - node->normal_cone.half_angle) ) */

    /* if the normal cone spans both the front and back sides of the perpendicular
       to the view vector, mark the node as visible */
    if ((gamma + node->normal_cone.half_angle > 90.0f - 10.0f)
        && (gamma - node->normal_cone.half_angle < 90.0f + 10.0f))
    {
        return XG_VIS_VISIBLE;
    }
    else /* mark the node as not visible */
    {
        return XG_VIS_INVISIBLE_NOT_SILHOUETTE;
    }
}

/*!
  /brief Given the current viewpoint, this function traverses the merge
  tree to find which nodes may lie on the silhouette. Any nodes that possible
  make up the silhouette are added to the visible_nodes.

  /params sil The XGSilhouette to update.
*/
static void update_visible_nodes(XGSilhouette *sil)
{
    Stack*          stack           = NULL;     /* stack for DFS; convenience pointer */
    XGListLink*     iterator        = NULL;     /* iterator over merge tree nodes */
    unsigned int    i;                          /* loop variable */
    bool*           nodes_visited   = NULL;     /* which nodes have been visited */
    unsigned int    visit_count     = 0;
    
    CL_FUNCENTRY();

    /* check args */
    if (!sil)
    {
        CL_ERROR("recieved null XGSilhouette argument.\n");
        return;   /* Batch 5: report, do not abort the host */
    }

    /* mark all nodes as having unknown visibility */
    for (i = 0; i < sil->num_nodes; i++)
    {
        sil->node_visibilities[i] = XG_VIS_UNKNOWN;
    }
    /* clear the visible nodes list (QUIRK FIX A1: recreate it - the
     * GList-era idiom of adding to a NULL list aborts under XGList) */
    xg_list_delete(sil->visible_nodes);
    sil->visible_nodes = xg_list_default(xg_list_new());
    
    /* get a pointer to the stack in the silhouette struct */
    stack = sil->stack;
    /* check that the stack exists.
     * it should have been created in xgCreateSilhouette(). */
    if (!stack)
    {
        CL_ERROR("stack has not been initialised!\n");
        return;   /* Batch 5: report, do not abort the host */
    }

    /* create node_visited array and check that the malloc was successful */
    nodes_visited = (bool*) CL_MALLOC(sil->num_nodes * sizeof(bool));
    if (!nodes_visited)
    {
        CL_ERROR("couldn't malloc the nodes visited array\n");
        return;   /* Batch 5: report, do not abort the host */
    }
    
    /* set all nodes to unvisited */
    for (i = 0; i < sil->num_nodes; i++)
    {
        nodes_visited[i] = false;
    }
    
    /* add all the merge tree's root nodes to the stack */
    for (iterator = sil->creator->merge_tree->superroot_children->first ; iterator ; iterator = iterator->next)
    {
	StackPush(stack, iterator->item);
    }
    
    /* now we traverse the merge tree... */
    /* keep going until the stack is empty */
    while (!StackIsEmpty(stack))
    {
        unsigned int    node_index;
        XGNode*         node;
        unsigned int    visibility;
        
        /* pop the item off the top of stack */
        node_index = StackPop(stack);
        
        XG_DEBUGPRINT("\tcurrent node: %u (stack contains %u items)\n", node_index, StackNumItems(stack));
        
        /* if the node has already been visited, skip it */
        if (nodes_visited[node_index] == true)
        {
            XG_DEBUGPRINT("\t\tnode already visited, skipping.\n");
            continue;
        }
        
        /* mark node as visited */
        nodes_visited[node_index] = true;

        /* increment the nodes visited counter */
        ++ visit_count;
        
        /* get pointer to current node */
        node = &sil->creator->merge_tree->nodes[ node_index ];

        XG_DEBUGPRINT("\t\tnormal cone half angle is %.2f degrees.\n", node->normal_cone.half_angle);

        /* test visibility of current node */
        visibility = node_visibility(node, sil->view_cone);
        
        /* update the node visibilites array */
        sil->node_visibilities[node_index] = visibility;

        /* was the node deemed visible? */
        if (visibility == XG_VIS_VISIBLE)
        {
            /* the node is visible */
            XG_DEBUGPRINT("\t\tnode %u deemed visible.\n", node_index);

            /* is the node a leaf node? (QUIRK FIX A1 cluster: LEAFROOT
             * - a single-node tree - was not handled here and fell into
             * the internal branch, pushing its (-1) children indices onto
             * the stack; xg_model_get_highest_LOD tests both types) */
            if (node->type == XG_NODE_TYPE_LEAF
                || node->type == XG_NODE_TYPE_LEAFROOT)
            {
                /* the node is visible and is a leaf node */
                XG_DEBUGPRINT("\t\tnode is a leaf, adding to visible nodes list.\n");
                
                /* add the node to the list of visible nodes */
                xg_list_add_item_end( sil->visible_nodes, node_index );
            }
            else
            {
		/* add the child's index to the stack */
		StackPush(stack, node->children[0]);
		StackPush(stack, node->children[1]);
	    }
	    
        }
        else
        {
            /* the node is not visible */
            XG_DEBUGPRINT("\t\tnode %u deemed invisible.\n", node_index);

            /* mark it as invisible */
            sil->node_visibilities[node_index] = XG_VIS_INVISIBLE_NOT_SILHOUETTE;

            /* we don't need to descend down this subtree any farther */
        }
    }

    /* TODO: the following printf() should be a XG_DEBUGPRINT() */
    printf("%s: traversed %u of %u merge tree nodes (%.2f%% of nodes, %.2f%% of vertices)\n",
            __FUNCTION__, visit_count, sil->num_nodes,
            ((float)visit_count / (float)sil->num_nodes * 100.0f),
            ((float)visit_count / (float)sil->num_vertices * 100.0f) );
    
    /* delete the nodes visited array (QUIRK FIX B4: the free was
     * commented out; update_visible_nodes runs once per frame) */
    free(nodes_visited);
    nodes_visited = NULL;
    
    CL_FUNCEXIT();
}

/*!
  \brief Looks at the given half edge and determines whether it lies on the
  silhouette of the model or not.  Returns one of:
  <ul>
  <li>XG_EDGE_VISIBLITY_VISIBLE</li>
  <li>XG_EDGE_VISIBILITY_NOT_VISIBLE</li>
  </ul>

  \todo Long function.

  \note Internal function called from update_visible_edges()
*/
/* C8 (session 21): the two 20-line facing blocks in edge_visibility()
 * were character-identical twins (verified no drift before merging);
 * extracted so future edits cannot desync them.
 * dot >= 0 with viewvect = centroid - viewpoint is the SAME predicate
 * as the textbook eye - centroid / dot > 0 formulation, not inverted
 * (the review's sign claim was wrong). */
static unsigned int primitive_facing(const XGSilhouette* sil, unsigned int prim_index)
{
    CLnormal viewvect;

    if (sil->primitive_facings[prim_index] != XG_PRIMITIVE_FACING_UNKNOWN)
    {
        return sil->primitive_facings[prim_index];
    }

    XG_DEBUGPRINT("\t\t\tFacingness of primitive %u is unknown, testing...\n", prim_index);

    /* get the view vector to the primitive */
    viewvect.i = sil->primitive_centroids[prim_index].x - sil->view_cone->origin.x;
    viewvect.j = sil->primitive_centroids[prim_index].y - sil->view_cone->origin.y;
    viewvect.k = sil->primitive_centroids[prim_index].z - sil->view_cone->origin.z;

    /* front or back facing? */
    if (cluNormalDotProduct(&viewvect, &sil->primitive_normals[prim_index]) >= 0)
    {
        sil->primitive_facings[prim_index] = XG_PRIMITIVE_FACING_BACK;
    }
    else
    {
        sil->primitive_facings[prim_index] = XG_PRIMITIVE_FACING_FRONT;
    }

    return sil->primitive_facings[prim_index];
}

static unsigned int edge_visibility(const XGSilhouette *sil, unsigned int half_edge_index)
{    
    XGHalfEdge*  half_edge;
    XGHalfEdge*  half_edge_opposite;
    unsigned int prim1_index;
    unsigned int prim2_index;

    /* get a pointer to the half edge and its opposite */
    half_edge = &sil->creator->fine_topology->half_edges[ half_edge_index ];
    half_edge_opposite = &sil->creator->fine_topology->half_edges[ half_edge->opposite ];

    XG_DEBUGPRINT("\t\tTesting whether half edge %u lies on the silhouette.\n", half_edge_index);
    
    /* if the edge is a border edge, deem it as a silhouette edge */
    if (half_edge->boundary == true)
    {
        XG_DEBUGPRINT("\t\t\tHalf edge %u is a boundary edge, returning as visible.\n", half_edge_index);
        return XG_EDGE_VISIBILITY_SILHOUETTE;
    }

    /* get the indices of the two primitives */
    prim1_index = half_edge->left_face;
    prim2_index = half_edge_opposite->left_face;

    /* QUIRK FIX B5 (doc/XG-REVIEW.md): a non-boundary half edge whose
     * OPPOSITE is the boundary ghost has prim2_index == (unsigned int)-1;
     * indexing primitive_facings[prim2_index] below read AND wrote one
     * element before the array. A ghost neighbour means the geometric
     * edge is on the boundary, i.e. a silhouette. */
    if (half_edge_opposite->boundary == true
        || prim2_index == (unsigned int) -1)
    {
        XG_DEBUGPRINT("\t\t\tHalf edge %u has a boundary-ghost opposite, returning as visible.\n", half_edge_index);
        return XG_EDGE_VISIBILITY_SILHOUETTE;
    }

    XG_DEBUGPRINT("\t\tAdjacent to primitives %u and %u.\n", prim1_index, prim2_index);
   
    /* if the facingness of primitive #1 is unknown, compute it now. */
    primitive_facing(sil, prim1_index);

    /* if the facingness of primitive #2 is unknown, compute it now. */
    primitive_facing(sil, prim2_index);

    
    /* the next few lines are just debugging info */
    
    if (sil->primitive_facings[prim1_index] == XG_PRIMITIVE_FACING_FRONT)
    {
        XG_DEBUGPRINT("\t\t\tLeft face (%u) is front facing.\n", prim1_index);
    }
    else if (sil->primitive_facings[prim1_index] == XG_PRIMITIVE_FACING_BACK)
    {
        XG_DEBUGPRINT("\t\t\tLeft face (%u) is back facing.\n", prim1_index);
    }
    else
    {
        XG_DEBUGPRINT("\t\t\tLeft face (%u) is unknown facing.\n", prim1_index);
    }
        
    if (sil->primitive_facings[prim2_index] == XG_PRIMITIVE_FACING_FRONT)
    {
        XG_DEBUGPRINT("\t\t\tRight face (%u) is front facing.\n", prim2_index);
    }
    else if (sil->primitive_facings[prim2_index] == XG_PRIMITIVE_FACING_BACK)
    {
        XG_DEBUGPRINT("\t\t\tRight face (%u) is back facing.\n", prim2_index);
    }
    else
    {
        XG_DEBUGPRINT("\t\t\tRight face (%u) is unknown facing.\n", prim2_index);
    }
    
    /* Now check the front or back facingness of the two primitives.
     * If both primitives were front or back facing, the edge does not lie on
     * the silhouette.  If one was front facing and the other back facing,
     * the edge does lie on the silhouette. */
    if ( (sil->primitive_facings[prim1_index] == XG_PRIMITIVE_FACING_FRONT
                && sil->primitive_facings[prim2_index] == XG_PRIMITIVE_FACING_BACK)
            || (sil->primitive_facings[prim1_index] == XG_PRIMITIVE_FACING_BACK
                && sil->primitive_facings[prim2_index] == XG_PRIMITIVE_FACING_FRONT) )
    {
        /* One primitive is front facing and one is back facing;
         * Edge lies on the silhouette. */
        XG_DEBUGPRINT("\t\tHalf edge %u is on the silhouette.\n", half_edge_index);
        return XG_EDGE_VISIBILITY_SILHOUETTE;
    };
    
    /* Both primitives were front facing or both were front facing.
     * Edge does not lie on silhouette. */
    XG_DEBUGPRINT("\t\tHalf edge %u is not on the silhouette.\n", half_edge_index);
    return XG_EDGE_VISIBILITY_NOT_SILHOUETTE;
}




/*!
  \brief 
 
  \note Called from within xg_silhouette_refine() after update_visible_nodes().
  \note Assumes that the current sil->visible_nodes has just been filled in.

  \todo Docs. Comment. Cleanup.
*/
static void update_visible_edges(XGSilhouette *sil)
{
    XGListLink*  node_iterator;
    unsigned int i;
    unsigned int edge_visit_count;
        
    CL_FUNCENTRY();

    /* zero the edge_visit_count */
    edge_visit_count = 0;
    
    /* now the visible_nodes should contain the indices of each node that is visible */

    /* clear the sil->visible_list and intialise the sil->half_edge_visibilites array */
    for (i = 0; i < sil->num_half_edges; i++)
    {
        sil->half_edge_visibilities[i] = XG_EDGE_VISIBILITY_UNKNOWN;
    }
    
    /* clear the visible edges list (QUIRK FIX A1: recreate, don't NULL) */
    xg_list_delete(sil->visible_edges);
    sil->visible_edges = xg_list_default(xg_list_new());

    /* set the elements of the primitive facing array to unknown */
    for (i = 0; i < sil->num_primitives; i++)
    {
        sil->primitive_facings[i] = XG_PRIMITIVE_FACING_UNKNOWN;
    }
    
    /*!
      \todo : for each node, check adjacent edges and add to visible_edges.
      remember which edges have been checked to prevent rechecking the same edge.
      (precompute the normals of each triangle and store these in the XGSilhouette).
    */
    XG_DEBUGPRINT("iterating over %u nodes in visible nodes list\n", sil->visible_nodes->length);
    
    /* iterate over each node in the visible_nodes */
    for (node_iterator = sil->visible_nodes->first ; node_iterator ; node_iterator = node_iterator->next)
    {
        unsigned int node_index;
        unsigned int vertex_index;
        XGNode*      node;
        XGList*      adj_edges_list;
        XGListLink*  adj_edge_iterator;

        /* get current node's index */
        node_index = node_iterator->item;

        XG_DEBUGPRINT("\tat node %u.\n", node_index);

        /* get pointer to current node */
        node = &sil->creator->merge_tree->nodes[ node_index ];
        
        /* get the index of the vertex represented by the current node */
        vertex_index = node->vertex_index;
        
        /* get a pointer to the list of half edges adjacent to this node */
        adj_edges_list = sil->vertex_adjacent_half_edges[vertex_index];

        /* create an iterator over the list of adjacent half edges */
        for (adj_edge_iterator = adj_edges_list->first ; adj_edge_iterator ; adj_edge_iterator = adj_edge_iterator->next)
        {
            unsigned int half_edge_index;
            unsigned int half_edge_opposite_index;
            unsigned int visibility;
	    
            /* get the index of the current half edge */
            half_edge_index = adj_edge_iterator->item;
            /* get the index of the current half edge's opposite */
            half_edge_opposite_index = sil->creator->fine_topology->half_edges[ half_edge_index ].opposite;

            XG_DEBUGPRINT("\t\tadjacent to half edges %u and %u.\n", half_edge_index, half_edge_opposite_index);
            
            /* if we don't already know the visibility of this edge,
             * compute it now. */
            if (sil->half_edge_visibilities[ half_edge_index ] == XG_EDGE_VISIBILITY_UNKNOWN)
            {
                XG_DEBUGPRINT("\t\tvisibility of edge %u is unknown, testing...\n", half_edge_index);
                
                /* increment the edge visit counter */
                ++ edge_visit_count;
                
                /* test the edge to see if it lies on the silhouette */
                visibility = edge_visibility(sil, half_edge_index);
                
                /* update the edge visibility array */
                sil->half_edge_visibilities[half_edge_index] = visibility;
                sil->half_edge_visibilities[half_edge_opposite_index] = visibility;

                /* if the edge was deemed on the silhouette, add its index to the list */
                if (visibility == XG_EDGE_VISIBILITY_SILHOUETTE)
                {
                    XG_DEBUGPRINT("\t\tedge deemed visible, adding to visible edges list.\n");
                    xg_list_add_item_end( sil->visible_edges, half_edge_index );
                }
                else
                {
                    XG_DEBUGPRINT("\t\tedge deemed invisible.\n");
                }
            }
        }
    }
    
    XG_DEBUGPRINT("finished examining visible nodes. Visible edges list contains %u edges.\n",
		  sil->visible_edges->length);
    
    XG_DEBUGPRINT("tested %u of %u half edges (%.2f%%)\n",
		  edge_visit_count,
		  sil->num_half_edges,
		  ((float)edge_visit_count / (float)sil->num_half_edges * 100.0f) );
    
    CL_FUNCEXIT();
}

/* 
   /brief Finds the edges that comprise the silhouette from the current viewpoint
   
   /params sil The XGSilhouette to refine.

   /note Usually called every frame by the application program

   /todo XGSilhouette should probably not have a viewpoint inside it, it probably should just use an XGView.
*/
void xg_silhouette_refine(XGSilhouette* sil)
{
    CL_FUNCENTRY();
    
    /*
      \todo this would be the place to perform a bounding sphere check. Check
      whether the view cone intersects the bounding sphere of the model. If
      there is no intersection, just return.
    */
    
    /* find which nodes *may* lie on the silhouette and store in sil->visible_nodes. */
    update_visible_nodes(sil);

    /* check each edge adjacent to these vertices
     * to see if it actually does lie on the silhouette */
    update_visible_edges(sil);
    
    CL_FUNCEXIT();
}

/* xg_silhouette_get_mesh(): modifies the mesh parameter so that it
 * contains a pointer to the mesh vertices, and a primitive set containing
 * GL_LINES which make up the current silhouette of the model.  The mesh
 * parameter should already be created with clDefaultMesh( clNewMesh() ).
 *
 * WARNING (unchanged behaviour, documented): this function ALIASES the
 * model's vertex array into mesh->vertices. The mesh does not own those
 * vertices: do not let clClearMesh/clDeleteMesh free them while the
 * owning XGModel is still expected to use them. */
void xg_silhouette_get_mesh(XGSilhouette* sil, CLmesh* mesh)
{
    XGListLink*  iterator;
    unsigned int indice_count;
    
    /* check XGSilhouette argument */
    if (!sil)
    {
        CL_ERROR("received null XGSilhouette argument\n");
        return;   /* Batch 5: report, do not abort the host */
    }

    /* check mesh argument */
    if (!mesh)
    {
        CL_ERROR("received null CLmesh argument\n");
        return;   /* Batch 5: report, do not abort the host */
    }

    /* set the mesh's vertices pointer to point to the models verts */
    mesh->num_vertices = sil->creator->fine_topology->mesh->num_vertices;
    mesh->vertices = sil->creator->fine_topology->mesh->vertices;

    /* if the mesh's array of primitive sets doesn't already exist, create it now */
    if (mesh->num_primitivesets < 1 || !mesh->primitivesets)
    {
        /*
	  create the arrray of pointers to primitive sets;
	  it only needs to hold 1 single primitive set
	  check that the malloc was successful
	*/
        mesh->primitivesets = (CLprimitiveset**) CL_MALLOC(sizeof(CLprimitiveset*) * 1);
        if (!mesh->primitivesets)
        {
            CL_ERROR("couldn't allocate memory for mesh's array of primitive sets\n");
            return;   /* Batch 5: report, do not abort the host */
        }
	
        /* set the 1st element of the array to NULL */
        mesh->primitivesets[0] = NULL;
        /* set the number of primitive sets in the mesh */
        mesh->num_primitivesets = 1;
    }

    /* if the primitive set #0 already exists, delete it now */
    if (mesh->primitivesets[0])
    {
        clDeletePrimitiveSet(mesh->primitivesets[0]);
    }
   
    /* (re)create primitive set #0 */
    mesh->primitivesets[0] = clDefaultPrimitiveSet(clNewPrimitiveSet());

    /* set the primitivesets mode and number of indices */
    mesh->primitivesets[0]->mode = GL_LINES;
    mesh->primitivesets[0]->num_indices = sil->visible_edges->length * 2;

    /*
      create the primitive set's indices array and check that the malloc was
      successful
    */
    mesh->primitivesets[0]->indices = (unsigned int*) CL_MALLOC(mesh->primitivesets[0]->num_indices * sizeof(unsigned int));
    if (!mesh->primitivesets[0]->indices)
    {
	CL_ERROR("couldn't allocate memory for the mesh's primitive set's indices array\n");
        return;   /* Batch 5: report, do not abort the host */
    }

    /* set the number of indices that have been added to 0 */
    indice_count = 0;
    
    /* iterate through all the silhouette edges */
    for (iterator = sil->visible_edges->first ; iterator ; iterator = iterator->next)
    {
        unsigned int half_edge_index;
        XGHalfEdge*  half_edge;
	XGHalfEdge*  half_edge_opposite;
        unsigned int v1_index;
	unsigned int v2_index;

        /* get index of current half edge */
        half_edge_index = iterator->item;
        
        /* get pointer to this half edge and its opposite */
        half_edge           = &sil->creator->fine_topology->half_edges[half_edge_index];
        half_edge_opposite  = &sil->creator->fine_topology->half_edges[ half_edge->opposite ];

        /* get indices of the two vertices at the ends of this half edge*/
        v1_index = half_edge->end_vertex;
        v2_index = half_edge_opposite->end_vertex;

        /* add the two vertex indices to the primitive set*/
        mesh->primitivesets[0]->indices[ indice_count++ ] = v1_index;
        mesh->primitivesets[0]->indices[ indice_count++ ] = v2_index;
    }

    /* check to see that we added the right number of indices to the
     * primitive set */
    if (mesh->primitivesets[0]->num_indices != indice_count)
    {
        printf("%s() : WARNING : primitive set is of size %u but only added %u indices.\n",
	       __FUNCTION__, (unsigned int) mesh->primitivesets[0]->num_indices, indice_count); 
    }
    
}


void xg_silhouette_set_view_position(XGSilhouette* sil, const CLvertex* pos)
{
    /* check silhouette struct args */
    if (!sil)
    {
        printf("%s: received null XGSilhouette argument.\n", __FUNCTION__);
        return;   /* Batch 5: report, do not abort the host */
    }

    /* check position argument s*/
    if (!pos)
    {
        printf("%s: warning: received null position argument.\n", __FUNCTION__);
    }

    /* copy vertex to view cone origin */
    clCopyVertex(&sil->view_cone->origin, pos);
}

void xg_silhouette_set_view_direction(XGSilhouette* sil, const CLnormal* dir)
{
    /* check silhouette struct args */
    if (!sil)
    {
        printf("%s: received null XGSilhouette argument.\n", __FUNCTION__);
        return;   /* Batch 5: report, do not abort the host */
    }

    /* check direction argument s*/
    if (!dir)
    {
        printf("%s: warning: received null direction argument.\n", __FUNCTION__);
    }

    /* copy direction to view cone direction */
    clCopyNormal(&sil->view_cone->direction, dir);
}

void xg_silhouette_set_view_half_angle(XGSilhouette *sil, float half_angle)
{
    /* check silhouette struct args */
    if (!sil)
    {
        printf("%s: received null XGSilhouette argument.\n", __FUNCTION__);
        return;   /* Batch 5: report, do not abort the host */
    }

    /* check half angle, warn if value seems weird */
    if (half_angle < 0.0f || half_angle > 180.0f)
    {
        printf("%s: warning: half angle specified as %.2f degrees.\n", __FUNCTION__, half_angle);
    }

    /* set view cone half angle */
    sil->view_cone->half_angle = half_angle;
}

/*
  Deprecated camelCase entry points (P4, doc/FIX-PLAN.md).

  These stale pre-snake_case names were the only implementations while
  xg.h declared the snake_case ones - declared nowhere, defined nowhere
  the header knew about. The real code now lives in the snake_case
  functions; these forwarding wrappers remain for any out-of-tree caller.
*/
void xgSilhouetteGetMesh(XGSilhouette* sil, CLmesh* mesh)
{
    xg_silhouette_get_mesh(sil, mesh);
}

void xgSilhouetteSetViewPosition(XGSilhouette* sil, const CLvertex* pos)
{
    xg_silhouette_set_view_position(sil, pos);
}

void xgSilhouetteSetViewDirection(XGSilhouette* sil, const CLnormal* dir)
{
    xg_silhouette_set_view_direction(sil, dir);
}

void xgSilhouetteSetViewHalfAngle(XGSilhouette* sil, float half_angle)
{
    xg_silhouette_set_view_half_angle(sil, half_angle);
}
