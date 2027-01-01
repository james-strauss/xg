#include <xg.h>

#define EDGE_UNKNOWN 0
#define EDGE_NOT_SILHOUETTE 1
#define EDGE_SILHOUETTE 2

CLlight*          light;

XGModel*          occluder_xgmodel;
XGLod*            occluder_xglod;

FILE*             in_file = NULL;

unsigned int      num_edges;
unsigned int*     silhouette_edges;

unsigned int      num_triangles;
CLnormal*         triangle_normals;
CLvertex*         triangle_centroids;

unsigned int      num_angles = 360;
unsigned int      angle = 0;

unsigned int*     refine_times;
unsigned int*     update_times;       
unsigned int*     update_counts;

/*!
  \brief Determine whether a given triangle is facing toward the light source.
*/
static bool is_facing_light(unsigned int triangle_index)
{
    float    cos_gamma;
    float    gamma;
    CLnormal light_vector;

    /* check input */
    //    assert(triangle_index < topology->mesh->primitivesets[0]->num_indices / 3);

    /* calculate light vector */
    cluNormalDifference(&light_vector, &triangle_centroids[triangle_index], (CLvertex*) light->position);    

    /* get the angle (gamma) between the light vector this triangle normal */
    cos_gamma = cluNormalDotProduct(&light_vector, &triangle_normals[triangle_index]);
    gamma = CL_RAD2DEG(acos(cos_gamma));
    
#if 0
    printf("%s() : triangle %u gamma = %f\n",
	   __FUNCTION__,
	   triangle_index,
	   gamma);
#endif
    
    return (gamma < 90.0);
}

/*!
  \brief Determine whether a given edge is on the silhouette. This occurs
  when ONLY ONE of the 2 adjacent polygons is facing toward the light source.
*/
static unsigned int is_silhouette_edge(XGTopology* topology, XGHalfEdge* half_edge)
{
    unsigned int triangle0_index;
    unsigned int triangle1_index;

    unsigned int triangle0_facing;
    unsigned int triangle1_facing;

    /*
      check for half_edges with no left_face, or half_edges with opposites
      that have no left_face
    */
    if (half_edge->left_face == (unsigned int) -1)
    {
	/* printf("half_edge->left_face == -1\n"); */
	return EDGE_NOT_SILHOUETTE;
    }
    
    if (topology->half_edges[half_edge->opposite].left_face == (unsigned int) -1)
    {
	/* printf("half_edge->opposite->left_face == -1\n"); */
	return EDGE_NOT_SILHOUETTE;
    }
        
    /*
      get the indices of the two triangles adjacent to this half_edge
    */
    triangle0_index = half_edge->left_face;
    triangle1_index = topology->half_edges[half_edge->opposite].left_face;

    /*
      check each of the triangles for facing with respect to the light
      position
    */
    triangle0_facing = is_facing_light(triangle0_index);
    triangle1_facing = is_facing_light(triangle1_index);

    /*
      if ONLY ONE of the triangles is facing, then return true, else false
    */
    if (triangle0_facing)
    {
	if (triangle1_facing)
	{
	    return EDGE_NOT_SILHOUETTE;
	}
	else
	{
	    return EDGE_SILHOUETTE;
	}
    }
    else
    {
	if (triangle1_facing)
	{
	    return EDGE_SILHOUETTE;
	}
	else
	{
	    return EDGE_NOT_SILHOUETTE;
	}
    }
}

/*!
  \brief Uses XG functions to refine the occluder in order to produce a
  silhouette LOD with respect to the current light source.
*/
static void refine_xglod(unsigned int angle)
{
    XGView*            silhouette_view;
    XGInstrumentation* ins;
    
    unsigned int       start_time;
    unsigned int       end_time;
    unsigned int       elapsed_time;

    /* get start time */
    start_time = glutGet(GLUT_ELAPSED_TIME);

    /* create the XGView */
    silhouette_view = xg_view_silhouette_setup(xg_view_new());
    
    /* setup the XGView */
    silhouette_view->xg_view_set_position((CLvertex*) light->position);

    /* create a XGInstrumentation */
    ins = xg_instrumentation_default(xg_instrumentation_new());
    
#if 0
    xg_lod_print_summary(occluder_xglod);
#endif

    /* refine the lod */
    xg_lod_refine(occluder_xglod, silhouette_view, ins);

#if 0
    xg_lod_print_summary(occluder_xglod);
#endif

    /* get end time */
    end_time = glutGet(GLUT_ELAPSED_TIME);

    /* calc elapsed time */
    elapsed_time = end_time - start_time;

#if 0
    /* debug print */
    printf("%u %u\n",
	   angle,
	   elapsed_time);
#endif

    refine_times[angle] = elapsed_time;
}

/*!
  \brief Take the current xglod for the occluder object and check each
  half_edge to see if it is on the silhouette.
*/
static unsigned int update_silhouette(unsigned int angle)
{
    unsigned int i;
    unsigned int opposite_edge_index;

    unsigned int count = 0;
    unsigned int known_count = 0;
    unsigned int collapsed_count = 0;
    
    unsigned int start_time;
    unsigned int end_time;
    unsigned int elapsed_time;

    XGTopology* topology;

    /* assign correct topology */
    topology = occluder_xglod->topology;
    
    /* get start time */
    start_time = glutGet(GLUT_ELAPSED_TIME);

    /* initialise the silhouette edges to unknown */
    for (i = 0 ; i < num_edges ; i++)
    {
	silhouette_edges[i] = EDGE_UNKNOWN;
    }

    /* determine silhouette status */
    for (i = 0 ; i < num_edges ; i++)
    {
	/* skip if edge is collapsed */
	if (topology->half_edges[i].collapsed)
	{
	    collapsed_count++;
	    continue;
	}

	/* skip if silhouette already known for this edge */
	if (silhouette_edges[i] != EDGE_UNKNOWN)
	{
	    known_count++;
	    continue;
	}
	
	/* otherwise, determine silhouette */
	silhouette_edges[i] = is_silhouette_edge(topology,
						 &topology->half_edges[i]);
	
	/*
	  if edge is silhouette, the opposite doesnt need to be
	  if edge is NOT silhouette, the opposite isnt either
	 */
	opposite_edge_index = topology->half_edges[i].opposite;
	silhouette_edges[opposite_edge_index] = EDGE_NOT_SILHOUETTE;
	
	/* count the silhouettes */
	if (silhouette_edges[i] == EDGE_SILHOUETTE)
	{
	    count++;
	    silhouette_edges[opposite_edge_index] = EDGE_SILHOUETTE;
	}
    }

    /* get end time */
    end_time = glutGet(GLUT_ELAPSED_TIME);

    /* calc elapsed time */
    elapsed_time = end_time - start_time;

#if 0
    /* debug print */
    printf("%u of %u edges are silhouette, %u known, %u collapsed, determined in %ums, (%fms/edge)\n",
	   count,
	   num_edges,
	   known_count,
	   collapsed_count,
	   elapsed_time,
	   (float) elapsed_time / num_edges);
#endif

#if 0
    printf("%u %u %u\n",
	   angle,
	   count,
	   elapsed_time);
#endif    

    update_counts[angle] = count;
    update_times[angle] = elapsed_time;

    return count;
}

/*!
  \brief Call once function to generate the initial array for storing silhouette flags
*/
static void create_silhouette_edge_array(void)
{
    num_edges = occluder_xglod->topology->num_half_edges;
    silhouette_edges = (unsigned int*) calloc (num_edges, sizeof(unsigned int));
}

/*!
  \brief Given 3 vertices, find the centroid of these vertices.
*/
static void set_triangle_centroid(CLvertex* centroid, CLvertex* v0, CLvertex* v1, CLvertex* v2)
{
    centroid->x = (v0->x + v1->x + v2->x) / 3.0f;
    centroid->y = (v0->y + v1->y + v2->y) / 3.0f;
    centroid->z = (v0->z + v1->z + v2->z) / 3.0f;
}

static void calculate_normals_and_centroids(XGTopology* topology)
{
    unsigned int i;

    unsigned int v0_index;
    unsigned int v1_index;
    unsigned int v2_index;

    num_triangles = topology->mesh->primitivesets[0]->num_indices / 3;
    triangle_normals =   (CLnormal*) malloc (num_triangles * sizeof(CLnormal));
    triangle_centroids = (CLvertex*) malloc (num_triangles * sizeof(CLvertex));

    for (i = 0 ; i < num_triangles ; i++)
    {
	/* get the indices of the three vertices in this triangle */
	v0_index = topology->mesh->primitivesets[0]->indices[3 * i];
	v1_index = topology->mesh->primitivesets[0]->indices[3 * i + 1];
	v2_index = topology->mesh->primitivesets[0]->indices[3 * i + 2];
	
	/* calculate triangle centroid */
	set_triangle_centroid(&triangle_centroids[i],
			      &topology->mesh->vertices[v0_index],
			      &topology->mesh->vertices[v1_index],
			      &topology->mesh->vertices[v2_index]);
	
	/* calculate triangle normal */
	cluSetNormalTriangle(&triangle_normals[i],
			     &topology->mesh->vertices[v0_index],
			     &topology->mesh->vertices[v1_index],
			     &topology->mesh->vertices[v2_index]);    
    }
}

static void init(void)
{
    /* setup the lights */
    printf("setup lights\n");
    light = cluSetLightSubtle(clDefaultLight(clNewLight()));
    light->position[0] = 0.0f;
    light->position[1] = 0.0f;
    light->position[2] = 1.0f;
    
    /* read occluder xgmodel */
    printf("read occluder_xgmodel\n");
    occluder_xgmodel = xg_model_default(xg_model_new());
    in_file = fopen(xg_params_input_filename(), "r");
    
    if (in_file)
    {
	xg_model_read(occluder_xgmodel, in_file);
        fclose(in_file);
    }
    else
    {
	CL_ERROR("Cant open file %s\n", xg_params_input_filename());
	exit(1);
    }

#if 1
    /* test occluder xgmodel */
    printf("test occluder_xgmodel\n");
    if (!xg_model_test(occluder_xgmodel))
    {
	CL_ERROR("occluder xgmodel test fail\n");
	exit(1);
    }
#endif    

    /* get occluder highest xglod */
    printf("get occluder_xglod\n");
    occluder_xglod = xg_model_get_highest_LOD(occluder_xgmodel);
    
#if 1
    /* test occluder xglod */
    if (!xg_lod_test(occluder_xglod))
    {
	CL_ERROR("occluder xglod test fail\n");
	exit(1);
    }
#endif

    /* create triangle normals array */
    printf("calculate normals and centroids\n");
    calculate_normals_and_centroids(occluder_xglod->topology);
    
    /* create a boolean array to store silhouette edge flags */
    printf("create silhouette edge array\n");
    create_silhouette_edge_array();

#if 0
    /* refine the silhouette LOD */
    printf("refine SLOD\n");
    refine_xglod();
#endif

#if 0
    /* update the silhouette */
    printf("update silhouette\n");
    update_silhouette(0);
#endif

    /* create refine_times and update_times arrays */
    printf("create arrays\n");
    refine_times = (unsigned int*) malloc (num_angles * sizeof(unsigned int));
    update_times = (unsigned int*) malloc (num_angles * sizeof(unsigned int));
    update_counts = (unsigned int*) malloc (num_angles * sizeof(unsigned int));
}

int main(int argc, char** argv)
{
    xg_params_handler(argc, argv, "xgsilhouette", GL_TRUE, GL_FALSE);

    init();

#if 1
    printf("XY\n");
    
    for (angle = 0 ; angle < 360 ; angle++)
    {
	/* create a camera position */
	light->position[0] = sin(CL_DEG2RAD(angle));
	light->position[1] = cos(CL_DEG2RAD(angle));
	light->position[2] = 0.0f;
	
	/* refine xglod */
	refine_xglod(angle);

	/* update silhouette */
	update_silhouette(angle);
    }
#endif    

#if 0
    printf("XZ\n");
    
    for (angle = 0 ; angle < 360 ; angle++)
    {
	/* create a camera position */
	light->position[0] = sin(CL_DEG2RAD(angle));
	light->position[1] = 0.0f;
	light->position[2] = cos(CL_DEG2RAD(angle));
	
	/* refine xglod */
	refine_xglod(angle);

	/* update silhouette */
	update_silhouette(angle);
    }
#endif

#if 0
    printf("YZ\n");
    
    for (angle = 0 ; angle < 360 ; angle++)
    {
	/* create a camera position */
	light->position[0] = 0.0f;
	light->position[1] = sin(CL_DEG2RAD(angle));
	light->position[2] = cos(CL_DEG2RAD(angle));
	
	/* refine xglod */
	refine_xglod(angle);

	/* update silhouette */
	update_silhouette(angle);
    }
#endif

    /* calc stats */
    
    printf("refine_times\n");
    xg_instrumentation_calc_stats(num_angles, refine_times);

    printf("update_times\n");
    xg_instrumentation_calc_stats(num_angles, update_times);

    printf("update_counts\n");
    xg_instrumentation_calc_stats(num_angles, update_counts);

    return 0;
}
