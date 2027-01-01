/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : 
*/

/* raytrace */

#include <cl.h>
#include <clu.h>
#include <clio.h>

#include <xg.h>

#if 1
#define    NUM_RAYS_X 512
#define    NUM_RAYS_Y 512
#else
#define    NUM_RAYS_X 4
#define    NUM_RAYS_Y 4
#endif

#define    SWEEP_X 1.0f
#define    SWEEP_Y 1.0f

XGModel*   xgmodel;
XGLod*     xglod;

char*      filename;
FILE*      in_file;

CLvertex   ray_origin;
CLvertex   object_origin;

CLUray**       rays;                 /* the rays */
bool**         rays_hits;            /* boolean for hits */
float**        rays_ts;              /* t value of hits */
unsigned int** rays_nodes_visited;   /* number of mt nodes visited by each ray */
unsigned int** rays_sphere_tests;    /* number of sphere tests performed for this ray */
unsigned int** rays_triangle_tests;  /* number of triangle tests performed for this ray */

unsigned int   cr_i;                 /* index of the ray currently being traced */
unsigned int   cr_j;

CLimage*   image;
CLtexture* texture;

/* rendering */
bool draw_mode_axis = true;
bool draw_mode_camera = true;
bool draw_mode_object = true;
bool draw_mode_object_wireframe = true;
bool draw_mode_object_spheres = false;
bool draw_mode_rays = true;
bool draw_mode_rays_hits = true;
bool draw_mode_image = true;

char polygon_string[XG_DEFAULT_STRING_LENGTH];

/* instrumentation */
unsigned int num_rays = 0;

XGList** adjacent_polygons;

static void add_triangle_test(void)
{
    rays_triangle_tests[cr_i][cr_j] = rays_triangle_tests[cr_i][cr_j] + 1;
}

static void add_sphere_test(void)
{
    rays_sphere_tests[cr_i][cr_j] = rays_sphere_tests[cr_i][cr_j] + 1;
}

static void add_nodes_visited(void)
{
    //printf("ray[%u][%u] visited node\n", cr_i, cr_j);

    rays_nodes_visited[cr_i][cr_j] = rays_nodes_visited[cr_i][cr_j] + 1;
}

static void print_instrumentation(void)
{
    unsigned int total_nodes_visited = 0;
    unsigned int total_triangle_tests = 0;
    unsigned int total_sphere_tests = 0;

    unsigned int hit_nodes_visited = 0;
    unsigned int hit_triangle_tests = 0;
    unsigned int hit_sphere_tests = 0;

    unsigned int miss_nodes_visited = 0;
    unsigned int miss_triangle_tests = 0;
    unsigned int miss_sphere_tests = 0;

    unsigned int total_hits = 0;
    unsigned int total_misses = 0;
    
    unsigned int i;
    unsigned int j;

    /* count totals for nodes_visited, triangle tests, sphere tests */
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    total_nodes_visited += rays_nodes_visited[i][j];
	    total_triangle_tests += rays_triangle_tests[i][j];
	    total_sphere_tests += rays_sphere_tests[i][j];

	    if (rays_hits[i][j])
	    {
		total_hits++;

		//printf("ray[%u][%u] hit : nv %u, tt %u, st %u\n", i, j, rays_nodes_visited[i][j], rays_triangle_tests[i][j], rays_sphere_tests[i][j]);

		hit_nodes_visited += rays_nodes_visited[i][j];
		hit_triangle_tests += rays_triangle_tests[i][j];
		hit_sphere_tests += rays_sphere_tests[i][j];
	    }
	    else
	    {
		total_misses++;

		miss_nodes_visited += rays_nodes_visited[i][j];
		miss_triangle_tests += rays_triangle_tests[i][j];
		miss_sphere_tests += rays_sphere_tests[i][j];
	    }
	}
    }

    printf("%u hits %u misses from (%u x %u) %u rays\n",
	   total_hits,
	   total_misses,
	   NUM_RAYS_X,
	   NUM_RAYS_Y,
	   num_rays);
    
    printf("total : %u nodes visited, %u sphere tests, %u triangle tests\n",
	   total_nodes_visited,
	   total_sphere_tests,
	   total_triangle_tests);
    printf("total : %f spheretests/ray, %f triangletests/ray\n",
	   (float) total_sphere_tests / (float) num_rays,
	   (float) total_triangle_tests / (float) num_rays);

    printf("hit : %u nodes visited, %u sphere tests, %u triangle tests\n",
	   hit_nodes_visited,
	   hit_sphere_tests,
	   hit_triangle_tests);
    printf("hit : %f spheretests/ray, %f triangletests/ray\n",
	   (float) hit_sphere_tests / (float) total_hits,
	   (float) hit_triangle_tests / (float) total_hits);

    printf("miss : %u nodes visited, %u sphere tests, %u triangle tests\n",
	   miss_nodes_visited,
	   miss_sphere_tests,
	   miss_triangle_tests);
    printf("miss : %f spheretests/ray, %f triangletests/ray\n",
	   (float) miss_sphere_tests / (float) total_misses,
	   (float) miss_triangle_tests / (float) total_misses);
    
    /* counts */
    printf("%u & %u & %u & %u & %u & %u & %u & %u\n",
	   total_hits,
	   total_misses,
	   hit_sphere_tests,
	   miss_sphere_tests,
	   total_sphere_tests,
	   hit_triangle_tests,
	   miss_triangle_tests,
	   total_triangle_tests);

    /* averages */
    printf("%.2f & %.2f & %.2f & %.2f & %.2f & %.2f & %.2f & %.2f\n",
	   (float) total_hits / (float) num_rays,
	   (float) total_misses / (float) num_rays,
	   (float) hit_sphere_tests / (float) total_hits,
	   (float) miss_sphere_tests / (float) total_misses,
	   (float) total_sphere_tests / (float) num_rays,
	   (float) hit_triangle_tests / (float) total_hits,
	   (float) miss_triangle_tests / (float) total_misses,
	   (float) total_triangle_tests / (float) num_rays);

}

static void draw_object_spheres(void)
{
    unsigned int i;
    XGNode* node;
    
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	node = &xgmodel->merge_tree->nodes[i];
	
	if (node->depth == 0)
	{
	    if (node->triangle_bound.radius > 0.0f)
	    {
		glPushMatrix();
		glTranslatef(node->triangle_bound.origin.x, node->triangle_bound.origin.y, node->triangle_bound.origin.z);
		glutSolidSphere((GLdouble) node->triangle_bound.radius, 32, 32);
		glPopMatrix();
	    }
	    else
	    {
		glPointSize(2.0f);
		glBegin(GL_POINTS);
		glVertex3f(node->triangle_bound.origin.x, node->triangle_bound.origin.y, node->triangle_bound.origin.z);
		glEnd();
	    }
	}
    }
}

static void clut_render_ray_destination(CLUray* ray)
{
    CLvertex ray_destination;

    /* calculate ray destination */
    clCopyVertex(&ray_destination, &ray->origin);
    cluVertexAdd(&ray_destination, &ray->direction);

    glBegin(GL_POINTS);
    glVertex3fv((GLfloat*)&ray_destination);
    glEnd();
}

static void create_adjacent_polygons(void)
{
    unsigned int i = 0;
    unsigned int num_polygons;
    unsigned int num_vertices;

    unsigned int v0_index;
    unsigned int v1_index;
    unsigned int v2_index;

    /* calc number of polys */
    num_polygons = xglod->topology->mesh->primitivesets[0]->num_indices / 3;
    
    /* calc number of vertices */
    num_vertices = xglod->topology->mesh->num_vertices;

    /* make the lists array */
    adjacent_polygons = (XGList**) malloc (num_vertices * sizeof(XGList*));

    /* init each list */
    for (i = 0 ; i < num_vertices ; i++)
    {
	adjacent_polygons[i] = xg_list_new();
    }
    
    /* for each poly, find the verts, and add the poly to each verts list */
    for (i = 0 ; i < num_polygons ; i++)
    {
	v0_index = xglod->topology->mesh->primitivesets[0]->indices[3*i];
	v1_index = xglod->topology->mesh->primitivesets[0]->indices[3*i + 1];
	v2_index = xglod->topology->mesh->primitivesets[0]->indices[3*i + 2];
	
	xg_list_add_item_end(adjacent_polygons[v0_index], i);
	xg_list_add_item_end(adjacent_polygons[v1_index], i);
	xg_list_add_item_end(adjacent_polygons[v2_index], i);
    }

#if 0
    /* print */
    for (i = 0 ; i < num_vertices ; i++)
    {
	printf("vert %u :", i);
	xg_list_print(adjacent_polygons[i]);
	printf("\n");
    }
#endif

}

/*
  \brief Determines the intersection between a ray and a polygonal mesh

  \params 

  \returns false if no hit
*/
static bool ray_intersect_mesh(float* t, const CLUray* ray, const CLmesh* mesh)
{
    bool intersection = false;
    unsigned int i;
    CLprimitiveset* primitiveset;
    CLvertex result;
    
    *t = FLT_MAX;

    primitiveset = mesh->primitivesets[0];
    
    for (i = 0; i < primitiveset->num_indices; i+=3)
    {
	/* count */
	add_triangle_test();

	if (cluRayIntersectTriangle(&result, ray,
				    mesh->vertices
				    + primitiveset->indices[i],
				    mesh->vertices
				    + primitiveset->indices[i + 1],
				    mesh->vertices
				    + primitiveset->indices[i + 2]))
	{
	    if (result.x < *t) /* use near plane value? */
	    {
		*t = result.x;
		intersection = true;
	    }
	}
    }
    
    return intersection;
}

static bool ray_intersect_xgmodel(float* t, const CLUray* ray, const XGModel* xgmodel, unsigned int node_index)
{
    bool intercept;
    XGNode* this_node;
    float new_t = FLT_MAX;
    CLvertex result;

    CLmesh* mesh;
    CLprimitiveset* primitiveset;

    mesh = xgmodel->fine_topology->mesh;
    primitiveset = mesh->primitivesets[0];
    
#if 0
    printf("%s() : node %u (t = %f) \n", __FUNCTION__, node_index, *t);
#endif

    /* get a pointer to this node */
    this_node = &xgmodel->merge_tree->nodes[node_index];

    /* mark as visited */
    add_nodes_visited();
    
    /* determine intersection */
    add_sphere_test();
    intercept = cluRayIntersectSphere(&new_t, ray, &this_node->triangle_bound);
        
    /* if intercept is false, return false */
    if (!intercept)
    {
	return false;
    }
    
    /*
      if this is a leaf node, check the geometry within
      otherwise, check the node's children
    */
#if 0
    if (this_node->depth == 1)
#else
    if (xg_node_is_leaf(this_node) || (this_node->triangle_bound.radius < 0.0))
#endif
    {
#if 0
	return true;
#else
	XGListLink* iterator;
	
	//printf("node %u is leaf\n", node_index);
	
	/* check the geometry within the node */
	for (iterator = adjacent_polygons[this_node->vertex_index]->first ; iterator ; iterator = iterator->next)
	{
	    /* count this triangle test */
	    add_triangle_test();

	    intercept = cluRayIntersectTriangle(&result, ray,
						mesh->vertices
						+ primitiveset->indices[3 * iterator->item],
						mesh->vertices
						+ primitiveset->indices[3 * iterator->item + 1],
						mesh->vertices
						+ primitiveset->indices[3 * iterator->item + 2]);
	    
	    
	    if (!intercept)
	    {
		//printf("poly %u doesnt intersect, skipping\n", xg_list_item_data(iterator));
		continue;
	    }
	    else
	    {
		//printf("poly %u does intersect\n", xg_list_item_data(iterator));
	    }

	    /* temp hack for t value when no polys checked */
	    if (result.x < *t)
	    {
		//printf("updating poly %u t (%f)\n", xg_list_item_data(iterator), result.x);
		*t = result.x;
	    }
	    break;
	    
	}
	return intercept;
#endif
    }
    else
    {
	/* check this node's children */	
	bool   intersection = false;
	
	/* for each child */
	if (ray_intersect_xgmodel(t, ray, xgmodel, this_node->children[0]))
	{
	    intersection = true;
	}
	if (ray_intersect_xgmodel(t, ray, xgmodel, this_node->children[1]))
	{
	    intersection = true;
	}
	return intersection;
    }
}

static bool shoot_ray(float* t, const CLUray* ray)
{
    /* this one for MMT */
#if 1
    return ray_intersect_xgmodel(t, ray, xgmodel, xgmodel->merge_tree->num_nodes - 1);
#endif
    
    /* this one for polymesh */
#if 0
    return ray_intersect_mesh(t, ray, xgmodel->fine_topology->mesh);
#endif
}

static void shoot_rays(void)
{
    unsigned int i;
    unsigned int j;

    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	cr_i = i;
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    cr_j = j;
	    
	    /* shoot ray and record if the ray hits the target */
	    if (shoot_ray(&rays_ts[i][j], &rays[i][j]))
	    {
		rays_hits[i][j] = true;
	    }
	}
    }
}

static void create_rays(void)
{
    float        interval_x;
    float        interval_y;

    unsigned int i;
    unsigned int j;

    float        start_x;
    float        start_y;
    
    CLvertex ray_destination;
    
    /* setup rays array */
    rays = (CLUray**) malloc (NUM_RAYS_X * sizeof(CLUray*));
    
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	rays[i] = (CLUray*) malloc (NUM_RAYS_Y * sizeof(CLUray));
    }
    
    /* calc ray intervals */
    interval_x = SWEEP_X / NUM_RAYS_X;
    interval_y = SWEEP_Y / NUM_RAYS_Y;

    /* calc ray start location */
    start_x = -(SWEEP_X / 2.0f) + (interval_x / 2.0f);
    start_y = -(SWEEP_Y / 2.0f) + (interval_y / 2.0f);

    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    num_rays++;
	    
	    /* calc destination for this ray */
	    cluSetVertex(&ray_destination,
			 start_x + (interval_x * i), start_y + (interval_y * j), -1.0f + ray_origin.z);
	    
	    /* setup a ray */
	    cluSetRayOriginDestination(&rays[i][j],
				       &ray_origin,
				       &ray_destination);
	}
    }
    
    /* create rays_hits array */
    rays_hits = (bool**) malloc (NUM_RAYS_X * sizeof(bool*));
    
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	rays_hits[i] = (bool*) malloc (NUM_RAYS_Y * sizeof(bool));
    }
    
    /* initialise rays_hits[][] to false */
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    rays_hits[i][j] = false;
	}
    }

    /* create rays_ts */
    rays_ts = (float**) malloc (NUM_RAYS_X * sizeof(float*));
    
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	rays_ts[i] = (float*) malloc (NUM_RAYS_Y * sizeof(float));
    }

    /* initialise rays_ts[][] to FLT_MAX */
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    rays_ts[i][j] = FLT_MAX;
	}
    }

    /* create rays_nodes_visited */
    rays_nodes_visited = (unsigned int**) malloc (NUM_RAYS_X * sizeof(unsigned int*));
    
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	rays_nodes_visited[i] = (unsigned int*) malloc (NUM_RAYS_Y * sizeof(unsigned int));
    }

    /* initialise rays_nodes_visited[][] to zero */
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    rays_nodes_visited[i][j] = 0;
	}
    }

    /* create rays_triangle_tests */
    rays_triangle_tests = (unsigned int**) malloc (NUM_RAYS_X * sizeof(unsigned int*));
    
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	rays_triangle_tests[i] = (unsigned int*) malloc (NUM_RAYS_Y * sizeof(unsigned int));
    }

    /* initialise rays_triangle_tests[][] to zero */
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    rays_triangle_tests[i][j] = 0;
	}
    }

    /* create rays_sphere_tests */
    rays_sphere_tests = (unsigned int**) malloc (NUM_RAYS_X * sizeof(unsigned int*));
    
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	rays_sphere_tests[i] = (unsigned int*) malloc (NUM_RAYS_Y * sizeof(unsigned int));
    }

    /* initialise rays_sphere_tests[][] to zero */
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    rays_sphere_tests[i][j] = 0;
	}
    }
}

static void draw_rays(void)
{
    unsigned int i;
    unsigned int j;

    /* draw rays */
    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    if (rays_hits[i][j])
	    {
		glColor3f(0.0f, 1.0f, 0.0f);
	    }
	    else
	    {
		glColor3f(1.0f, 0.0f, 0.0f);
	    }
	    
	    /* draw the ray */
#if 1
	    clut_render_ray_destination(&rays[i][j]);
#else
	    clut_render_ray(&rays[i][j]);
#endif
	}
    }
}

static void draw_camera(void)
{
    glEnable(GL_LIGHTING);

    /* draw camera */
    /* box */
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.075f);
    glutSolidCube(0.1f);
    glPopMatrix();

    /* cone */
    glutSolidCone(0.05, 0.05, 32, 32);

    glLineWidth(3.0f);
    glDisable(GL_LIGHTING);

    glColor3f(1.0f, 0.0f, 1.0f);

    /* draw view frustum */
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(-0.5f, -0.5f, -1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.5f, -0.5f, -1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.5f, 0.5f, -1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(-0.5f, 0.5f, -1.0f);
    glEnd();

    /* draw viewport on viewplane */
    glBegin(GL_LINE_LOOP);
    glVertex3f(-0.5f, -0.5f, -1.0f);
    glVertex3f(0.5f, -0.5f, -1.0f);
    glVertex3f(0.5f, 0.5f, -1.0f);
    glVertex3f(-0.5f, 0.5f, -1.0f);
    glEnd();

    glLineWidth(1.0f);
}

static void draw_rays_ts(void)
{
    unsigned int i;
    unsigned int j;

    CLvertex t;

    for (i = 0 ; i < NUM_RAYS_X ; i++)
    {
	for (j = 0 ; j < NUM_RAYS_Y ; j++)
	{
	    /* only draw the rays that hit */
	    if (rays_hits[i][j])
	    {
		cluSetVertexRayT(&t, &rays[i][j], rays_ts[i][j]);
		
		glBegin(GL_POINTS);
		glVertex3f(t.x, t.y, t.z);
		glEnd();
	    }
	}
    }
}

static void draw_sprite()
{
    glPushMatrix();
   
    /* translate */
    glTranslatef(0.0f, 0.0f, 1.5f);
   
    /* white color */
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    /* draw */
    glBegin(GL_QUADS);
    
    glTexCoord2f(1.0f,0.0f);
    glVertex3f(-0.5, 0.5, 0.0f);
    
    glTexCoord2f(0.0f,0.0f);
    glVertex3f(-0.5, -0.5, 0.0f);
    
    glTexCoord2f(0.0f,1.0f);
    glVertex3f(0.5, -0.5, 0.0f);
    
    glTexCoord2f(1.0f,1.0f);
    glVertex3f(0.5, 0.5, 0.0f);
    
    glEnd();
    
    glPopMatrix();
}



void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glPushMatrix();

    /* orient the scene correctly */
    clut_motion_translate();
    clut_motion_rotate();

    if (draw_mode_axis)
    {
	/* draw the origin */
	glDisable(GL_LIGHTING);
	clut_render_axis(1.0f);
    }

    if (draw_mode_rays)
    {
	/* draw rays */
	glDisable(GL_LIGHTING);
	glPushMatrix();
	glTranslatef(object_origin.x, object_origin.y, object_origin.z);
	draw_rays();
	glPopMatrix();
    }

    if (draw_mode_camera)
    {
	/* draw the camera */
	draw_camera();
    }

    if (draw_mode_object)
    {
	/* draw the object */
	glEnable(GL_LIGHTING);
	glPushMatrix();
	glTranslatef(object_origin.x, object_origin.y, object_origin.z);
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	clRenderMeshVisible(xglod->topology->mesh, (const bool**)xglod->active_polygons);
	glPopMatrix();
    }

    /* draw object wireframe */
    if (draw_mode_object_wireframe)
    {
	glDisable(GL_LIGHTING);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_LINE_SMOOTH);
	glColor4f (0.0, 0.0, 0.0, 1.0f);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	clDisable(CL_COLOURS);
	glPushMatrix();
	glTranslatef(object_origin.x, object_origin.y, object_origin.z);
	clRenderMeshVisible(xglod->topology->mesh, (const bool**)xglod->active_polygons);
	glPopMatrix();
	clEnable(CL_COLOURS);
	glDisable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_BLEND);

	glEnable(GL_LIGHTING);
    }

    /* draw object spheres */
    if (draw_mode_object_spheres)
    {
	glDisable(GL_LIGHTING);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_LINE_SMOOTH);
	glColor4f (0.0, 0.0, 1.0, 0.1f);

	clDisable(CL_COLOURS);
	glPushMatrix();
	glTranslatef(object_origin.x, object_origin.y, object_origin.z);
	draw_object_spheres();
	glPopMatrix();
	clEnable(CL_COLOURS);
	glDisable(GL_LINE_SMOOTH);

	glDisable(GL_BLEND);

	glEnable(GL_LIGHTING);
    }

    if (draw_mode_rays_hits)
    {
	/* draw ray ts */
	glDisable(GL_LIGHTING);
	glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
	glPushMatrix();
	glTranslatef(object_origin.x, object_origin.y, object_origin.z);
	draw_rays_ts();
	glPopMatrix();
    }
    
    if (draw_mode_image)
    {
	/* draw the image */
	glDisable(GL_LIGHTING);
	glEnable(GL_TEXTURE_2D);
	clLoadTexture(texture);
	draw_sprite();
	glDisable(GL_TEXTURE_2D);
    }

#if 0
    /* draw polygon indices */
    glPushMatrix();
    glTranslatef(object_origin.x, object_origin.y, object_origin.z);
    {
	unsigned int i;
	CLvertex* vertex0;
	CLvertex* vertex1;
	CLvertex* vertex2;
	CLvertex  mid_point;
	CLnormal  normal;

	for (i = 0 ; i < xglod->topology->mesh->primitivesets[0]->num_indices ; i+=3)
	{
	    vertex0 = xglod->topology->mesh->vertices + xglod->topology->mesh->primitivesets[0]->indices[i];
	    vertex1 = xglod->topology->mesh->vertices + xglod->topology->mesh->primitivesets[0]->indices[i+1];
	    vertex2 = xglod->topology->mesh->vertices + xglod->topology->mesh->primitivesets[0]->indices[i+2];
	    
	    /* find a mid point by averaging vertices */
	    mid_point.x = (vertex0->x + vertex1->x + vertex2->x) / 3;
	    mid_point.y = (vertex0->y + vertex1->y + vertex2->y) / 3;
	    mid_point.z = (vertex0->z + vertex1->z + vertex2->z) / 3;
	    
	    /* calc normal */
	    cluSetNormalTriangle(&normal, vertex0, vertex1, vertex2);
	    
	    /* scale by normal */
	    cluNormalScale(&normal, 0.2f);
	    cluVertexAdd(&mid_point, &normal);
	    
	    /* draw the index */
	    glPushMatrix();
	    glTranslatef(mid_point.x, mid_point.y, mid_point.z);
	    sprintf(polygon_string, "%u", i/3);
	    glRasterPos2f(0.0f, 0.0f);
	    drawstring(GLUT_BITMAP_8_BY_13, polygon_string);
	    glPopMatrix();
	}
    }
    glPopMatrix();
#endif    

    glPopMatrix();

    glFlush();
    glutSwapBuffers();
}

static void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
    case 'p':
	clut_motion_print();
	printf("zoom = %f\n", clut_get_zoom());
	break;

    case 'a':
	draw_mode_axis = !draw_mode_axis;
	glutPostRedisplay();
	break;

    case 'c':
	draw_mode_camera = !draw_mode_camera;
	glutPostRedisplay();
	break;

    case 'o':
	draw_mode_object = !draw_mode_object;
	glutPostRedisplay();
	break;

    case 'w':
	draw_mode_object_wireframe = !draw_mode_object_wireframe;
	glutPostRedisplay();
	break;

    case 'r':
	draw_mode_rays = !draw_mode_rays;
	glutPostRedisplay();
	break;

    case 'h':
	draw_mode_rays_hits = !draw_mode_rays_hits;
	glutPostRedisplay();
	break;

    case 'i':
	draw_mode_image = !draw_mode_image;
	glutPostRedisplay();
	break;

    case '0':
	clut_motion_set(0.0f, 0.0f, 0.0f);
	clut_set_zoom(2.5f);
	glutPostRedisplay();
	break;

    case '1':
	clut_motion_set(0.0f, 0.0f, 0.0f);
	clut_set_zoom(3.5f);
	glutPostRedisplay();
	break;

    case '2':
	clut_motion_set(0.0f, 0.0f, 0.0f);
	clut_set_zoom(5.0f);
	glutPostRedisplay();
	break;

    case '3':
	clut_motion_set(0.0f, 0.0f, 0.0f);
	clut_set_zoom(7.5f);
	glutPostRedisplay();
	break;

    case 27:
	/* Esc quits the program */
	exit(0);
	break;
    }
}

static void init(void)
{
    /* open the file and read the xgmodel */
    printf("reading xgmodel\n");
    in_file = fopen(filename, "r");
    xgmodel = xg_model_default(xg_model_new());
    xg_model_read(xgmodel, in_file);
    fclose(in_file);
    printf("done\n");

    /* get the original fine detail model as a XGLod */
    printf("generating an initial LOD\n");
    xglod = xg_model_get_highest_LOD(xgmodel);
    printf("done\n");

    create_adjacent_polygons();
    
    /* setup object origin */
    object_origin.x = 0.0f;
    object_origin.y = 0.0f;
    object_origin.z = -2.0f;
    
    /* setup ray origin */
    ray_origin.x = -object_origin.x;
    ray_origin.y = -object_origin.y;
    ray_origin.z = -object_origin.z;

    /* set initial zoom */
    clut_set_zoom(4.0f);
#if 1
    clut_motion_set(0.38f, 2.56f, 0.0f);
#else
    clut_motion_set(0.0f, 1.5f, 0.0f);
#endif

    glPointSize(2.0f);

    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);

    glEnable(GL_DEPTH_TEST);

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    /* create the rays */
    create_rays();

    /* do the raytrace */
    printf("trace rays\n");
    {
	int time;
	int timebase;

	timebase = glutGet(GLUT_ELAPSED_TIME);
	shoot_rays();
	time = glutGet(GLUT_ELAPSED_TIME);
	
	printf("done (%dms)\n", time-timebase);
    }

    /* print instrumentation variables */
    print_instrumentation();

    /* debug */
    exit(0);
    
    /* create an image */
    printf("create image\n");
    image = clDefaultImage(clNewImage());
    image->width = NUM_RAYS_X;
    image->height = NUM_RAYS_Y;
    image->format = GL_RGB;
    image->type = GL_UNSIGNED_BYTE;
    image->data = (void*) malloc (image->width * image->height * 3 * sizeof(GLubyte));
    printf("done\n");

    /* update the image with the rays_hits results */
    printf("update image\n");
    {
	unsigned int i;
	unsigned int j;
	GLubyte* image_data = (GLubyte*) image->data;
	unsigned int num_rays = 0;

	for (i = 0 ; i < NUM_RAYS_X ; i++)
	{
	    for (j = 0 ; j < NUM_RAYS_Y ; j++)
	    {
		if (!rays_hits[i][j])
		{
#if 0
		    image_data[3 * (i * NUM_RAYS_X + j)    ] = 0;
		    image_data[3 * (i * NUM_RAYS_X + j) + 1] = 0;
		    image_data[3 * (i * NUM_RAYS_X + j) + 2] = 0;
#else
		    image_data[3 * num_rays    ] = 0;
		    image_data[3 * num_rays + 1] = 0;
		    image_data[3 * num_rays + 2] = 0;
#endif
		}
		else
		{
#if 0
		    image_data[3 * (i * NUM_RAYS_X + j)    ] = 255;
		    image_data[3 * (i * NUM_RAYS_X + j) + 1] = 255;
		    image_data[3 * (i * NUM_RAYS_X + j) + 2] = 255;
#else
		    image_data[3 * num_rays    ] = 255;
		    image_data[3 * num_rays + 1] = 255;
		    image_data[3 * num_rays + 2] = 255;
#endif
		}

#if 0		
		printf("(%u, %u) set positions (%u, %u, %u)\n",
		       i,
		       j,
		       3 * num_rays,
		       3 * num_rays + 1,
		       3 * num_rays + 2);
#endif

		num_rays++;
	    }
	}
    }
    printf("done\n");
    
    /* create a texture from the image */
    printf("create texture\n");
    texture = cluSetTextureImage(clDefaultTexture(clNewTexture()), image);
    /* clPrintTexture(texture); */
    printf("done\n");
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(0,0);
    glutCreateWindow(argv[0]);
    
    clut_register_callbacks();

    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);

    if (argc < 2)
    {
	printf("usage: %s filename\n", argv[0]);
	exit(1);
    }

    filename = argv[1];

    init();

    glutMainLoop();
    
    return 0;
}
