/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org/

  $Revision: 528 $
  $Date: 2010-02-04 17:52:32 +0800 (Thu, 04 Feb 2010) $

  Purpose : An application that loads a XGModel from disk and then
  produces a shadow volume from the model.
*/

#include <xg.h>

#define EDGE_UNKNOWN 0
#define EDGE_NOT_SILHOUETTE 1
#define EDGE_SILHOUETTE 2

#define SHADOW_PROJECTION_LENGTH 3.5f

CLlight*          light;
CLcontext*        context;

CLmodel*          occluder_model;
CLmodel*          receiver_model;

XGModel*          occluder_xgmodel;
XGLod*            occluder_xglod;
XGModel*          receiver_xgmodel;
XGLod*            receiver_xglod;

FILE*             in_file = NULL;

CLvertex          occluder_offset;
CLvertex          receiver_offset;

unsigned int      num_edges;
unsigned int*     silhouette_edges;

float             angle = 0.0f;       /* controls light source location */

unsigned int      frame = 0;
unsigned int      new_time = 0;
unsigned int      old_time = 0;
float             fps = 0.0f;

/* record time spent in each of the stages */
struct timeval*   refine_slod_start_time;
struct timeval*   refine_slod_end_time;
unsigned int      refine_slod_total_time;
struct timeval*   facing_start_time;
struct timeval*   facing_end_time;
unsigned int      facing_total_time;
struct timeval*   find_silhouette_start_time;
struct timeval*   find_silhouette_end_time;
unsigned int      find_silhouette_total_time;
struct timeval*   create_volume_start_time;
struct timeval*   create_volume_end_time;
unsigned int      create_volume_total_time;

unsigned int      num_triangles;
CLnormal*         triangle_normals;
CLvertex*         triangle_centroids;

bool              draw_model = true;
bool              draw_wireframe = false;

bool              draw_ambient_pass = true;
bool              draw_shadow_pass = true;
bool              draw_illumination_pass = true;

bool              draw_axis = true;
bool              draw_light = true;
bool              draw_shadow_geometry = true;

bool              draw_light_cap = true;
bool              draw_sides = false;
bool              draw_dark_cap = true;

static void xg_lod_render(XGLod* xglod)
{
    if (draw_model)
    {
	/* render the mesh */
	glEnable(GL_POLYGON_OFFSET_FILL);
	
	clRenderMeshVisible(xglod->topology->mesh, (const bool**)xglod->active_polygons);
	
	glDisable(GL_POLYGON_OFFSET_FILL);
    }

    if (draw_wireframe)
    {
	/* render the mesh wireframe */
	glDisable(GL_LIGHTING);
	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_LINE_SMOOTH);
	glColor4f (0.0, 0.0, 0.0, 1.0f);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	clDisable(CL_COLOURS);
	
	clRenderMeshVisible(xglod->topology->mesh, (const bool**)xglod->active_polygons);

	clEnable(CL_COLOURS);
	glDisable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_BLEND);
	
	glEnable(GL_LIGHTING);
    }
}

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
static void refine_occluder_xglod(void)
{
    XGView*            silhouette_view;
    XGInstrumentation* ins;

    /* get start time */
    refine_slod_start_time = xg_instrumentation_get_time();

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
    refine_slod_end_time = xg_instrumentation_get_time();

    /* calc elapsed time */
    refine_slod_total_time = xg_instrumentation_calc_time( refine_slod_end_time, refine_slod_start_time );

#if 1
    /* debug print */
    printf( "Refine SLOD:%ums\n",
	    refine_slod_total_time );
#endif
}

/*!
  \brief Take the current xglod for the occluder object and check each
  half_edge to see if it is on the silhouette.
*/
static void update_occluder_silhouette(void)
{
    unsigned int i;
    unsigned int opposite_edge_index;

    unsigned int count = 0;
    unsigned int known_count = 0;
    unsigned int collapsed_count = 0;
    
    /* get start time */
    find_silhouette_start_time = xg_instrumentation_get_time();

    /* initialise the silhouette edges to unknown */
    for (i = 0 ; i < num_edges ; i++)
    {
	silhouette_edges[i] = EDGE_UNKNOWN;
    }

    /* determine silhouette-ness */
    for (i = 0 ; i < num_edges ; i++)
    {
	/* skip if edge is collapsed */
	if (occluder_xglod->topology->half_edges[i].collapsed)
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
	silhouette_edges[i] = is_silhouette_edge(occluder_xglod->topology,
						 &occluder_xglod->topology->half_edges[i]);

	/*
	  if edge is silhouette, the opposite doesnt need to be
	  if edge is NOT silhouette, the opposite isnt either
	 */
	opposite_edge_index = occluder_xglod->topology->half_edges[i].opposite;
	silhouette_edges[opposite_edge_index] = EDGE_NOT_SILHOUETTE;
	
	/* count the silhouettes */
	if (silhouette_edges[i] == EDGE_SILHOUETTE)
	{
	    count++;
	}
    }

    /* get end time */
    find_silhouette_end_time = xg_instrumentation_get_time();

    /* calc elapsed time */
    find_silhouette_total_time = xg_instrumentation_calc_time( find_silhouette_end_time, find_silhouette_start_time );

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
    printf("%f %u %u\n",
	   angle,
	   count,
	   find_silhouette_total_time);
#endif

    printf( "Find Silhouette:%ums\n",
	    find_silhouette_total_time );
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

    /* read receiver xgmodel */
    CL_PRINTF("read receiver_xgmodel\n");
    receiver_xgmodel = xg_model_default(xg_model_new());
    in_file = fopen(xg_params_output_filename(), "r");
    
    if (in_file)
    {
	xg_model_read(receiver_xgmodel, in_file);
        fclose(in_file);
    }
    else
    {
	CL_ERROR("Cant open file %s\n", xg_params_output_filename());
	exit(1);
    }

#if 1
    /* test receiver xgmodel */
    CL_PRINTF("test receiver_xgmodel\n");
    if (!xg_model_test(receiver_xgmodel))
    {
	CL_ERROR("receiver xgmodel test fail\n");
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

    /* get receiver highest xglod */
    CL_PRINTF("get receiver_xglod\n");
    receiver_xglod = xg_model_get_highest_LOD(receiver_xgmodel);
    receiver_xglod->update_topology = false;

#if 1
    /* test receiver xglod */
    if (!xg_lod_test(receiver_xglod))
    {
	CL_ERROR("receiver xglod test fail\n");
	exit(1);
    }
#endif

    /* create triangle normals array */
    calculate_normals_and_centroids(occluder_xglod->topology);

    /* create a boolean array to store silhouette edge flags */
    create_silhouette_edge_array();

#if 1
    /* refine the silhouette LOD */
    refine_occluder_xglod();
#endif

#if 1
    /* update the silhouette */
    update_occluder_silhouette();
#endif

    /* make a clean context and add the light and default material */
    CL_PRINTF("make context\n");
    context = clDefaultContext(clNewContext());
    clContextAddLight(context, light);

    /* add xgm meshes to clean models */
    CL_PRINTF("add occluder mesh to occluder model\n");
    occluder_model = clDefaultModel(clNewModel());
    clModelAddMesh(occluder_model, occluder_xglod->topology->mesh);

    CL_PRINTF("add occluder mesh to occluder model\n");
    receiver_model = clDefaultModel(clNewModel());
    clModelAddMesh(receiver_model, receiver_xglod->topology->mesh);
    
    /* add clean models to clean context */
    CL_PRINTF("add models to context\n");
    clContextAddModel(context, occluder_model);
    clContextAddModel(context, receiver_model);

    /* gl setup */
    clDisable(CL_MESH_DISPLAY_LIST);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_LIGHTING);
    glEnable(light->id);

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    /* bring the occluder up and away from the receiver */
    cluSetVertex(&occluder_offset, 0.0f, 0.0f, 0.0f);
    cluSetVertex(&receiver_offset, 0.0f, -0.4f, 0.0f);

    /* zoom out from the scene */
    clut_set_zoom(7.5f);
    printf("zoom = %f\n", clut_get_zoom());

    /* set the correct view angle */
    clut_motion_set(0.4, -0.75, 0);

    return true;
}

void render_shadow_geometry(void)
{
    unsigned int i;

    unsigned int light_cap_polys = 0;
    unsigned int edge_quads = 0;
    unsigned int dark_cap_polys = 0;

    /* record start time */
    create_volume_start_time = xg_instrumentation_get_time();

    /* draw the light cap */
    if (draw_light_cap)
    {
	unsigned int v0_index;
	unsigned int v1_index;
	unsigned int v2_index;

	/* orange */
	//glColor4f(1.0f, 0.5f, 0.0f, 1.0f);

	glBegin(GL_TRIANGLES);
	
	for (i = 0 ; i < occluder_xglod->size_active_polygons ; i++)
	{
	    if (occluder_xglod->active_polygons[0][i])
	    {
		if (!is_facing_light(i))
		{
		    /* get indices */
		    v0_index = occluder_xglod->topology->mesh->primitivesets[0]->indices[3 * i];
		    v1_index = occluder_xglod->topology->mesh->primitivesets[0]->indices[3 * i + 1];
		    v2_index = occluder_xglod->topology->mesh->primitivesets[0]->indices[3 * i + 2];
		    
		    glVertex3fv((GLfloat*) &occluder_xglod->topology->mesh->vertices[v0_index]);
		    glVertex3fv((GLfloat*) &occluder_xglod->topology->mesh->vertices[v1_index]);
		    glVertex3fv((GLfloat*) &occluder_xglod->topology->mesh->vertices[v2_index]);

		    light_cap_polys++;
		}
	    }
	}
	
	glEnd();
    }

    /* draw the sides */
    if (draw_sides)
    {
	unsigned int start_vertex;
	unsigned int end_vertex;
	
	CLvertex     start_projection;
	CLvertex     end_projection;
	
	CLnormal     light_to_start;
	CLnormal     light_to_end;

	/* yellow */
	//glColor4f (1.0, 1.0, 0.0, 1.0f);

	glBegin(GL_QUADS);
	
	for (i = 0 ; i < num_edges ; i++)
	{
	    if (silhouette_edges[i] == EDGE_SILHOUETTE)
	    {
		/* get start and end verts for this edge */
		end_vertex = occluder_xglod->topology->half_edges[i].end_vertex;
		start_vertex = occluder_xglod->topology->half_edges[occluder_xglod->topology->half_edges[i].opposite].end_vertex;
		
		/* project the start and end vertices from the light */
		clCopyVertex(&start_projection, &occluder_xglod->topology->mesh->vertices[start_vertex]);
		clCopyVertex(&end_projection,   &occluder_xglod->topology->mesh->vertices[end_vertex]);

		cluNormalDifference(&light_to_start, &start_projection, (CLvertex*) light->position);
		cluNormalDifference(&light_to_end,   &end_projection,   (CLvertex*) light->position);

		cluNormalNormalise(&light_to_start);
		cluNormalNormalise(&light_to_end);

		cluNormalScale(&light_to_start, SHADOW_PROJECTION_LENGTH);
		cluNormalScale(&light_to_end, SHADOW_PROJECTION_LENGTH);

		cluVertexAdd(&start_projection, &light_to_start);
		cluVertexAdd(&end_projection,   &light_to_end);

		/* draw the quad */
		if (!is_facing_light(occluder_xglod->topology->half_edges[i].left_face))
		{
		    glVertex3fv((GLfloat*) &occluder_xglod->topology->mesh->vertices[start_vertex]);
		    glVertex3fv((GLfloat*) &occluder_xglod->topology->mesh->vertices[end_vertex]);
		    glVertex3fv((GLfloat*) &end_projection);
		    glVertex3fv((GLfloat*) &start_projection);
		}
		else
		{
		    glVertex3fv((GLfloat*) &occluder_xglod->topology->mesh->vertices[end_vertex]);
		    glVertex3fv((GLfloat*) &occluder_xglod->topology->mesh->vertices[start_vertex]);
		    glVertex3fv((GLfloat*) &start_projection);
		    glVertex3fv((GLfloat*) &end_projection);
		}

		edge_quads++;
	    }
	}
	
	glEnd();
    }

    /* draw dark cap */
    if (draw_dark_cap)
    {
	unsigned int v0_index;
	unsigned int v1_index;
	unsigned int v2_index;

	CLnormal light_to_v0;
	CLnormal light_to_v1;
	CLnormal light_to_v2;
	
	CLvertex v0_projection;
	CLvertex v1_projection;
	CLvertex v2_projection;

	glBegin(GL_TRIANGLES);
	
	for (i = 0 ; i < occluder_xglod->size_active_polygons ; i++)
	{
	    if (occluder_xglod->active_polygons[0][i])
	    {
		if (!is_facing_light(i))
		{
		    /* get indices */
		    v0_index = occluder_xglod->topology->mesh->primitivesets[0]->indices[3 * i];
		    v1_index = occluder_xglod->topology->mesh->primitivesets[0]->indices[3 * i + 1];
		    v2_index = occluder_xglod->topology->mesh->primitivesets[0]->indices[3 * i + 2];
		    
		    /* make copies of vertices */
		    clCopyVertex(&v0_projection, &occluder_xglod->topology->mesh->vertices[v0_index]);
		    clCopyVertex(&v1_projection, &occluder_xglod->topology->mesh->vertices[v1_index]);
		    clCopyVertex(&v2_projection, &occluder_xglod->topology->mesh->vertices[v2_index]);
		    
		    /* get light-to-vertex normals */
		    cluNormalDifference(&light_to_v0, &v0_projection, (CLvertex*) light->position);
		    cluNormalDifference(&light_to_v1, &v1_projection, (CLvertex*) light->position);
		    cluNormalDifference(&light_to_v2, &v2_projection, (CLvertex*) light->position);
		    
		    /* normalise */
		    cluNormalNormalise(&light_to_v0);
		    cluNormalNormalise(&light_to_v1);
		    cluNormalNormalise(&light_to_v2);
		    
		    /* scale */
		    cluNormalScale(&light_to_v0, SHADOW_PROJECTION_LENGTH);
		    cluNormalScale(&light_to_v1, SHADOW_PROJECTION_LENGTH);
		    cluNormalScale(&light_to_v2, SHADOW_PROJECTION_LENGTH);
		    
		    /* add vector to vertex */
		    cluVertexAdd(&v0_projection, &light_to_v0);
		    cluVertexAdd(&v1_projection, &light_to_v1);
		    cluVertexAdd(&v2_projection, &light_to_v2);
		    
		    /* render the triangle */
		    glVertex3fv((GLfloat*) &v0_projection);
		    glVertex3fv((GLfloat*) &v1_projection);
		    glVertex3fv((GLfloat*) &v2_projection);

		    dark_cap_polys++;
		}
	    }
	}
	
	glEnd();
    }

    /* record end time */
    create_volume_end_time = xg_instrumentation_get_time();

    /* calc elapsed time */
    create_volume_total_time = xg_instrumentation_calc_time( create_volume_end_time, create_volume_start_time );

    printf("%s() : lc = %u, edge = %u, dc = %u\n",
	   __FUNCTION__,
	   light_cap_polys,
	   edge_quads,
	   dark_cap_polys);

    /* debug print */
    printf( "Create Volume:%ums\n",
	    create_volume_total_time );
}


void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    clLoadLight(light);
    
    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();

    glColor3f(1.0f, 1.0f, 1.0f);


    /* begin ambient pass */
    if (draw_ambient_pass)
    {
	glPushAttrib(GL_ALL_ATTRIB_BITS);
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_LIGHTING);
	glCullFace(GL_BACK);
	glEnable(GL_CULL_FACE);
	glDepthMask(1);
	glColorMask(1, 1, 1, 1);
	glDepthFunc(GL_LESS);
	
	/* move to occluder's offset position */
	glPushMatrix();
	glTranslatef(occluder_offset.x, occluder_offset.y, occluder_offset.z);
	
	/* render the occluder lod */
	glColor4f (0.0f, 0.0f, 0.0f, 1.0f);
	xg_lod_render(occluder_xglod);
	
	/* pop translation to occluder position */
	glPopMatrix();

#if 0	
	/* push matrix for translation to receiver position */
	glPushMatrix();
	
	/* move to receiver's offset position */
	glTranslatef(receiver_offset.x, receiver_offset.y, receiver_offset.z);
	
	/* render the receiver lod */
	glColor4f (0.0f, 0.0f, 0.0f, 1.0f);
	xg_lod_render(receiver_xglod, true, false);
	
	/* pop translation to receiver position */
	glPopMatrix();
#endif	

	/* end ambient pass */
	glPopAttrib();
    }

    /* begin shadow pass */
    if (draw_shadow_pass)
    {
	glPushAttrib(GL_ALL_ATTRIB_BITS);
	glClear(GL_STENCIL_BUFFER_BIT);
	glEnable(GL_STENCIL_TEST);
	glStencilMask(0xff);
	glStencilFunc(GL_ALWAYS, 0, 0xff);
	glDepthMask(0);
	glEnable(GL_CULL_FACE);
	glColorMask(0, 0, 0, 0);
	glDepthFunc(GL_LESS);
	glDisable(GL_LIGHTING);
	
	/* move to occluder's offset position */
	glPushMatrix();
	glTranslatef(occluder_offset.x, occluder_offset.y, occluder_offset.z);
	
	/* render shadow geometry (z-pass) */
	glCullFace(GL_FRONT);
	glStencilOp(GL_KEEP, GL_KEEP, GL_INCR_WRAP_EXT);
	render_shadow_geometry();
	
	glCullFace(GL_BACK);
	glStencilOp(GL_KEEP, GL_KEEP, GL_DECR_WRAP_EXT);
	render_shadow_geometry();
	
	/* pop translation to occluder position */
	glPopMatrix();
	
	/* end shadow pass */
	glPopAttrib();
    }

    /* begin illumination pass */
    if (draw_illumination_pass)
    {
	glPushAttrib(GL_ALL_ATTRIB_BITS);
	glEnable(GL_STENCIL_TEST);
	glStencilMask(0);
	glStencilFunc(GL_EQUAL, 0, 0xff);
	glDepthMask(0);
	glEnable(GL_CULL_FACE);
	glColorMask(1, 1, 1, 1);
	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE);
	glDepthFunc(GL_LEQUAL);
	glEnable(GL_LIGHTING);
	
	/* move to occluder's offset position */
	glPushMatrix();
	glTranslatef(occluder_offset.x, occluder_offset.y, occluder_offset.z);
	
	/* render the occluder lod */
	glColor4f (0.5f, 0.5f, 0.5f, 1.0f);
	xg_lod_render(occluder_xglod);
	
	/* pop translation to occluder position */
	glPopMatrix();
	
#if 0
	/* push matrix for translation to receiver position */
	glPushMatrix();
	
	/* move to receiver's offset position */
	glTranslatef(receiver_offset.x, receiver_offset.y, receiver_offset.z);
	
	/* render the receiver lod */
	glColor4f (0.5f, 0.5f, 0.5f, 1.0f);
	xg_lod_render(receiver_xglod, true, false);
	
	/* pop translation to receiver position */
	glPopMatrix();
#endif	

	/* end illumination pass */
	glPopAttrib();
    }
    
    /* render axis */
    if (draw_axis)
    {
	glDisable(GL_LIGHTING);
	clut_render_axis(5.0f);
	glEnable(GL_LIGHTING);
    }

    /* render the light yellow */
    if (draw_light)
    {
	glDisable(GL_LIGHTING);
	glColor3f(1.0f, 1.0f, 0.0f);
	
	glPushMatrix();
	glTranslatef((GLfloat) light->position[0],
		     (GLfloat) light->position[1],
		     (GLfloat) light->position[2]);
	glutSolidSphere(0.1f, 64, 64);
	glPopMatrix();
    }

    /* render the shadow geometry */
    if (draw_shadow_geometry)
    {
	glDisable(GL_LIGHTING);
	//	glEnable(GL_COLOR_MATERIAL);
	
	glColor4f(0.0f, 0.8f, 0.0f, 0.3f);
	glDepthMask(GL_FALSE);	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	
	render_shadow_geometry();
    
	glDisable(GL_BLEND);
	glDepthMask(GL_TRUE);
	//glDisable(GL_COLOR_MATERIAL);
	
	glEnable(GL_LINE_SMOOTH);
	
	glColor4f(0.0f, 0.8f, 0.0f, 1.0f);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glDepthMask(GL_FALSE);	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	
	render_shadow_geometry();
	
	glDisable(GL_BLEND);
	glDepthMask(GL_TRUE);
	//glDisable(GL_COLOR_MATERIAL);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_LINE_SMOOTH);
    }

    /* pop xgmanip */
    glPopMatrix();
    
    glFlush();
    glutSwapBuffers();

    /* increment frame count */
    frame++;
}

void timer_function(int value)
{
    /* move light */
    light->position[0] = sin(CL_DEG2RAD(angle));
    light->position[1] = 1.0f;
    light->position[2] = cos(CL_DEG2RAD(angle));

#if 0
    /* print light position */
    clPrintVertex((CLvertex*) light->position);
#endif

#if 0
    /* update silhouette LOD */
    refine_occluder_xglod();
#endif

#if 1
    /* update shadows */
    update_occluder_silhouette();
#endif

    /* increment angle */
    angle += 1.0f;

    /* fps calc */
    new_time = glutGet(GLUT_ELAPSED_TIME);

#if 0    
    if (new_time - old_time > 1000)
    {
	fps = frame * 1000.0 / (new_time - old_time);
	old_time = new_time;		
	frame = 0;
	printf("fps = %f\n", fps);
    }
#endif

    /* redraw */
    glutPostRedisplay();
    
    /* call it again */
    glutTimerFunc(50, timer_function, angle);
}

static void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
	/* move the light */
    case 'w':
	light->position[1] += 0.1f;
	update_occluder_silhouette();
	break;
    case 'a':
	light->position[0] -= 0.1f;
	update_occluder_silhouette();
	break;
    case 's':
	light->position[1] -= 0.1f;
	update_occluder_silhouette();
	break;
    case 'd':
	light->position[0] += 0.1f;
	update_occluder_silhouette();
	break;
    case 'q':
	light->position[2] += 0.1f;
	update_occluder_silhouette();
	break;
    case 'e':
	light->position[2] -= 0.1f;
	update_occluder_silhouette();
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

    case 'i':
        printf( "light at    (%f, %f, %f)\n",
		light->position[0],
		light->position[1],
		light->position[2] );
        printf( "occluder at (%f, %f, %f)\n",
		occluder_offset.x,
		occluder_offset.y,
		occluder_offset.z );
        printf("zoom = %f\n", clut_get_zoom());
        break;

    case 'p':
	clut_motion_print();
	printf("zoom = %f\n", clut_get_zoom());
	break;

    case '1':
	draw_ambient_pass = !draw_ambient_pass;
	break;

    case '2':
	draw_shadow_pass = !draw_shadow_pass;
	glClear(GL_STENCIL_BUFFER_BIT);
	break;

    case '3':
	draw_illumination_pass = !draw_illumination_pass;
	break;

    case '4':
	draw_light_cap = !draw_light_cap;
	break;

    case '5':
	draw_sides = !draw_sides;
	break;

    case '6':
	draw_dark_cap = !draw_dark_cap;
	break;

    case 'o':
	draw_shadow_geometry = !draw_shadow_geometry;
	break;

    case 'l':
	draw_light = !draw_light;
	break;

    case 'k':
	draw_axis = !draw_axis;
	break;

    case 'm':
	draw_model = !draw_model;
	break;

    case 'v':
	draw_wireframe = !draw_wireframe;
	break;
	
    case 'c':
	glutTimerFunc(50, timer_function, angle);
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
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgmshadow");
    
    clut_register_callbacks();
    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);

    xg_params_handler(argc, argv, "xgmshadow", GL_TRUE, GL_TRUE);

    init();

    glutMainLoop();
    
    return 1;
}
