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

unsigned int      num_triangles;
CLnormal*         triangle_normals;
CLvertex*         triangle_centroids;

bool              use_slod = false;

unsigned int      persistent_angle = 0;

bool              draw_light = true;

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
    unsigned int opposite_edge_index;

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
    end_time = xg_instrumentation_get_time();

    /* calc elapsed time */
    elapsed_time = xg_instrumentation_calc_time(end_time, start_time);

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

    /* create triangle normals array */
    CL_PRINTF("calculate normals and centroids\n");
    if (use_slod)
    {
	calculate_normals_and_centroids(occluder_xglod->topology);
    }
    else
    {
	calculate_normals_and_centroids(occluder_xgmodel->fine_topology);
    }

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

	/* do an orbit */
    case 'm':
	{
	    unsigned int angle;
	    unsigned int num_samples;
	    unsigned int* samples;
	    
	    num_samples = 360;
	    samples = (unsigned int*) malloc (num_samples * sizeof(unsigned int));

	    for (angle = 0 ; angle < num_samples ; angle++)
	    {
		/* create a camera position */
		light->position[0] = sin(CL_DEG2RAD(angle));
		light->position[1] = 0.0f;
		light->position[2] = cos(CL_DEG2RAD(angle));

		/* update silhouette */
		samples[angle] = update_silhouette(angle);

		/* redraw */
		glutPostRedisplay();
	    }

	    xg_instrumentation_calc_stats(num_samples, samples);
	}

	break;

	/* do 3 orbits */
    case 'n':
	{
	    unsigned int angle;
	
	    printf("XY\n");
    
	    for (angle = 0 ; angle < 360 ; angle++)
	    {
		/* create a camera position */
		light->position[0] = sin(CL_DEG2RAD(angle));
		light->position[1] = cos(CL_DEG2RAD(angle));
		light->position[2] = 0.0f;

		/* update silhouette */
		update_silhouette(angle);
	    }

	    printf("XZ\n");
	    
	    for (angle = 0 ; angle < 360 ; angle++)
	    {
		/* create a camera position */
		light->position[0] = sin(CL_DEG2RAD(angle));
		light->position[1] = 0.0f;
		light->position[2] = cos(CL_DEG2RAD(angle));

		/* update silhouette */
		update_silhouette(angle);
	    }

	    printf("YZ\n");
	    
	    for (angle = 0 ; angle < 360 ; angle++)
	    {
		/* create a camera position */
		light->position[0] = 0.0f;
		light->position[1] = sin(CL_DEG2RAD(angle));
		light->position[2] = cos(CL_DEG2RAD(angle));

		/* update silhouette */
		update_silhouette(angle);
	    }
	}

	break;

	/* do an orbit using slod */
    case 'b':
	{
	    unsigned int angle;

	    for (angle = 0 ; angle < 360 ; angle++)
	    {
		/* create a camera position */
		light->position[0] = sin(CL_DEG2RAD(angle));
		light->position[1] = 0.0f;
		light->position[2] = cos(CL_DEG2RAD(angle));

		/* use the slod */
		use_slod = true;
		
		/* refine SLOD */
		refine_xglod(angle);
		
		/* update silhouette */
		update_silhouette(angle);
	    }
	    break;
	}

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
