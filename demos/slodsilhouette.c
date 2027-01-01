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

unsigned int      num_angles = 360;
unsigned int      angle = 0;

unsigned int*     refine_times;
unsigned int*     update_times;       
unsigned int*     update_counts;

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

    /* tally collapsed half edges (reported statistic only) */
    for (i = 0 ; i < num_edges ; i++)
    {
	if (topology->half_edges[i].collapsed)
	{
	    collapsed_count++;
	}
    }

    /* Determine silhouette status via the library utility (P4.5,
       doc/FIX-PLAN.md): the demo's private is_silhouette_edge() code,
       lifted verbatim into xg_topology_silhouette_edges(). known_count
       stays 0: the utility computes every pair fresh, exactly like the
       old per-frame loop did after its EDGE_UNKNOWN reset. */
    {
	CLvertex       viewpoint;
	unsigned char* scratch;
	unsigned int   n = topology->num_half_edges;

	viewpoint.x = light->position[0];
	viewpoint.y = light->position[1];
	viewpoint.z = light->position[2];

	scratch = (unsigned char*) malloc(n * sizeof(unsigned char));

	count = xg_topology_silhouette_edges(topology, &viewpoint, scratch);

	/* map the utility's 1/0 result onto this demo's EDGE_* codes */
	for (i = 0 ; i < num_edges && i < n ; i++)
	{
	    silhouette_edges[i] = scratch[i] ? EDGE_SILHOUETTE : EDGE_NOT_SILHOUETTE;
	}

	free(scratch);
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
