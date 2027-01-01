/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Load a XGModel from disk, determine two silhouettes of the
  model with respect to viewpoints on either side of the model. Render
  the model and silhouettes.
*/

#include <xg.h>

#define EDGE_NOT_SILHOUETTE -1

unsigned int      num_lights;
CLlight**         lights;

CLcontext*        context;

XGModel*          occluder_xgmodel;
XGLod*            occluder_xglod;
CLvertex          occluder_offset;

FILE*             in_file = NULL;

unsigned int      num_edges;
unsigned int*     silhouette_edges;

float             angle = 0.0f;       /* controls light source location */

unsigned int      frame = 0;
unsigned int      new_time = 0;
unsigned int      old_time = 0;
float             fps = 0.0f;

unsigned int      num_triangles;
CLnormal*         triangle_normals;
CLvertex*         triangle_centroids;

bool              use_slod = false;

/*!
  \brief Determine whether a given triangle is facing toward the light source.
*/
static bool is_facing_light(unsigned int triangle_index, unsigned int light_index)
{
    float    cos_gamma;
    float    gamma;
    CLnormal light_vector;

    /* check input */
    //    assert(triangle_index < topology->mesh->primitivesets[0]->num_indices / 3);

    /* calculate light vector */
    cluNormalDifference(&light_vector, &triangle_centroids[triangle_index], (CLvertex*) lights[light_index]->position);    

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
static unsigned int is_silhouette_edge(XGTopology* topology, XGHalfEdge* half_edge, unsigned int light_index)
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
    triangle0_facing = is_facing_light(triangle0_index, light_index);
    triangle1_facing = is_facing_light(triangle1_index, light_index);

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
	    return light_index;
	}
    }
    else
    {
	if (triangle1_facing)
	{
	    return light_index;
	}
	else
	{
	    return EDGE_NOT_SILHOUETTE;
	}
    }
}

#if 0
/*!
  \brief Uses XG functions to refine the occluder in order to produce a
  silhouette LOD with respect to the current light source.
*/
static void refine_xglod(unsigned int light_index)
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
    silhouette_view->xg_view_set_position((CLvertex*) lights[light_index]->position);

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

#if 1
    /* debug print */
    printf("Silhouette LOD determined in %ums\n",
	   elapsed_time);
#endif
}

#endif

/*!
  \brief Take the current xglod for the occluder object and check each
  half_edge to see if it is on the silhouette.
*/
static void update_silhouette(void)
{
    unsigned int i;
    unsigned int j;

    unsigned int opposite_edge_index;

    unsigned int count = 0;
    unsigned int collapsed_count = 0;
    
    unsigned int start_time;
    unsigned int end_time;
    unsigned int elapsed_time;

    unsigned int sil_result;

    XGTopology* topology;

    printf("%s(): START\n", __FUNCTION__);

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
    start_time = glutGet(GLUT_ELAPSED_TIME);

    /* determine silhouette status */
    for (i = 0 ; i < num_edges ; i++)
    {
	/* skip if edge is collapsed */
	if (topology->half_edges[i].collapsed)
	{
	    collapsed_count++;
	    continue;
	}

	/* otherwise, determine silhouette */
	for (j = 0 ; j < num_lights ; j++)
	{
	    sil_result = is_silhouette_edge(topology,
					    &topology->half_edges[i],
					    j);
	    
	    if (silhouette_edges[i] == EDGE_NOT_SILHOUETTE)
	    {
		silhouette_edges[i] = sil_result;
	    }
	}
	
#if 0
	/*
	  if edge is silhouette, the opposite doesnt need to be
	  if edge is NOT silhouette, the opposite isnt either
	*/
	opposite_edge_index = topology->half_edges[i].opposite;
	silhouette_edges[opposite_edge_index] = EDGE_NOT_SILHOUETTE;
#endif	

	/* count the silhouettes */
	if (silhouette_edges[i] != EDGE_NOT_SILHOUETTE)
	{
	    count++;
	    //silhouette_edges[opposite_edge_index] = silhouette_edges[i];
	}
    }
    
    /* get end time */
    end_time = glutGet(GLUT_ELAPSED_TIME);

    /* calc elapsed time */
    elapsed_time = end_time - start_time;

#if 1
    /* debug print */
    printf("%u of %u edges are silhouette, %u collapsed, determined in %ums, (%fms/edge)\n",
	   count,
	   num_edges,
	   collapsed_count,
	   elapsed_time,
	   (float) elapsed_time / num_edges);
#else
    printf("%u %u\n",
	   count,
	   elapsed_time);
#endif    

    printf("%s(): END\n", __FUNCTION__);
}

static void check_silhouette(void)
{
    unsigned int i;

    unsigned int neg_one_count = 0;
    unsigned int zero_count = 0;
    unsigned int one_count = 0;
    unsigned int other_count = 0;

    for (i = 0 ;i < num_edges ; i++)
    {
	switch(silhouette_edges[i])
	{
	case -1:
	    neg_one_count++;
	    break;
	    
	case 0:
	    zero_count++;
	    break;

	case 1:
	    one_count++;
	    break;

	default:
	    other_count++;
	    break;
	}
    }

    printf("%s() : -1*%u, 0*%u, 1*%u other*%u\n", __FUNCTION__, neg_one_count, zero_count, one_count, other_count);
}

/*!
  \brief Call once function to generate the initial array for storing silhouette flags
*/
static void create_silhouette_edge_array(void)
{
    unsigned int i;

    num_edges = occluder_xglod->topology->num_half_edges;
    silhouette_edges = (unsigned int*) calloc (num_edges, sizeof(unsigned int));

    /* initialise the silhouette edges to unknown */
    for (i = 0 ; i < num_edges ; i++)
    {
	silhouette_edges[i] = EDGE_NOT_SILHOUETTE;
    }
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
    num_lights = 2;
    lights = (CLlight**) malloc (num_lights * sizeof(CLlight*));

    lights[0] = cluSetLightSubtle(clDefaultLight(clNewLight()));
    lights[0]->position[0] = 0.0f;
    lights[0]->position[1] = 0.0f;
    lights[0]->position[2] = 1.0f;

    lights[1] = cluSetLightSubtle(clDefaultLight(clNewLight()));
    lights[1]->position[0] = 0.0f;
    lights[1]->position[1] = 0.0f;
    lights[1]->position[2] = -1.0f;
    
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
    update_silhouette();
#endif

    /* check the silhouette */
    CL_PRINTF("check silhouette\n");
    check_silhouette();

    /* make a clean context and add the light and default material */
    CL_PRINTF("make context\n");
    context = clDefaultContext(clNewContext());
    clContextAddLight(context, lights[0]);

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
    glEnable(lights[0]->id);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    /* bring the occluder up and away from the receiver */
    cluSetVertex(&occluder_offset, 0.0f, 0.0f, 0.0f);

    /* zoom out from the scene */
    clut_set_zoom(2.6f);
    CL_PRINTF("zoom = %f\n", clut_get_zoom());

    /* set the correct view angle */
    clut_motion_set(0.0, -CL_PI/2.0f, 0);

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
	switch(silhouette_edges[i])
	{
	case EDGE_NOT_SILHOUETTE:
	    glColor4f (0.2, 0.2, 0.2, 1.0f);
	    glLineWidth(1.0f);
	    break;
	    
	case 0:
	    glColor4f (1.0, 0.0, 0.0, 1.0f);
	    glLineWidth(3.0f);
	    break;

	case 1:
	    glColor4f (0.0, 1.0, 0.0, 1.0f);
	    glLineWidth(3.0f);
	    break;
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

    clLoadLight(lights[0]);
    
    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();

    glEnable(GL_LIGHTING);
    
    /* move to occluder's offset position */
    glPushMatrix();
    glTranslatef(occluder_offset.x, occluder_offset.y, occluder_offset.z);
    
    /* render the occluder lod */
    glColor4f (0.5f, 0.5f, 0.5f, 1.0f);
    render_mesh();
    
    /* render silhouette */
    glDisable(GL_LIGHTING);
    render_silhouette();

    /* pop translation to occluder position */
    glPopMatrix();

#if 0
    /* render axis */
    glDisable(GL_LIGHTING);
    clut_render_axis(5.0f);
    glEnable(GL_LIGHTING);
#endif    

#if 1
    /* render plane */
    glLineWidth(3.0f);
    glColor4f (0.0f, 0.0f, 1.0f, 1.0f);
    /*
    glBegin(GL_QUADS);
    glVertex3f(1.0f, 1.0f, 0.0f);
    glVertex3f(-1.0f, 1.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, 0.0f);
    glVertex3f(1.0f, -1.0f, 0.0f);
    glEnd();
    */
    
    glBegin(GL_LINE_LOOP);
    glVertex3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, -1.0f, 0.0f);
    glVertex3f(0.0f, -1.0f, 0.0f);
    glEnd();

    glLineWidth(1.0f);
#endif

#if 1
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.0f, 0.0f);
    
    glPushMatrix();
    glTranslatef((GLfloat) lights[0]->position[0],
		 (GLfloat) lights[0]->position[1],
		 (GLfloat) lights[0]->position[2]);
    glutSolidSphere(0.05f, 64, 64);
    glPopMatrix();

    glColor3f(0.0f, 1.0f, 0.0f);

    glPushMatrix();
    glTranslatef((GLfloat) lights[1]->position[0],
		 (GLfloat) lights[1]->position[1],
		 (GLfloat) lights[1]->position[2]);
    glutSolidSphere(0.05f, 64, 64);
    glPopMatrix();
    
#endif

    glEnable(GL_LIGHTING);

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
    case 'l':
	use_slod = !use_slod;
	update_silhouette();
	break;

    case 'p':
	clut_motion_print();
	printf("zoom = %f\n", clut_get_zoom());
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
    glutInitWindowSize(960, 960);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgmultisilhouette");
    
    clut_register_callbacks();
    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);

    xg_params_handler(argc, argv, "xgmultisilhouette", GL_TRUE, GL_FALSE);

    init();

    glutMainLoop();
    
    return 1;
}
