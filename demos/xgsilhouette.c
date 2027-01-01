/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : Find an render the silhouette for a given XGModel with
  respect to a viewpoint at (0, 0, 1)
*/

#include <xg.h>

#define EDGE_UNKNOWN 0
#define EDGE_NOT_SILHOUETTE 1
#define EDGE_SILHOUETTE 2

CLlight*          light;
CLcontext*        context;

//CLmodel*          occluder_model;

XGModel*          occluder_xgmodel;
XGLod*            occluder_xglod;

FILE*             in_file = NULL;

CLvertex          occluder_offset;

unsigned int      num_edges;
unsigned int*     silhouette_edges;

unsigned int      frame = 0;
unsigned int      new_time = 0;
unsigned int      old_time = 0;
float             fps = 0.0f;

bool              use_slod = false;

unsigned int      persistent_angle = 0;

bool              draw_light = true;

/*!
  \brief Uses XG functions to refine the occluder in order to produce a
  silhouette LOD with respect to the current light source.
*/
static void refine_xglod(unsigned int angle)
{
    XGView*            silhouette_view;
    XGInstrumentation* ins;
    
    struct timeval*    start_time;
    struct timeval*    end_time;
    unsigned int       elapsed_time;

    /* get start time */
    start_time = xg_instrumentation_get_time();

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
    end_time = xg_instrumentation_get_time();

    /* calc elapsed time */
    elapsed_time = xg_instrumentation_calc_time(end_time, start_time);

    free(start_time);
    free(end_time);

#if 0
    /* debug print */
    printf("%u %u\n",
	   angle,
	   elapsed_time);
#endif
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
    
    struct timeval* start_time;
    struct timeval* end_time;
    unsigned int elapsed_time;

    XGTopology* topology;

    /* assign correct topology */
    if (use_slod)
    {
	topology = occluder_xglod->topology;
    }
    else
    {
	topology = occluder_xgmodel->fine_topology;
    }

    /* get start time */
    start_time = xg_instrumentation_get_time();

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
    end_time = xg_instrumentation_get_time();

    /* calc elapsed time */
    elapsed_time = xg_instrumentation_calc_time(end_time, start_time);

    /* the gettimeofday wrappers are malloc'ed (see xg.h); the original
     * leaked a pair per measured operation */
    free(start_time);
    free(end_time);

#if 1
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

bool init(void)
{
    /* setup the lights */
    CL_PRINTF("setup lights\n");
    light = cluSetLightSubtle(clDefaultLight(clNewLight()));
    light->position[0] = 0.0f;
    light->position[1] = 0.0f;
    light->position[2] = 1.0f;
    light->spot_direction.i = 0.0f;
    light->spot_direction.j = -1.0f;
    light->spot_direction.k = 0.0f;
    
    /* read occluder xgmodel */
    CL_PRINTF("read occluder_xgmodel\n");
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
    CL_PRINTF("test occluder_xgmodel\n");
    if (!xg_model_test(occluder_xgmodel))
    {
	CL_ERROR("occluder xgmodel test fail\n");
	exit(1);
    }
#endif    

    /* get occluder highest xglod */
    CL_PRINTF("get occluder_xglod\n");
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
    CL_PRINTF("create silhouette edge array\n");
    create_silhouette_edge_array();

#if 0
    /* refine the silhouette LOD */
    CL_PRINTF("refine SLOD\n");
    refine_xglod();
#endif

#if 1
    /* update the silhouette */
    CL_PRINTF("update silhouette\n");
    update_silhouette(0);
#endif

    /* make a clean context and add the light and default material */
    CL_PRINTF("make context\n");
    context = clDefaultContext(clNewContext());
    clContextAddLight(context, light);

#if 0
    /* add xgm meshes to clean models */
    CL_PRINTF("add occluder mesh to occluder model\n");
    occluder_model = clDefaultModel(clNewModel());
    clModelAddMesh(occluder_model, occluder_xglod->topology->mesh);
#endif

#if 0
    /* add clean models to clean context */
    CL_PRINTF("add models to context\n");
    clContextAddModel(context, occluder_model);
#endif

    /* gl setup */
    clDisable(CL_MESH_DISPLAY_LIST);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_LIGHTING);
    glEnable(light->id);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    /* bring the occluder up and away from the receiver */
    cluSetVertex(&occluder_offset, 0.0f, 0.0f, 0.0f);

    /* zoom out from the scene */
    clut_set_zoom(2.5f);
    CL_PRINTF("zoom = %f\n", clut_get_zoom());

    /* set the correct view angle */
    clut_motion_set(0.4, -0.75, 0);

    return true;
}

/*!
  \brief Render the mesh
*/
static void render_mesh()
{
    glEnable(GL_POLYGON_OFFSET_FILL);
    
    glPolygonOffset(1.0, 2);	

    if (use_slod)
    {
	clRenderMeshVisible(occluder_xglod->topology->mesh, (const bool**)occluder_xglod->active_polygons);
    }
    else
    {
	clRenderMesh(occluder_xgmodel->fine_topology->mesh);
    }

    glDisable(GL_POLYGON_OFFSET_FILL);
}

/*!
  \brief Render the silhouette
*/
static void render_silhouette(void)
{
    unsigned int start_vertex;
    unsigned int end_vertex;

    unsigned int i;
    XGTopology*  topology;
	
    /* set the correct topology */
    if (use_slod)
    {
	topology = occluder_xglod->topology;
    }
    else
    {
	topology = occluder_xgmodel->fine_topology;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    clDisable(CL_COLOURS);
    
    for (i = 0 ; i < num_edges ; i++)
    {
	/* skip collapsed edges */
	if (topology->half_edges[i].collapsed)
	{
	    continue;
	}

	/* draw silhouettes in red, other edges black */
	if (silhouette_edges[i] == EDGE_SILHOUETTE)
	{
	    glColor4f (1.0, 0.0, 0.0, 1.0f);
	    glLineWidth(3.0f);
	}
	else
	{
	    glColor4f (0.2, 0.2, 0.2, 1.0f);
	    glLineWidth(1.0f);
	}
	
	/* get start and end verts for this edge */
	end_vertex = topology->half_edges[i].end_vertex;
	start_vertex = topology->half_edges[topology->half_edges[i].opposite].end_vertex;
	
	/* draw the line */
	glBegin(GL_LINES);
	glVertex3fv((GLfloat*) &topology->mesh->vertices[end_vertex]);
	glVertex3fv((GLfloat*) &topology->mesh->vertices[start_vertex]);
	glEnd();
    }
    
    clEnable(CL_COLOURS);
    glDisable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_BLEND);
    
    glEnd();
}

void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    clLoadLight(light);
    
    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();

    /* move to occluder's offset position */
    glPushMatrix();
    glTranslatef(occluder_offset.x, occluder_offset.y, occluder_offset.z);
    
    /* render the occluder lod */
    glColor4f (0.8f, 0.8f, 0.8f, 1.0f);

    //glDisable(GL_LIGHTING);
    glEnable(GL_LIGHTING);

    render_mesh();

#if 1
    /* render silhouette */
    glDisable(GL_LIGHTING);
    render_silhouette();
#endif

    /* pop translation to occluder position */
    glPopMatrix();

#if 0
    /* render axis */
    glDisable(GL_LIGHTING);
    clut_render_axis(5.0f);
#endif    

# if 0
    /* render orbits */
    glDisable(GL_LIGHTING);
    {
	unsigned int angle;
	
	glColor4f (1.0f, 0.0f, 0.0f, 1.0f);
	for (angle = 0 ; angle < 360 ; angle++)
	{
	    glPointSize(4.0f + 8.0f * ((float) angle / 360));
	    glBegin(GL_POINTS);
	    glVertex3f(sin(CL_DEG2RAD(angle)), cos(CL_DEG2RAD(angle)), 0.0f);
	    glEnd();
	}
	
	glColor4f (0.0f, 1.0f, 0.0f, 1.0f);
	for (angle = 0 ; angle < 360 ; angle++)
	{
	    glPointSize(4.0f + 8.0f * ((float) angle / 360));
	    glBegin(GL_POINTS);
	    glVertex3f(sin(CL_DEG2RAD(angle)), 0.0f, cos(CL_DEG2RAD(angle)));
	    glEnd();
	}

	glColor4f (0.0f, 0.0f, 1.0f, 1.0f);
	for (angle = 0 ; angle < 360 ; angle++)
	{
	    glPointSize(4.0f + 8.0f * ((float) angle / 360));
	    glBegin(GL_POINTS);
	    glVertex3f(0.0f, sin(CL_DEG2RAD(angle)), cos(CL_DEG2RAD(angle)));
	    glEnd();
	}
    }
#endif

    if (draw_light)
    {
	/* render the light yellow */
	glDisable(GL_LIGHTING);
	glColor3f(1.0f, 1.0f, 0.0f);
	
#if 1
	glPushMatrix();
	glTranslatef((GLfloat) light->position[0],
		     (GLfloat) light->position[1],
		     (GLfloat) light->position[2]);
	glutSolidSphere(0.1f, 64, 64);
	glPopMatrix();
#else
	glBegin(GL_POINTS);
	glVertex3fv((GLfloat*) light->position);
	glEnd();
#endif
	
	glEnable(GL_LIGHTING);
    }
    
    /* pop xgmanip */
    glPopMatrix();
    
    glFlush();
    glutSwapBuffers();

    /* increment frame count */
    frame++;

    //glutPostRedisplay();
}

/* Animated light sweep (session 20, user-reported): the old 'n' handler
 * looped all 1080 angles synchronously inside the keyboard callback.
 * GLUT cannot repaint while a callback is running, so every intermediate
 * position was computed but only the final one was ever displayed. The
 * sweep is now driven by glutTimerFunc, one angle per tick, so each
 * intermediate silhouette actually appears on screen.
 */
static bool         sweep_active = false;
static unsigned int sweep_axis   = 0;   /* 0=XY 1=XZ 2=YZ */
static unsigned int sweep_angle  = 0;
static unsigned int sweep_mode   = 0;   /* 0='n' three-axis, 1='m' timed
					   orbit (XZ + timing stats),
					   2='b' SLOD orbit (XZ) */
static unsigned int sweep_stats[360];

static void sweep_place_light(void)
{
    float a = CL_DEG2RAD(sweep_angle);

    if (sweep_axis == 0)
    {
	light->position[0] = sin(a);
	light->position[1] = cos(a);
	light->position[2] = 0.0f;
    }
    else if (sweep_axis == 1)
    {
	light->position[0] = sin(a);
	light->position[1] = 0.0f;
	light->position[2] = cos(a);
    }
    else
    {
	light->position[0] = 0.0f;
	light->position[1] = sin(a);
	light->position[2] = cos(a);
    }
}

static void sweep_tick(int value)
{
    static const char* names[3] = { "XY", "XZ", "YZ" };
    unsigned int ret;

    (void)value;

    if (sweep_mode == 2)
    {
	/* 'b': refine the SLOD for this angle, faithful to the old
	 * synchronous loop (which set use_slod every iteration) */
	use_slod = true;
	refine_xglod(sweep_angle);
    }

    sweep_place_light();

    ret = update_silhouette(sweep_angle);
    if (sweep_mode == 1)
    {
	/* 'm': the old loop collected update_silhouette's RETURN VALUE
	 * (the silhouette edge COUNT) and ran calc_stats over it, so
	 * the closing report is mean/stddev of the count across the
	 * orbit - not of timings */
	sweep_stats[sweep_angle] = ret;
    }

    glutPostRedisplay();

    sweep_angle++;
    if (sweep_angle >= 360)
    {
	sweep_angle = 0;
	sweep_axis++;

	if ((int)sweep_axis >= (sweep_mode == 0 ? 3 : 2))
	{
	    sweep_active = false;
	    sweep_axis = 0;

	    if (sweep_mode == 1)
	    {
		xg_instrumentation_calc_stats(360, sweep_stats);
	    }

	    printf("sweep complete\n");
	    fflush(stdout);
	    return;
	}

	if (sweep_mode == 0)
	{
	    printf("%s\n", names[sweep_axis]);
	}
	fflush(stdout);
    }

    glutTimerFunc(16, sweep_tick, 0);
}

static void sweep_begin(unsigned int mode)
{
    if (sweep_active)
    {
	return;
    }

    sweep_mode = mode;
    sweep_axis = (mode == 0) ? 0 : 1;   /* m/b are XZ-only orbits */
    sweep_angle = 0;
    sweep_active = true;

    if (mode == 0)
    {
	printf("XY\n");
    }
    else if (mode == 1)
    {
	printf("XZ orbit (count stats at end)\n");
    }
    else
    {
	printf("SLOD XZ orbit\n");
    }
    fflush(stdout);

    glutTimerFunc(1, sweep_tick, 0);
}

static void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
	/* drawing */
    case '0':
	draw_light = !draw_light;
	break;

	/* move the light */
    case 'w':
	light->position[1] += 0.1f;
	update_silhouette(0);
	break;

    case 'a':
	light->position[0] -= 0.1f;
	update_silhouette(0);
	break;

    case 's':
	light->position[1] -= 0.1f;
	update_silhouette(0);
	break;

    case 'd':
	light->position[0] += 0.1f;
	update_silhouette(0);
	break;

    case 'q':
	light->position[2] += 0.1f;
	update_silhouette(0);
	break;

    case 'e':
	light->position[2] -= 0.1f;
	update_silhouette(0);
	break;

	/* move the occluder */
    case 't':
	occluder_offset.x += 0.1f;
	break;
    case 'g':
	occluder_offset.x -= 0.1f;
	break;
    case 'f':
	occluder_offset.y -= 0.1f;
	break;
    case 'h':
	occluder_offset.y += 0.1f;
	break;
    case 'r':
	occluder_offset.z += 0.1f;
	break;
    case 'y':
	occluder_offset.z -= 0.1f;
	break;

    case 'l':
	use_slod = !use_slod;

	if (use_slod)
	{
	    refine_xglod(0);
	}
	
	update_silhouette(0);
	break;

	/* top */
    case 'k':
	light->position[0] = 0.0f;
	light->position[1] = 1.0f;
	light->position[2] = 0.0f;

	update_silhouette(0);
	break;

    case 'j':
	light->position[0] = 1.0f;
	light->position[1] = 0.0f;
	light->position[2] = 0.0f;
	
	update_silhouette(0);
	break;	

    case 'p':
	clut_motion_print();
	printf("zoom = %f\n", clut_get_zoom());
	break;

	/* do an orbit (animated; timing stats at completion) */
    case 'm':
	sweep_begin(1);
	break;

	/* do 3 orbits */
    case 'n':
	sweep_begin(0);
	break;

	/* do an orbit using slod (animated) */
    case 'b':
	sweep_begin(2);
	break;

	/* step slod orbit */
    case 'v':
	{
	    persistent_angle+=1;

	    light->position[0] = sin(CL_DEG2RAD(persistent_angle));
	    light->position[1] = 0.0f;
	    light->position[2] = cos(CL_DEG2RAD(persistent_angle));

	    /* use the slod */
	    use_slod = true;
	    
	    /* refine SLOD */
	    refine_xglod(persistent_angle);
	    
	    /* update silhouette */
	    update_silhouette(persistent_angle);

	    glutPostRedisplay();
	}
	break;
	
    case 27:
	/* Esc quits the program */
	exit(0);
	break;
    }

    glutPostRedisplay();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL);
    glutInitWindowSize(640, 640);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgsilhouette");
    
    clut_register_callbacks();
    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);

    xg_params_handler(argc, argv, "xgsilhouette", GL_TRUE, GL_FALSE);

    init();

    glutMainLoop();
    
    return 1;
}
