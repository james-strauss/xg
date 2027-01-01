/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : Load a XGModel, then render it in a number of ways.
*/

#include <cl.h>
#include <clu.h>
#include <clio.h>

#include <xg.h>

#ifdef __LINUX__
#include <GL/glut.h>
#endif

#ifdef __APPLE__
#include <GLUT/glut.h>
#endif

#define XG_DRAW_NONE                    0
#define XG_DRAW_MODEL                   (1<<0)
#define XG_DRAW_WIREFRAME               (1<<1)
#define XG_DRAW_VIEW                    (1<<2)
#define XG_DRAW_VERTEX_NORMALS          (1<<3)
#define XG_DRAW_POLYGON_NORMALS         (1<<4)
#define XG_DRAW_ACTIVE_VERTEX_BOUNDS    (1<<5)
#define XG_DRAW_VERTEX_BOUNDS           (1<<6)
#define XG_DRAW_ACTIVE_TRIANGLE_BOUNDS  (1<<7)
#define XG_DRAW_TRIANGLE_BOUNDS         (1<<8)
#define XG_DRAW_NORMAL_CONES            (1<<9)
#define XG_DRAW_EDGES                   (1<<10)
#define XG_DRAW_AXIS                    (1<<11)
#define XG_DRAW_INFORMATION             (1<<12)
#define XG_DRAW_VERTEX_INDICES          (1<<13)
#define XG_DRAW_NODE_INDICES            (1<<14)
#define XG_DRAW_EDGE_INDICES            (1<<15)
#define XG_DRAW_POLYGON_INDICES         (1<<16)
#define XG_DRAW_LEAF_NODES              (1<<17)
#define XG_DRAW_ROOT_NODES              (1<<18)
#define XG_DRAW_LEAFROOT_NODES          (1<<19)
#define XG_DRAW_INTERNAL_NODES          (1<<20)
#define XG_DRAW_NODES_VISIBILITY        (1<<21)
#define XG_DRAW_NEXT_COLLAPSES          (1<<22)
#define XG_DRAW_NEXT_SPLITS             (1<<23)
#define XG_DRAW_ALL                     -1

const GLdouble     XGM_VIEW_CONE_SIZE = 1.0;
const GLdouble     XGM_NODE_SIZE = 0.005;
const GLdouble     XGM_NORMAL_LENGTH = 0.05;

const GLint        XGM_SPHERE_SLICES = 8;
const GLint        XGM_SPHERE_STACKS = 8;

const GLfloat      XGM_INDEX_OFFSET = 0.01;
const GLfloat      XGM_MOVEMENT_STEP = 0.02;

CLenum             xg_draw = XG_DRAW_NONE;

XGView*            view;
/* BATCH 4 (C10, session 21): xg_view_*_scale() interprets its argument
 * as the ABSOLUTE view-cone half-angle in DEGREES (the whole Clean3D/XG
 * cone algebra is degrees - see doc/XG-REVIEW.md C10 audit). The old
 * 0.2f + 0.1f steps turned the 45-degree default into a sub-degree
 * pinhole on the first keypress, collapsing LOD selection. */
float              view_scale = 45.0f;
XGInstrumentation* ins;
CLlight            light0;                                 /* lights for in front of and behind the object */
CLlight            light1;
CLmaterial*        material;
CLmodel*           model;
CLcontext*         context;

XGModel*           xgmodel;
XGLod*             xglod;

FILE*              in_file;

char*              status_strings[5];           /* strings with information on current viewing conditions */
char*              opengl_strings[3];           /* strings with opengl renderer, vendor and version information */

GLuint             vertex_normals_display_list;
GLuint             polygon_normals_display_list;
GLuint             active_vertex_bounds_display_list;
GLuint             vertex_bounds_display_list;
GLuint             active_triangle_bounds_display_list;
GLuint             triangle_bounds_display_list;
GLuint             normal_cones_display_list;
GLuint             normal_cone_directions_display_list;
GLuint             edges_display_list;
GLuint             leaf_nodes_display_list;
GLuint             root_nodes_display_list;
GLuint             internal_nodes_display_list;
GLuint             nodes_visibility_display_list;
GLuint             next_collapses_display_list;
GLuint             next_splits_display_list;

CLcolour           default_edge_colour;
CLcolour           tecc_edge_colour;
CLcolour           tecc_collapse_colour;
CLcolour           foldover_collapse_colour;

CLcolour           vis_unknown_node_colour;
CLcolour           invisible_outside_view_volume_node_colour;
CLcolour           invisible_backfacing_normals_node_colour;
CLcolour           invisible_insufficient_screenspace_node_colour;
CLcolour           invisible_not_silhouette_node_colour;
CLcolour           visible_partial_node_colour;
CLcolour           visible_node_colour;

unsigned int       master_depth; /* the depth nodes in merge tree from which to render bounding spheres */
float              total_volume; /* the total volume of the bounding spheres in every node of the merge tree */

/*!
  \brief Calculate and print the quality of triangles in the current xglod.
*/
static void xg_lod_print_quality(void)
{
    CLmesh*      mesh;       /* fast pointers to the mesh */
    GLuint*      indices;    /* and indices arrays */
    
    unsigned int active_poly_count = 0;
    unsigned int current_poly = 0;

    float*       poly_quality;

    unsigned int i;

    CL_FUNCENTRY();
    
    mesh = xglod->topology->mesh;
    indices = mesh->primitivesets[0]->indices;

    /* count the number of active_polygons */
    for (i = 0 ; i < xglod->size_active_polygons ; i++)
    {
	if (xglod->active_polygons[0][i])
	{
	    active_poly_count++;
	}
    }

    /* malloc an array to hold the qualitys */
    poly_quality = (float*) malloc (active_poly_count * sizeof(float));

    /* calc qualitys and add to array */
    for (i = 0 ; i < xglod->size_active_polygons ; i++)
    {
	if (xglod->active_polygons[0][i])
	{
	    poly_quality[current_poly] = triangle_quality(mesh->vertices + indices[3*i],
							  mesh->vertices + indices[3*i+1],
							  mesh->vertices + indices[3*i+2]) ;
	    
	    current_poly++;
	}
    }
    
    xg_instrumentation_calc_stats_float(active_poly_count, poly_quality);

    CL_FUNCEXIT();
}

/*!
  \brief Enables the various draw modes available in the XG library.

  \param e The enumeration of the feature you draw mode you wish to enable.

  \todo Should not be in the library, this should be part of the xgmrender program.
*/
static void xg_draw_enable(CLenum e)
{
    xg_draw |= e;
}

/*!
  \brief Disables the various draw modes available in the XG library.

  \param e The enumeration of the feature you draw mode you wish to disable.

  \todo Should not be in the library, this should be part of the xgmrender program.
*/
static void xg_draw_disable(CLenum e)
{
    xg_draw &= ~e;
}

/*!
  \brief Check if a draw mode is in use.

  \param e The enumeration of the feature you draw mode you wish to check.

  \todo Should not be in the library, this should be part of the xgmrender program.
*/
static bool xg_draw_is_enabled(CLenum e)
{
    if (e == XG_DRAW_ALL)
    {
	return ((xg_draw & e) == -1);
    }
    else
    {
	return CL_BOOLEAN(xg_draw & e);
    }
}

/*!
  \todo Documentation and comments.
*/
static void init_opengl_strings(void)
{
    opengl_strings[0] = (char *) malloc (strlen((char *)glGetString(GL_RENDERER)) * sizeof(char));
    opengl_strings[1] = (char *) malloc (strlen((char *)glGetString(GL_VENDOR)) * sizeof(char));
    opengl_strings[2] = (char *) malloc (strlen((char *)glGetString(GL_VERSION)) * sizeof(char));
    
    sprintf(opengl_strings[0], "%s", (char *)glGetString(GL_RENDERER));
    sprintf(opengl_strings[1], "%s", (char *)glGetString(GL_VENDOR));
    sprintf(opengl_strings[2], "%s", (char *)glGetString(GL_VERSION));
}

static void delete_opengl_strings(void)
{
    free(opengl_strings[0]);
    free(opengl_strings[1]);
    free(opengl_strings[2]);
}

static void init_status_strings(void)
{
    status_strings[0] = (char *) malloc (XG_DEFAULT_STRING_LENGTH * sizeof(char));
    sprintf(status_strings[0], " ");
    status_strings[1] = (char *) malloc (XG_DEFAULT_STRING_LENGTH * sizeof(char));
    sprintf(status_strings[1], " ");
    status_strings[2] = (char *) malloc (XG_DEFAULT_STRING_LENGTH * sizeof(char));
    sprintf(status_strings[2], " ");
    status_strings[3] = (char *) malloc (XG_DEFAULT_STRING_LENGTH * sizeof(char));
    sprintf(status_strings[3], " ");
    status_strings[4] = (char *) malloc (XG_DEFAULT_STRING_LENGTH * sizeof(char));
    sprintf(status_strings[4], " ");
}

static void update_status_strings(void)
{
    sprintf(status_strings[0], "VD LOD");
    sprintf(status_strings[1], "%u/%uv, %u/%ue, %u/%up",
	    xg_lod_get_level(xglod),
	    xg_model_max_level(xgmodel),
	    xg_topology_get_num_uncollapsed_edges(xglod->topology),
	    xg_topology_get_num_uncollapsed_edges(xgmodel->fine_topology),
	    xglod->num_active_polygons,
	    xglod->size_active_polygons);
}

static void delete_status_strings(void)
{
    free(status_strings[0]);
    free(status_strings[1]);
    free(status_strings[2]);
    free(status_strings[3]);
    free(status_strings[4]);
}

static void make_vertex_normals_display_list(void)
{
    CLmesh*     mesh;
    CLvertex*   vertex;
    XGNode*     node;
    CLvertex    temp_vertex;
    CLnormal    temp_normal;
    XGListLink* iterator;
    
    CL_FUNCENTRY();

    mesh = model->meshes[0];
    
    glNewList(vertex_normals_display_list, GL_COMPILE);
    
    printf("listid = %u\n", (unsigned int) vertex_normals_display_list);

    glColor4f(1.0f, 0.5f, 0.0f, 1.0f);
    
    glBegin(GL_LINES);
    
    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	node = &xgmodel->merge_tree->nodes[iterator->item];
	vertex = &mesh->vertices[node->vertex_index];
	
	clCopyVertex(&temp_vertex, vertex); 
	clCopyNormal(&temp_normal, &xgmodel->merge_tree->nodes[iterator->item].normal);
	cluNormalScale(&temp_normal, XGM_NORMAL_LENGTH);
	cluVertexAdd(&temp_vertex, &temp_normal);
	
	glVertex3fv((GLfloat *)vertex); 
	glVertex3fv((GLfloat *)&temp_vertex);
    }
    
    glEnd();
    glEndList();
    
    CL_FUNCEXIT();
}

static void make_polygon_normals_display_list(void)
{
    CLmesh*      mesh;
    CLnormal     normal;
    CLvertex     mid_point;
    CLvertex     scaled_point;
    GLuint*      indices;
    CLvertex*    vertex0;
    CLvertex*    vertex1;
    CLvertex*    vertex2;
    unsigned int i;

    CL_FUNCENTRY();
    
    mesh = xglod->topology->mesh;
    indices = mesh->primitivesets[0]->indices;

    glNewList(polygon_normals_display_list, GL_COMPILE);
    
    printf("listid = %u\n", (unsigned int) polygon_normals_display_list);

    /* polygon normals are drawn in yellow */
    glColor4f(1.0f, 1.0f, 0.0f, 1.0f);
    
    glBegin(GL_LINES);
    
    for (i = 0 ; i < xglod->size_active_polygons ; i++)
    {
	if (xglod->active_polygons[0][i])
	{
	    vertex0 = mesh->vertices + indices[3*i];
	    vertex1 = mesh->vertices + indices[3*i+1];
	    vertex2 = mesh->vertices + indices[3*i+2];
	    
	    /* find a mid point by averaging vertices */
	    mid_point.x = (vertex0->x + vertex1->x + vertex2->x) / 3;
	    mid_point.y = (vertex0->y + vertex1->y + vertex2->y) / 3;
	    mid_point.z = (vertex0->z + vertex1->z + vertex2->z) / 3;
	    
	    /* calc normal */
	    cluSetNormalTriangle(&normal, vertex0, vertex1, vertex2);
	    
	    /* clone mid point and scale by normal */
	    clCopyVertex(&scaled_point, &mid_point);
	    cluNormalScale(&normal, XGM_NORMAL_LENGTH);
	    cluVertexAdd(&scaled_point, &normal);
	    
	    /* glVertex() for mid point and scaled point */
	    glVertex3fv((GLfloat *)&mid_point);
	    glVertex3fv((GLfloat *)&scaled_point);
	}
    }
    
    glEnd();
    glEndList();
    
    CL_FUNCEXIT();
}

static void make_active_vertex_bounds_display_list(void)
{
    XGNode*      node;
    unsigned int nonzerocount;
    unsigned int zerocount;
    XGListLink*  iterator;
    
    CL_FUNCENTRY();

    glNewList(active_vertex_bounds_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) active_vertex_bounds_display_list);

    zerocount = 0;
    nonzerocount = 0;

    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	node = &xgmodel->merge_tree->nodes[iterator->item];

	if (node->vertex_bound.radius > 0.0f)
	{
	    nonzerocount++;
	    glPushMatrix();
	    glTranslatef(node->vertex_bound.origin.x, node->vertex_bound.origin.y, node->vertex_bound.origin.z);
	    glutSolidSphere((GLdouble) node->vertex_bound.radius, XGM_SPHERE_SLICES, XGM_SPHERE_STACKS);
	    glPopMatrix();		
	}
	else
	{
	    zerocount++;
	    glPointSize(4.0f);
	    glBegin(GL_POINTS);
	    glVertex3f(node->vertex_bound.origin.x, node->vertex_bound.origin.y, node->vertex_bound.origin.z);
	    glEnd();
	}
    }
    
    glEndList();
    
    printf("display list created with %u spheres, %u zero, %u non-zero\n",
	   zerocount + nonzerocount,
	   zerocount,
	   nonzerocount);    

    CL_FUNCEXIT();
}

/*!  \brief Show vertex bounds from all MT nodes that are of depth ==
  master_depth (a global var).
*/
static void make_vertex_bounds_display_list(void)
{
    XGNode*      node;
    unsigned int nonzerocount = 0;
    unsigned int zerocount = 0;
    unsigned int i;
    
    CL_FUNCENTRY();

    glNewList(vertex_bounds_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) vertex_bounds_display_list);

    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	node = &xgmodel->merge_tree->nodes[i];
	
	if (node->depth == master_depth)
	{
	    if (node->vertex_bound.radius > 0.0f)
	    {
		nonzerocount++;
		glPushMatrix();
		glTranslatef(node->vertex_bound.origin.x, node->vertex_bound.origin.y, node->vertex_bound.origin.z);
		glutSolidSphere((GLdouble) node->vertex_bound.radius, XGM_SPHERE_SLICES, XGM_SPHERE_STACKS);
		glPopMatrix();
	    }
	    else
	    {
		zerocount++;
		glPointSize(2.0f);
		glBegin(GL_POINTS);
		glVertex3f(node->vertex_bound.origin.x, node->vertex_bound.origin.y, node->vertex_bound.origin.z);
		glEnd();
	    }
	}
    }
    
    glEndList();
    
    printf("display list created with %u spheres, %u zero, %u non-zero\n",
	   zerocount + nonzerocount,
	   zerocount,
	   nonzerocount);

    CL_FUNCEXIT();
}


static void make_active_triangle_bounds_display_list(void)
{
    XGNode*      node;
    unsigned int nonzerocount = 0;
    unsigned int zerocount = 0;
    XGListLink*  iterator;
    
    CL_FUNCENTRY();

    glNewList(active_triangle_bounds_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) active_triangle_bounds_display_list);

    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	node = &xgmodel->merge_tree->nodes[iterator->item];

	if (node->triangle_bound.radius > 0.0f)
	{
	    nonzerocount++;
	    glPushMatrix();
	    glTranslatef(node->triangle_bound.origin.x, node->triangle_bound.origin.y, node->triangle_bound.origin.z);
	    glutSolidSphere((GLdouble) node->triangle_bound.radius, XGM_SPHERE_SLICES, XGM_SPHERE_STACKS);
	    glPopMatrix();
	}
	else
	{
	    zerocount++;
	    glPointSize(2.0f);
	    glBegin(GL_POINTS);
	    glVertex3f(node->triangle_bound.origin.x, node->triangle_bound.origin.y, node->triangle_bound.origin.z);
	    glEnd();
	}
    }
    
    glEndList();
    
    printf("display list created with %u spheres, %u zero, %u non-zero\n",
	   zerocount + nonzerocount,
	   zerocount,
	   nonzerocount);

    CL_FUNCEXIT();
}

/*!
  \brief Show triangle bounds from all MT nodes that are of depth ==
  master_depth (a global var).
*/
static void make_triangle_bounds_display_list(void)
{
    XGNode*      node;
    unsigned int nonzerocount = 0;
    unsigned int zerocount = 0;
    unsigned int i;
    
    CL_FUNCENTRY();

    glNewList(triangle_bounds_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) triangle_bounds_display_list);

    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	node = &xgmodel->merge_tree->nodes[i];

	if (node->depth == master_depth)
	{
	    if (node->triangle_bound.radius > 0.0f)
	    {
		nonzerocount++;
		glPushMatrix();
		glTranslatef(node->triangle_bound.origin.x, node->triangle_bound.origin.y, node->triangle_bound.origin.z);
		glutSolidSphere((GLdouble) node->triangle_bound.radius, XGM_SPHERE_SLICES, XGM_SPHERE_STACKS);
		glPopMatrix();
	    }
	    else
	    {
		zerocount++;
		glPointSize(2.0f);
		glBegin(GL_POINTS);
		glVertex3f(node->triangle_bound.origin.x, node->triangle_bound.origin.y, node->triangle_bound.origin.z);
		glEnd();
	    }
	}
    }
    
    glEndList();
    
    printf("display list created with %u spheres, %u zero, %u non-zero\n",
	   zerocount + nonzerocount,
	   zerocount,
	   nonzerocount);

    CL_FUNCEXIT();
}

/*!
  \brief 

  \note Uses idea from http://www.euclideanspace.com/maths/algebra/vectors/angleBetween/

  \todo Doesnt display wide cones well, see horse.xgm leafs
*/
static void make_normal_cones_display_list(void)
{
    CLUcone*     normal_cone;
    XGNode*      active_node;
    CLvertex     temp_vertex;
    CLnormal     temp_normal;
    XGListLink*  iterator;

    CL_FUNCENTRY();

    glNewList(normal_cones_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) normal_cones_display_list);

    iterator = xglod->active_nodes->first;
    while(iterator)
    {
	active_node = &xgmodel->merge_tree->nodes[iterator->item];
	normal_cone = &active_node->normal_cone;
	
	if (normal_cone->half_angle > 0.0f)
	{
	    glPushMatrix();

	    /* translate to the cone origin */
	    glTranslatef(normal_cone->origin.x, normal_cone->origin.y, normal_cone->origin.z);

	    /* align the cone correctly */
	    glRotatef(CL_RAD2DEG(-acos(normal_cone->direction.k)), normal_cone->direction.j, -normal_cone->direction.i, 0.0f);
	    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);

	    /* move the cone slightly */
	    glTranslatef(0.0f, 0.0f, -XGM_NORMAL_LENGTH);

	    /* render the cone */
	    glutSolidCone((2.0f * XGM_NORMAL_LENGTH * tan(CL_DEG2RAD(normal_cone->half_angle))), XGM_NORMAL_LENGTH, 6, 2);

	    glPopMatrix();		
	}
	else
	{
	    clCopyVertex(&temp_vertex, &normal_cone->origin); 
	    clCopyNormal(&temp_normal, &normal_cone->direction);
	    cluNormalScale(&temp_normal, XGM_NORMAL_LENGTH); 
	    cluVertexAdd(&temp_vertex, &temp_normal);

	    glBegin(GL_LINES);
	    glVertex3fv((GLfloat *)&normal_cone->origin); 
	    glVertex3fv((GLfloat *)&temp_vertex);
	    glEnd();
	}
	iterator = iterator->next;
    }

    glEndList();

    CL_FUNCEXIT();
}

static void make_edges_display_list(void)
{
    XGHalfEdge*  half_edges;
    unsigned int i;
    CLvertex     edge_midpoint;
    CLvertex*    start_vertex;
    CLvertex*    end_vertex;

    CL_FUNCENTRY();

    half_edges = xglod->topology->half_edges;

    glLineWidth(2.0f);

    glNewList(edges_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) edges_display_list);

    glBegin(GL_LINES);
    for (i = 0 ; i < xglod->topology->num_half_edges ; i++)
    {
	/* if the edge is not collapsed */
	if (!half_edges[i].collapsed)
	{
	    /* setup the start and end vertex pointers */
	    end_vertex = &xglod->topology->mesh->vertices[half_edges[i].end_vertex];
	    start_vertex = &xglod->topology->mesh->vertices[half_edges[half_edges[i].opposite].end_vertex];

	    /* set default colour of edge, can be overwritten by subsequent lines */
	    glColor3fv((GLfloat *) &default_edge_colour);

	    /* edges that would cause a foldover are drawn green */
	    if (xg_topology_edge_test_foldover_collapse(xglod->topology, i))
	    {
		glColor3fv((GLfloat *) &foldover_collapse_colour);
	    }
	    
	    /* edges that would cause a tecc edge are drawn yellow */
	    /*! \todo Temporarily lost this function */
#if 0
	    if (xg_topology_edge_test_TECC_collapse(xglod->topology, i))
	    {
		glColor3fv((GLfloat *) &tecc_collapse_colour);
	    }
#endif
	    /* edges that are tecc edges are drawn red */
	    if (xg_topology_edge_test_TECC(xglod->topology, i))
		glColor3fv((GLfloat *) &tecc_edge_colour);

	    /* find a midpoint */
	    cluSetVertex(&edge_midpoint, (start_vertex->x + end_vertex->x) / 2.0f, (start_vertex->y + end_vertex->y) / 2.0f, (start_vertex->z + end_vertex->z) / 2.0f);

	    /* draw the edge from midpoint to end vertex */
	    glVertex3fv((GLfloat*) &edge_midpoint);
	    glVertex3fv((GLfloat*) end_vertex);
	}
    }
    glEnd();

    glEndList();

    CL_FUNCEXIT();
}

static void make_leaf_nodes_display_list(void)
{
    XGNode*     node;
    XGListLink* iterator;

    CL_FUNCENTRY();
    
    glNewList(leaf_nodes_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) leaf_nodes_display_list);

    glPointSize(5.0f);	  
    glColor3f(0.0f, 0.0f, 1.0f);

    glBegin(GL_POINTS);    
    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	node = &xgmodel->merge_tree->nodes[iterator->item];

	if (node->type == XG_NODE_TYPE_LEAF || node->type == XG_NODE_TYPE_LEAFROOT)
	    glVertex3fv((GLfloat *) &node->normal_cone.origin);
    }
    glEnd();

    glEndList();

    CL_FUNCEXIT();
}

static void make_root_nodes_display_list(void)
{
    XGNode*     node;
    XGListLink* iterator;

    CL_FUNCENTRY();

    glNewList(root_nodes_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) root_nodes_display_list);

    glPointSize(5.0f);	  
    glColor3f(1.0f, 0.0f, 0.0f);

    glBegin(GL_POINTS);    
    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	node = &xgmodel->merge_tree->nodes[iterator->item];

	if (node->type == XG_NODE_TYPE_ROOT || node->type == XG_NODE_TYPE_LEAFROOT)
	    glVertex3fv((GLfloat *) &node->normal_cone.origin);
    }
    glEnd();

    glEndList();

    CL_FUNCEXIT();
}

static void make_internal_nodes_display_list(void)
{
    XGNode*     node;
    XGListLink* iterator;

    CL_FUNCENTRY();

    glNewList(internal_nodes_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) internal_nodes_display_list);
    
    glPointSize(5.0f);
    glColor3f(0.0f, 1.0f, 0.0f);

    glBegin(GL_POINTS);    
    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	node = &xgmodel->merge_tree->nodes[iterator->item];
	    
	if (node->type == XG_NODE_TYPE_INTERNAL)
	{
	    /* printf("node %u is internal\n", iterator->item); */
	    glVertex3fv((GLfloat *) &node->normal_cone.origin);
	}
    }
    glEnd();
	
    glEndList();

    CL_FUNCEXIT();
}



static void make_nodes_visibility_display_list(void)
{
    XGNode*     node;
    XGListLink* iterator;

    CL_FUNCENTRY();

    glNewList(nodes_visibility_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) nodes_visibility_display_list);

    glPointSize(5.0f);

    glBegin(GL_POINTS);

    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	node = &xgmodel->merge_tree->nodes[iterator->item];

	/* change colour */
	switch (view->xg_view_node_visibility(xglod, iterator->item, ins))
	{
	case XG_VIS_UNKNOWN:
	    glColor4fv((GLfloat*) &vis_unknown_node_colour);
	    break;

	case XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME:
	    glColor4fv((GLfloat*) &invisible_outside_view_volume_node_colour);
	    break;

	case XG_VIS_INVISIBLE_BACKFACING_NORMALS:
	    glColor4fv((GLfloat*) &invisible_backfacing_normals_node_colour);
	    break;

	case XG_VIS_INVISIBLE_INSUFFICIENT_SCREENSPACE:
	    glColor4fv((GLfloat*) &invisible_insufficient_screenspace_node_colour);
	    break;

	case XG_VIS_INVISIBLE_NOT_SILHOUETTE:
	    glColor4fv((GLfloat*) &invisible_not_silhouette_node_colour);
	    break;

	case XG_VIS_VISIBLE_PARTIAL:
	    glColor4fv((GLfloat*) &visible_partial_node_colour);
	    break;

	case XG_VIS_VISIBLE:
	    glColor4fv((GLfloat*) &visible_node_colour);
	    break;

	default:
	    printf("%s() : ERROR : unrecognised visibility type\n", __FUNCTION__);
	    exit(1);
	}

	glVertex3fv((GLfloat *) &node->normal_cone.origin);

	iterator = iterator->next;
    }
    glEnd();

    glEndList();

    CL_FUNCEXIT();
}

static void make_next_collapses_display_list(void)
{
    XGNode*      node;
    unsigned int parent_collapsed_edge_index;
    XGHalfEdge*  half_edges;
    CLvertex*    vertices;
    XGListLink*  iterator;
    
    CL_FUNCENTRY();

    /* get a fast pointer to the half_edges and vertices array */
    half_edges = xglod->topology->half_edges;
    vertices   = xglod->topology->mesh->vertices;

    glNewList(next_collapses_display_list, GL_COMPILE);

    printf("listid = %u\n", (unsigned int) next_collapses_display_list);
    
    glLineWidth(3.0f);
    glColor4f(1.0f, 0.0f, 0.0f, 1.0f);

    glBegin(GL_LINES);

    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	/* get a pointer to this active node */
	node = &xgmodel->merge_tree->nodes[iterator->item];
	
	/* skip roots and leafroots, they dont have a parent */
	if (node->type == XG_NODE_TYPE_ROOT || node->type == XG_NODE_TYPE_LEAFROOT)
	{
	    continue;
	}
	
	/* get the collapsed_edge_index of the parent */
	parent_collapsed_edge_index = xgmodel->merge_tree->nodes[node->parent_index].collapsed_edge_index;
	
	/* draw the parent's collapsed edge */
	glVertex3fv((GLfloat*) &vertices[half_edges[half_edges[parent_collapsed_edge_index].opposite].end_vertex]);
	glVertex3fv((GLfloat*) &vertices[half_edges[parent_collapsed_edge_index].end_vertex]);
    }
    glEnd();
    
    /* reset line width */
    glLineWidth(1.0f);
    
    glEndList();

    CL_FUNCEXIT();
}

static void make_next_splits_display_list(void)
{
    XGListLink* iterator;
    XGNode*     node;
    XGNode*     child0;
    XGNode*     child1;
    
    CL_FUNCENTRY();

    glNewList(next_splits_display_list, GL_COMPILE);
    
    printf("listid = %u\n", (unsigned int) next_splits_display_list);

    glLineWidth(3.0f);
    glColor4f(0.0f, 0.0f, 1.0f, 1.0f);
    
    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	/* get a pointer to this active node */
	node = &xgmodel->merge_tree->nodes[iterator->item];
	
	/* watch out for leaves, we cant check their children, they have none */
	if (node->type == XG_NODE_TYPE_LEAF || node->type == XG_NODE_TYPE_LEAFROOT)
	{
	    CL_ERROR("active node %u is of type %s\n", iterator->item, xg_define_translate(node->type));
	}
	
	/* get a pointer to the parent */
	child0 = &xgmodel->merge_tree->nodes[node->children[0]];
	child1 = &xgmodel->merge_tree->nodes[node->children[1]];
	
	/* if node and its child have the same vertex_index, then do nothing, else draw a line between self and child */
	if (child0->vertex_index != node->vertex_index)
	{
	    glBegin(GL_LINES);
	    glVertex3fv((GLfloat*) &node->normal_cone.origin);
	    glVertex3fv((GLfloat*) &child0->normal_cone.origin);
	    glEnd();
	}

	if (child1->vertex_index != node->vertex_index)
	{
	    glBegin(GL_LINES);
	    glVertex3fv((GLfloat*) &node->normal_cone.origin);
	    glVertex3fv((GLfloat*) &child1->normal_cone.origin);
	    glEnd();
	}
    }
    glEndList();
    
    CL_FUNCEXIT();
}

static void init_display_lists()
{
    /* initialise the GL display lists */
    vertex_normals_display_list = glGenLists(1);
    polygon_normals_display_list = glGenLists(1);
    vertex_bounds_display_list = glGenLists(1);
    active_vertex_bounds_display_list = glGenLists(1);
    triangle_bounds_display_list = glGenLists(1);
    active_triangle_bounds_display_list = glGenLists(1);
    normal_cones_display_list = glGenLists(1);
    normal_cone_directions_display_list = glGenLists(1);
    edges_display_list = glGenLists(1);
    leaf_nodes_display_list = glGenLists(1);
    root_nodes_display_list = glGenLists(1);
    internal_nodes_display_list = glGenLists(1);
    nodes_visibility_display_list = glGenLists(1);
    next_collapses_display_list = glGenLists(1);
    next_splits_display_list = glGenLists(1);
}

static void make_display_lists()
{
    CL_FUNCENTRY();

    if (xg_draw_is_enabled(XG_DRAW_VERTEX_NORMALS))
	make_vertex_normals_display_list();
    if (xg_draw_is_enabled(XG_DRAW_POLYGON_NORMALS))
	make_polygon_normals_display_list();
    if (xg_draw_is_enabled(XG_DRAW_ACTIVE_VERTEX_BOUNDS))
	make_active_vertex_bounds_display_list();
    if (xg_draw_is_enabled(XG_DRAW_VERTEX_BOUNDS))
	make_vertex_bounds_display_list();
    if (xg_draw_is_enabled(XG_DRAW_ACTIVE_TRIANGLE_BOUNDS))
	make_active_triangle_bounds_display_list();
    if (xg_draw_is_enabled(XG_DRAW_TRIANGLE_BOUNDS))
	make_triangle_bounds_display_list();
    if (xg_draw_is_enabled(XG_DRAW_NORMAL_CONES))
	make_normal_cones_display_list();
    if (xg_draw_is_enabled(XG_DRAW_EDGES))
	make_edges_display_list();
    if (xg_draw_is_enabled(XG_DRAW_LEAF_NODES))
	make_leaf_nodes_display_list();
    if (xg_draw_is_enabled(XG_DRAW_ROOT_NODES))
	make_root_nodes_display_list();
    if (xg_draw_is_enabled(XG_DRAW_INTERNAL_NODES))
	make_internal_nodes_display_list();
    if (xg_draw_is_enabled(XG_DRAW_NODES_VISIBILITY))
	make_nodes_visibility_display_list();
    if (xg_draw_is_enabled(XG_DRAW_NEXT_COLLAPSES))
	make_next_collapses_display_list();
    if (xg_draw_is_enabled(XG_DRAW_NEXT_SPLITS))
	make_next_splits_display_list();

    CL_FUNCEXIT();
}

static void delete_display_lists()
{
    glDeleteLists(vertex_normals_display_list, 1);
    glDeleteLists(polygon_normals_display_list, 1);
    glDeleteLists(vertex_bounds_display_list, 1);
    glDeleteLists(triangle_bounds_display_list, 1);
    glDeleteLists(normal_cones_display_list, 1);
    glDeleteLists(normal_cone_directions_display_list, 1);
    glDeleteLists(edges_display_list, 1);
    glDeleteLists(leaf_nodes_display_list, 1);
    glDeleteLists(root_nodes_display_list, 1);
    glDeleteLists(internal_nodes_display_list, 1);
    glDeleteLists(nodes_visibility_display_list, 1);
    glDeleteLists(next_collapses_display_list, 1);
    glDeleteLists(next_splits_display_list, 1);
}


void menuXG(int value)
{
    bool is_enabled;
    
    if (xg_params_is_enabled(XG_PARAMS_PRINTFUNC))
    {
	printf("%s() : START\n", __FUNCTION__);
    }
    
    is_enabled = xg_draw_is_enabled(value);
    
    if (is_enabled)
    {
	xg_draw_disable(value);
    }
    else
    {
	xg_draw_enable(value);
    }
    
    if (!is_enabled)
    {
	switch(value)
	{
	case XG_DRAW_MODEL:
	    break;
	    
	case XG_DRAW_WIREFRAME:
	    xg_draw_disable(XG_DRAW_EDGES);
	    break;
	    
	case XG_DRAW_VIEW:
	    break;
	    
	case XG_DRAW_VERTEX_NORMALS:
	    make_vertex_normals_display_list();
	    break;
	    
	case XG_DRAW_POLYGON_NORMALS:
	    make_polygon_normals_display_list();
	    break;
	    
	case XG_DRAW_ACTIVE_VERTEX_BOUNDS:
	    make_active_vertex_bounds_display_list();
	    break;

	case XG_DRAW_VERTEX_BOUNDS:
	    make_vertex_bounds_display_list();
	    break;
	    
	case XG_DRAW_ACTIVE_TRIANGLE_BOUNDS:
	    make_active_triangle_bounds_display_list();
	    break;

	case XG_DRAW_TRIANGLE_BOUNDS:
	    make_triangle_bounds_display_list();
	    break;
	    
	case XG_DRAW_NORMAL_CONES:
	    make_normal_cones_display_list();
	    break;
	    
	case XG_DRAW_EDGES:
	    xg_draw_disable(XG_DRAW_WIREFRAME);
	    make_edges_display_list();
	    break;
	    
	case XG_DRAW_AXIS:
	    break;
	    
	case XG_DRAW_INFORMATION:
	    break;

	case XG_DRAW_VERTEX_INDICES:
	    break;

	case XG_DRAW_NODE_INDICES:
	    break;

	case XG_DRAW_EDGE_INDICES:
	    break;

	case XG_DRAW_POLYGON_INDICES:
	    break;
	    
	case XG_DRAW_LEAF_NODES:
	    make_leaf_nodes_display_list();
	    break;
	    
	case XG_DRAW_ROOT_NODES:
	    make_root_nodes_display_list();
	    break;
	    
	case XG_DRAW_LEAFROOT_NODES:
	    break;
	    
	case XG_DRAW_INTERNAL_NODES:
	    make_internal_nodes_display_list();
	    break;
	    
	case XG_DRAW_NODES_VISIBILITY:
	    make_nodes_visibility_display_list();
	    break;
	    
	case XG_DRAW_NEXT_COLLAPSES:
	    make_next_collapses_display_list();
	    break;
	    
	case XG_DRAW_NEXT_SPLITS:
	    make_next_splits_display_list();
	    break;
	    
	case XG_DRAW_ALL:
	    break;
	    
	default:
	    printf("%s() : Unrecognised draw type (value = %d)\n", __FUNCTION__, value);
	    exit(1);
	}
    }
    
    glutPostRedisplay();
    
    if (xg_params_is_enabled(XG_PARAMS_PRINTFUNC))
	printf("%s() : END\n", __FUNCTION__);
    
}

void initMenuXG(int menu_id)
{
    unsigned int i;
    int menuxg_id;
    
    unsigned int num_menuitems = 22;
    
    char* menuitems[] = {"XG_DRAW_MODEL",
			 "XG_DRAW_WIREFRAME",
			 "XG_DRAW_VIEW",
			 "XG_DRAW_VERTEX_NORMALS",
			 "XG_DRAW_POLYGON_NORMALS",
			 "XG_DRAW_ACTIVE_VERTEX_BOUNDS",
			 "XG_DRAW_VERTEX_BOUNDS",
			 "XG_DRAW_ACTIVE_TRIANGLE_BOUNDS",
			 "XG_DRAW_TRIANGLE_BOUNDS",
			 "XG_DRAW_NORMAL_CONES",
			 "XG_DRAW_EDGES",
			 "XG_DRAW_AXIS",
			 "XG_DRAW_INFORMATION",
			 "XG_DRAW_VERTEX_INDICES",
			 "XG_DRAW_NODE_INDICES",
			 "XG_DRAW_EDGE_INDICES",
			 "XG_DRAW_POLYGON_INDICES",
			 "XG_DRAW_LEAF_NODES",
			 "XG_DRAW_ROOT_NODES",
			 "XG_DRAW_LEAFROOT_NODES",
			 "XG_DRAW_INTERNAL_NODES",
			 "XG_DRAW_NODES_VISIBILITY",
			 "XG_DRAW_NEXT_COLLAPSES",
			 "XG_DRAW_NEXT_SPLITS",
			 "XG_DRAW_ALL"};
    
    
    int menucodes[]   = {XG_DRAW_MODEL,
			 XG_DRAW_WIREFRAME,
			 XG_DRAW_VIEW,
			 XG_DRAW_VERTEX_NORMALS,
			 XG_DRAW_POLYGON_NORMALS,
			 XG_DRAW_ACTIVE_VERTEX_BOUNDS,
			 XG_DRAW_VERTEX_BOUNDS,
			 XG_DRAW_ACTIVE_TRIANGLE_BOUNDS,
			 XG_DRAW_TRIANGLE_BOUNDS,
			 XG_DRAW_NORMAL_CONES,
			 XG_DRAW_EDGES,
			 XG_DRAW_AXIS,
			 XG_DRAW_INFORMATION,
			 XG_DRAW_VERTEX_INDICES,
			 XG_DRAW_NODE_INDICES,
			 XG_DRAW_EDGE_INDICES,
			 XG_DRAW_POLYGON_INDICES,
			 XG_DRAW_LEAF_NODES,
			 XG_DRAW_ROOT_NODES,
			 XG_DRAW_LEAFROOT_NODES,
			 XG_DRAW_INTERNAL_NODES,
			 XG_DRAW_NODES_VISIBILITY,
			 XG_DRAW_NEXT_COLLAPSES,
			 XG_DRAW_NEXT_SPLITS,
			 XG_DRAW_ALL};
    
    menuxg_id = glutCreateMenu(menuXG);
    
    for (i = 0; i < num_menuitems; i++)
    {
	glutAddMenuEntry(menuitems[i], menucodes[i]);
    }
    
    glutSetMenu(menu_id);
    glutAddSubMenu("XG options", menuxg_id);
}

void initMenu(void)
{
    int menu_id;

    menu_id = glutCreateMenu(0);
    
    glutAttachMenu(GLUT_RIGHT_BUTTON);
    
    initMenuXG(menu_id);
}

void init(void)
{
    /* setup the lights */
    cluSetLightSubtle(clDefaultLight(&light0));
    light0.position[2] = 10.0f;

    cluSetLightSubtle(clDefaultLight(&light1));
    light1.position[2] = -10.0f;
    cluSetNormal(&light1.spot_direction, 0.0f, 0.0f, 1.0f);
    light1.id = GL_LIGHT1;

    /* setup a material */
    material = clDefaultMaterial(clNewMaterial());

    /* open the file and read the xgmodel */
    in_file = fopen(xg_params_input_filename(), "r");
    if (in_file)
    {
	xgmodel = xg_model_default(xg_model_new());
	xg_model_read(xgmodel, in_file);
	fclose(in_file);
    }
    else
    {
	CL_ERROR("Cant open file %s\n", xg_params_input_filename());
	exit(1);
    }

    /* if testing, test the XGModel just read */
    if (!xg_model_test(xgmodel))
    {
	CL_ERROR("xgmodel failed test\n");
	exit(1);
    }

    /* get the merge_tree sphere volume */
    total_volume = xg_merge_tree_sphere_volume_total(xgmodel->merge_tree);

    /* get the original fine detail model as a XGLod */
    printf("generating an initial LOD\n");
    xglod = xg_model_get_highest_LOD(xgmodel);

    /* if testing, test the XGLod */
    if (!xg_lod_test(xglod))
    {
	CL_ERROR("xglod test fail\n");
	exit(1);
    }
	
    /* make context */;
    context = clDefaultContext(clNewContext());    
    clContextAddLight(context, &light0);
    clContextAddLight(context, &light1);
    clContextAddMaterial(context, material);

    printf("add mesh to model\n");
    model = clDefaultModel(clNewModel());
    clModelAddMesh(model, xglod->topology->mesh);
    model->meshes[0]->material_index = 0;

    printf("add model to context\n");
    clContextAddModel(context, model);

    printf("make view\n");
    view = xg_view_plane_setup(xg_view_default(xg_view_new()));

    /* debug */
    view->xg_view_print();
    /* end debug */

    printf("make instrumentation\n");
    ins = xg_instrumentation_default(xg_instrumentation_new());

    /* enable the draw mode */
    xg_draw_enable(XG_DRAW_MODEL);
    xg_draw_enable(XG_DRAW_WIREFRAME);
    xg_draw_enable(XG_DRAW_VIEW);
    xg_draw_enable(XG_DRAW_AXIS);
    xg_draw_enable(XG_DRAW_INFORMATION);

    /* disable the mesh display lists in case the model is too large for a display list */
    clDisable(CL_MESH_DISPLAY_LIST);

    /* glEnable(GL_CULL_FACE); */
    /* glFrontFace(GL_CCW); */

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    
    glEnable(GL_LIGHTING);
    glEnable(light0.id);
    glEnable(light1.id);

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    /* setup edge colours */
    cluSetColour(&default_edge_colour, 0.0f, 0.0f, 0.0f, 1.0f); /* black */
    cluSetColour(&tecc_edge_colour, 1.0f, 0.0f, 0.0f, 1.0f); /* red */
    cluSetColour(&tecc_collapse_colour, 1.0f, 1.0f, 0.0f, 1.0f); /* yellow */
    cluSetColour(&foldover_collapse_colour, 0.0f, 1.0f, 0.0f, 1.0f); /* green */

    /* make node colours */
    cluSetColour(&vis_unknown_node_colour, 1.0f, 1.0f, 1.0f, 1.0f); /* white */
    cluSetColour(&invisible_outside_view_volume_node_colour, 0.0f, 1.0f, 1.0f, 1.0f); /* light blue */
    cluSetColour(&invisible_backfacing_normals_node_colour, 1.0f, 1.0f, 0.0f, 1.0f); /* yellow */
    cluSetColour(&invisible_insufficient_screenspace_node_colour, 1.0f, 0.0f, 1.0f, 1.0f); /* purple */
    cluSetColour(&invisible_not_silhouette_node_colour, 1.0f, 0.0f, 0.0f, 1.0f); /* red */
    cluSetColour(&visible_partial_node_colour, 0.0f, 0.0f, 1.0f, 1.0f); /* blue */
    cluSetColour(&visible_node_colour, 0.0f, 1.0f, 0.0f, 1.0f); /* green */

    init_opengl_strings();
    init_status_strings();
    update_status_strings();
    
    init_display_lists();
    make_display_lists();

    initMenu();
}

static void drawstring(void* font, char* s)
{
    if (s && strlen(s)) 
    {
	while (*s) 
	{
	    glutBitmapCharacter(font, *s);
	    s++;
	}
    }
}

static void cleanup_and_exit(void)
{
    delete_opengl_strings();
    delete_status_strings();
    delete_display_lists();
    
    exit(0);
}

/*!
  \todo Make sure that vertex, node, edge and polygon indices are drawn
  correctly

  \todo Use clut_render_*() where appropriate, eg to draw the axes and to draw strings
  
  \warning const casting is generally a bad idea
*/
void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    clLoadLight(&light0);
    clLoadLight(&light1);

    glPushMatrix();

    clut_motion_translate();
    clut_motion_rotate();

    /* render the lod */
    if (xg_draw_is_enabled(XG_DRAW_MODEL))
    {
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	    
	glEnable(GL_COLOR_MATERIAL);
	
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(1.0, 2);	

	clRenderMeshVisible(context->models[0]->meshes[0], (const bool**)xglod->active_polygons);
	glDisable(GL_POLYGON_OFFSET_FILL);
	
	glDisable(GL_COLOR_MATERIAL);
    }

    /* render the wireframe */
    if (xg_draw_is_enabled(XG_DRAW_WIREFRAME))
    {
	glDisable(GL_LIGHTING);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_LINE_SMOOTH);
	glColor4f (0.0, 0.0, 0.0, 1.0f);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	clDisable(CL_COLOURS);
	clRenderMeshVisible(context->models[0]->meshes[0], (const bool**) xglod->active_polygons);
	clEnable(CL_COLOURS);
	glDisable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_BLEND);

	glEnable(GL_LIGHTING);
    }

    /* render the view */
    if (xg_draw_is_enabled(XG_DRAW_VIEW))
    {
	view->xg_view_render();
    }

    /* render leaf nodes */
    if (xg_draw_is_enabled(XG_DRAW_LEAF_NODES))
    {
	glDisable(GL_LIGHTING);

	glCallList(leaf_nodes_display_list);

	glEnable(GL_LIGHTING);
    }

    /* render root nodes */
    if (xg_draw_is_enabled(XG_DRAW_ROOT_NODES))
    {
	glDisable(GL_LIGHTING);

	glCallList(root_nodes_display_list);

	glEnable(GL_LIGHTING);
    }

    /* render internal nodes */
    if (xg_draw_is_enabled(XG_DRAW_INTERNAL_NODES))
    {
	glDisable(GL_LIGHTING);

	glCallList(internal_nodes_display_list);

	glEnable(GL_LIGHTING);
    }

    /* render nodes visibility */
    if (xg_draw_is_enabled(XG_DRAW_NODES_VISIBILITY))
    {
	glDisable(GL_LIGHTING);

	glCallList(nodes_visibility_display_list);

	glEnable(GL_LIGHTING);
    }

    /* render vertex normals */
    if (xg_draw_is_enabled(XG_DRAW_VERTEX_NORMALS))
    {
	glDisable(GL_LIGHTING);

	glCallList(vertex_normals_display_list);

	glEnable(GL_LIGHTING);
    }

    /* render polygon normals */
    if (xg_draw_is_enabled(XG_DRAW_POLYGON_NORMALS))
    {
	glDisable(GL_LIGHTING);

	glCallList(polygon_normals_display_list);

	glEnable(GL_LIGHTING);
    }

    /* render active vertex bounds */
    if (xg_draw_is_enabled(XG_DRAW_ACTIVE_VERTEX_BOUNDS))
    {
	glEnable(GL_COLOR_MATERIAL);

	glColor4f(0.0f, 1.0f, 0.0f, 0.1f);
	glDepthMask(GL_FALSE);	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(active_vertex_bounds_display_list);
	glDisable(GL_BLEND);

	glEnable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glColor4f(0.0f, 0.0f, 0.0f, 0.1f);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(active_vertex_bounds_display_list);
	glDisable(GL_BLEND);
	glDisable(GL_LINE_SMOOTH);
	glDepthMask(GL_TRUE);
	glDisable(GL_COLOR_MATERIAL);

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	clLoadMaterial(material);
    }

    /* render vertex bounds */
    if (xg_draw_is_enabled(XG_DRAW_VERTEX_BOUNDS))
    {
	glEnable(GL_COLOR_MATERIAL);

	glColor4f(0.0f, 1.0f, 0.0f, 0.25f);
	glDepthMask(GL_FALSE);	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(vertex_bounds_display_list);
	glDisable(GL_BLEND);

	glEnable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glColor4f(0.0f, 0.0f, 0.0f, 0.25f);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(vertex_bounds_display_list);
	glDisable(GL_BLEND);
	glDisable(GL_LINE_SMOOTH);
	glDepthMask(GL_TRUE);
	glDisable(GL_COLOR_MATERIAL);

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	clLoadMaterial(material);
    }

    /* render active triangle bounds */
    if (xg_draw_is_enabled(XG_DRAW_ACTIVE_TRIANGLE_BOUNDS))
    {
	glEnable(GL_COLOR_MATERIAL);

	glColor4f(1.0f, 0.0f, 0.0f, 0.1f);
	glDepthMask(GL_FALSE);	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(active_triangle_bounds_display_list);
	glDisable(GL_BLEND);

	glEnable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glColor4f(0.0f, 0.0f, 0.0f, 0.1f);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(active_triangle_bounds_display_list);
	glDisable(GL_BLEND);
	glDisable(GL_LINE_SMOOTH);

	glDepthMask(GL_TRUE);
	glDisable(GL_COLOR_MATERIAL);

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	clLoadMaterial(material);
    }

    /* render triangle bounds */
    if (xg_draw_is_enabled(XG_DRAW_TRIANGLE_BOUNDS))
    {
	glEnable(GL_COLOR_MATERIAL);

	glColor4f(1.0f, 0.0f, 0.0f, 0.25f);
	glDepthMask(GL_FALSE);	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(triangle_bounds_display_list);
	glDisable(GL_BLEND);

	glEnable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glColor4f(0.0f, 0.0f, 0.0f, 0.1f);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(triangle_bounds_display_list);
	glDisable(GL_BLEND);
	glDisable(GL_LINE_SMOOTH);

	glDepthMask(GL_TRUE);
	glDisable(GL_COLOR_MATERIAL);

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	clLoadMaterial(material);
    }

    /* render normal cones */
    if (xg_draw_is_enabled(XG_DRAW_NORMAL_CONES))
    {
	glEnable(GL_COLOR_MATERIAL);

	glColor4f(0.0f, 1.0f, 1.0f, 0.25f);
	glDepthMask(GL_FALSE);	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(normal_cones_display_list);
	glDisable(GL_BLEND);

	glEnable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glColor4f(0.0f, 0.0f, 0.0f, 0.25f);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glCallList(normal_cones_display_list);
	glDisable(GL_BLEND);
	glDisable(GL_LINE_SMOOTH);
	glDepthMask(GL_TRUE);
	glDisable(GL_COLOR_MATERIAL);

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	clLoadMaterial(material);
    }

    /* render the edges */
    if (xg_draw_is_enabled(XG_DRAW_EDGES))
    {
	glDisable(GL_LIGHTING);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_LINE_SMOOTH);
	glCallList(edges_display_list);
	glDisable(GL_LINE_SMOOTH);
	glDisable(GL_BLEND);

	glEnable(GL_LIGHTING);
    }

    /* render the next collapses */
    if (xg_draw_is_enabled(XG_DRAW_NEXT_COLLAPSES))
    {
	glDisable(GL_LIGHTING);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_LINE_SMOOTH);
	glCallList(next_collapses_display_list);
	glDisable(GL_LINE_SMOOTH);
	glDisable(GL_BLEND);

	glEnable(GL_LIGHTING);
    }

    /* render the next collapses */
    if (xg_draw_is_enabled(XG_DRAW_NEXT_SPLITS))
    {
	glDisable(GL_LIGHTING);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_LINE_SMOOTH);
	glCallList(next_splits_display_list);
	glDisable(GL_LINE_SMOOTH);
	glDisable(GL_BLEND);

	glEnable(GL_LIGHTING);
    }

    /* render axis */
    if (xg_draw_is_enabled(XG_DRAW_AXIS))
    {
	glPushMatrix();

	glDisable(GL_LIGHTING);

	/* x */
	glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
	glBegin(GL_LINES);
	glVertex3f(0.0f, 0.0f, 0.0f);
	glVertex3f(5.0f, 0.0f, 0.0f);
	glEnd();

	/* y */
	glColor4f(0.0f, 1.0f, 0.0f, 1.0f);
	glBegin(GL_LINES);
	glVertex3f(0.0f, 0.0f, 0.0f);
	glVertex3f(0.0f, 5.0f, 0.0f);
	glEnd();

	/* z */
	glColor4f(0.0f, 0.0f, 1.0f, 1.0f);
	glBegin(GL_LINES);
	glVertex3f(0.0f, 0.0f, 0.0f);
	glVertex3f(0.0f, 0.0f, 5.0f);
	glEnd();

	glEnable(GL_LIGHTING);

	glPopMatrix();
    }

    /* draw vertex indices */
    if (xg_draw_is_enabled(XG_DRAW_VERTEX_INDICES))
    {
	unsigned int      i = 0;
	CLvertex*   vertex = 0;
	CLnormal*   normal = 0;
	char        vertex_string[8];

	glDisable(GL_LIGHTING);

	glColor4f(1.0f, 0.0f, 0.0f, 1.0f);

	for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
	{
	    /* if node is active */
	    if (xglod->list_positions[i])
	    {
		vertex = &xglod->topology->mesh->vertices[xgmodel->merge_tree->nodes[i].vertex_index];
		normal = &xgmodel->merge_tree->nodes[i].normal_cone.direction;

		glPushMatrix();
		glTranslatef(vertex->x, vertex->y, vertex->z);
		glTranslatef(XGM_INDEX_OFFSET * normal->i, XGM_INDEX_OFFSET * normal->j, XGM_INDEX_OFFSET * normal->k);
		sprintf(vertex_string, "%u", (unsigned int) xgmodel->merge_tree->nodes[i].vertex_index);
		glRasterPos2f(0.0f, 0.0f);
		drawstring(GLUT_BITMAP_8_BY_13, vertex_string);
		glPopMatrix();
	    }
	}

	glEnable(GL_LIGHTING);
    }

    /* draw node indices */
    if (xg_draw_is_enabled(XG_DRAW_NODE_INDICES))
    {
	XGListLink*  iterator;

	CLvertex*    vertex = 0;
	CLnormal*    normal = 0;

	char         node_string[8];

	glDisable(GL_LIGHTING);

	glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
	
	for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
	{
	    vertex = &xglod->topology->mesh->vertices[xgmodel->merge_tree->nodes[iterator->item].vertex_index];
	    normal = &xgmodel->merge_tree->nodes[iterator->item].normal_cone.direction;
	    
	    glPushMatrix();
	    glTranslatef(vertex->x, vertex->y, vertex->z);
	    glTranslatef(XGM_INDEX_OFFSET * normal->i, XGM_INDEX_OFFSET * normal->j, XGM_INDEX_OFFSET * normal->k);
	    sprintf(node_string, "%u", iterator->item);
	    glRasterPos2f(0.0f, 0.0f);
	    drawstring(GLUT_BITMAP_8_BY_13, node_string);
	    glPopMatrix();  
	}

	glEnable(GL_LIGHTING);
    }

    /* draw edge indices */
    if (xg_draw_is_enabled(XG_DRAW_EDGE_INDICES))
    {
	unsigned int i;
	CLvertex*    end_vertex;
	CLvertex*    start_vertex;
	CLvertex     mid_point;
	CLnormal*    normal;
	char         edge_string[8];

	glDisable(GL_LIGHTING);
	glColor4f(0.0f, 1.0f, 0.0f, 1.0f);

	for (i = 0 ; i < xglod->topology->num_half_edges ; i++)
	{
	    if (!xglod->topology->half_edges[i].collapsed)
	    {
		end_vertex = &xglod->topology->mesh->vertices[xglod->topology->half_edges[i].end_vertex];
		start_vertex = &xglod->topology->mesh->vertices[xglod->topology->half_edges[xglod->topology->half_edges[i].opposite].end_vertex];
		cluSetVertex(&mid_point,
			     (start_vertex->x + start_vertex->x + end_vertex->x) / 3.0f,
			     (start_vertex->y + start_vertex->y + end_vertex->y) / 3.0f,
			     (start_vertex->z + start_vertex->z + end_vertex->z) / 3.0f);
		normal = &xglod->topology->mesh->normals[xglod->topology->half_edges[i].end_vertex];

		glPushMatrix();
		glTranslatef(mid_point.x, mid_point.y, mid_point.z);
		glTranslatef(XGM_INDEX_OFFSET * normal->i, XGM_INDEX_OFFSET * normal->j, XGM_INDEX_OFFSET * normal->k);
		sprintf(edge_string, "%u", i);
		glRasterPos2f(0.0f, 0.0f);
		drawstring(GLUT_BITMAP_8_BY_13, edge_string);
		glPopMatrix();
	    }
	}

	glEnable(GL_LIGHTING);
    }

    /* draw polygon indices */
    if (xg_draw_is_enabled(XG_DRAW_POLYGON_INDICES))
    {
	CLvertex*     vertex0;
	CLvertex*     vertex1;
	CLvertex*     vertex2;
	CLvertex      mid_point;
	CLnormal      normal;
	unsigned int  i;
	CLmesh*       mesh;
	unsigned int* indices;
	char          polygon_string[8];
	
	mesh = xglod->topology->mesh;
	indices = (unsigned int*) mesh->primitivesets[0]->indices;

	glDisable(GL_LIGHTING);
	glColor4f(0.0f, 1.0f, 0.0f, 1.0f);

	for (i = 0 ; i < xglod->size_active_polygons ; i++)
	{
	    if (xglod->active_polygons[0][i])
	    {
		vertex0 = mesh->vertices + indices[3*i];
		vertex1 = mesh->vertices + indices[3*i+1];
		vertex2 = mesh->vertices + indices[3*i+2];

		/* find a mid point by averaging vertices */
		mid_point.x = (vertex0->x + vertex1->x + vertex2->x) / 3;
		mid_point.y = (vertex0->y + vertex1->y + vertex2->y) / 3;
		mid_point.z = (vertex0->z + vertex1->z + vertex2->z) / 3;

		/* calc normal */
		cluSetNormalTriangle(&normal, vertex0, vertex1, vertex2);

		/* scale by normal */
		cluNormalScale(&normal, XGM_NORMAL_LENGTH);
		cluVertexAdd(&mid_point, &normal);

		/* draw the index */
		glPushMatrix();
		glTranslatef(mid_point.x, mid_point.y, mid_point.z);
		sprintf(polygon_string, "%u", i);
		glRasterPos2f(0.0f, 0.0f);
		drawstring(GLUT_BITMAP_8_BY_13, polygon_string);
		glPopMatrix();
	    }
	}
	glEnable(GL_LIGHTING);
    }

    glPopMatrix(); /* xgManip matrix */

    /* draw info */
    if (xg_draw_is_enabled(XG_DRAW_INFORMATION))
    {
	glColor3f(0.0f, 0.0f, 0.0f);

	glDisable(GL_LIGHTING);

	glMatrixMode(GL_PROJECTION);

	glPushMatrix();
	glLoadIdentity();

	/* top left : opengl renderer information */
	glRasterPos2f(-0.95f, 0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, opengl_strings[0]);
	glRasterPos2f(-0.95f, 0.90f);
	drawstring(GLUT_BITMAP_8_BY_13, opengl_strings[1]);
	glRasterPos2f(-0.95f, 0.85f);
	drawstring(GLUT_BITMAP_8_BY_13, opengl_strings[2]);

	/* bottom left : current view information */
	glRasterPos2f(-0.95f, -0.70f);
	switch(view->type)
	{
	case XG_VIEW_TYPE_NONE:
	    drawstring(GLUT_BITMAP_8_BY_13, "XG_VIEW_TYPE_NONE");
	    break;
	    
	case XG_VIEW_TYPE_CONE:
	    drawstring(GLUT_BITMAP_8_BY_13, "XG_VIEW_TYPE_CONE");
	    break;

	case XG_VIEW_TYPE_LOD:
	    drawstring(GLUT_BITMAP_8_BY_13, "XG_VIEW_TYPE_LOD");
	    break;

	case XG_VIEW_TYPE_PLANE:
	    drawstring(GLUT_BITMAP_8_BY_13, "XG_VIEW_TYPE_PLANE");
	    break;
	    
	case XG_VIEW_TYPE_PROJECTION:
	    drawstring(GLUT_BITMAP_8_BY_13, "XG_VIEW_TYPE_PROJECTION");
	    break;

	case XG_VIEW_TYPE_SILHOUETTE:
	    drawstring(GLUT_BITMAP_8_BY_13, "XG_VIEW_TYPE_SILHOUETTE");
	    break;

	case XG_VIEW_TYPE_SPHERE:
	    drawstring(GLUT_BITMAP_8_BY_13, "XG_VIEW_TYPE_SPHERE");
	    break;

	default:
	    CL_ERROR("unknown XGView type\n");
	    exit(1);
	}

	glRasterPos2f(-0.95f, -0.75f);
	drawstring(GLUT_BITMAP_8_BY_13, status_strings[0]);
	glRasterPos2f(-0.95f, -0.80f);
	drawstring(GLUT_BITMAP_8_BY_13, status_strings[1]);
	glRasterPos2f(-0.95f, -0.85f);
	drawstring(GLUT_BITMAP_8_BY_13, status_strings[2]);
	glRasterPos2f(-0.95f, -0.9f);
	drawstring(GLUT_BITMAP_8_BY_13, status_strings[3]);
	glRasterPos2f(-0.95f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, status_strings[4]);

	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);

	glEnable(GL_LIGHTING);
    }

    if (xg_draw_is_enabled(XG_DRAW_EDGES))
    {
	glDisable(GL_LIGHTING);

	glMatrixMode(GL_PROJECTION);

	glPushMatrix();
	glLoadIdentity();

	glColor3fv((GLfloat *) &tecc_edge_colour);
	glRasterPos2f(0.7f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, "TECC_EDGE");

	glColor3fv((GLfloat *) &tecc_collapse_colour);
	glRasterPos2f(0.7f, -0.90f);
	drawstring(GLUT_BITMAP_8_BY_13, "TECC_COLLAPSE");

	glColor3fv((GLfloat *) &foldover_collapse_colour);
	glRasterPos2f(0.7f, -0.85f);
	drawstring(GLUT_BITMAP_8_BY_13, "FOLDOVER_COLLAPSE");

	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);

	glEnable(GL_LIGHTING);
    }

    if (xg_draw_is_enabled(XG_DRAW_NODES_VISIBILITY))
    {
	glDisable(GL_LIGHTING);

	glMatrixMode(GL_PROJECTION);

	glPushMatrix();
	glLoadIdentity();

	glColor3fv((GLfloat *) &vis_unknown_node_colour);
	glRasterPos2f(-0.95f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, "UNKNOWN ");

	glColor3fv((GLfloat *) &invisible_outside_view_volume_node_colour);
	glRasterPos2f(-0.75f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, "VIEW_VOLUME ");

	glColor3fv((GLfloat *) &invisible_backfacing_normals_node_colour);
	glRasterPos2f(-0.55f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, "BACKFACE "); 

	glColor3fv((GLfloat *) &invisible_insufficient_screenspace_node_colour);
	glRasterPos2f(-0.35f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, "SCREENSPACE ");

	glColor3fv((GLfloat *) &invisible_not_silhouette_node_colour);
	glRasterPos2f(-0.15f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, "SILHOUETTE ");

	glColor3fv((GLfloat *) &visible_partial_node_colour);
	glRasterPos2f(0.05f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, "PARTIAL "); 

	glColor3fv((GLfloat *) &visible_node_colour);
	glRasterPos2f(0.25f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, "FULL");

	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);

	glEnable(GL_LIGHTING);
    }

    glPopMatrix();

    glFlush();
    glutSwapBuffers();
}

static void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
    case 27:
	cleanup_and_exit();
	break;

	/* rebuild the display lists */
    case '0':
	make_display_lists();
	break;
	
    case '1':
	view = xg_view_cone_setup(view);
	glutPostRedisplay();
	break;

    case '2':
	view = xg_view_LOD_setup(view);
	glutPostRedisplay();
	break;
	
    case '3':
	view = xg_view_plane_setup(view);
	glutPostRedisplay();
	break;

    case '4':
	view = xg_view_projection_setup(view);
	glutPostRedisplay();
	break;	
	
    case '5':
	view = xg_view_silhouette_setup(view);
	glutPostRedisplay();
	break;
	
    case '6':
	view = xg_view_sphere_setup(view);
	glutPostRedisplay();
	break;
		
    case 'r':
	/* reset coordinate frame */
	clut_reset_motion_angles();
	break;
	
    case 'f':
	/* refine the lod */
	xg_draw_enable(XG_DRAW_VIEW);
	xg_draw_disable(XG_DRAW_VERTEX_NORMALS);
	xg_draw_disable(XG_DRAW_POLYGON_NORMALS);
	xg_draw_disable(XG_DRAW_VERTEX_BOUNDS);
	xg_draw_disable(XG_DRAW_NORMAL_CONES);
	
	xg_instrumentation_default(ins);
	xg_lod_refine(xglod, view, ins);

	update_status_strings();
	
	make_display_lists();
	glutPostRedisplay();
	break;
	
    case '[':
	view_scale -= 5.0f;
	view->xg_view_scale(view_scale);
	glutPostRedisplay();
	break;
	
    case ']':
	view_scale += 5.0f;
	view->xg_view_scale(view_scale);
	glutPostRedisplay();
	break;
	
    case '-':
	view_scale -= 1.0f;
	view->xg_view_scale(view_scale);
	glutPostRedisplay();
	break;
	
    case '=':
	view_scale += 1.0f;
	view->xg_view_scale(view_scale);
	glutPostRedisplay();
	break;
	
    case 't':
	xg_lod_test(xglod);
	printf("\n");
	
	if (xg_params_is_enabled(XG_PARAMS_TESTING))
	{
	    xg_params_disable(XG_PARAMS_TESTING);
	    printf("XG_PARAMS_TESTING is OFF\n");
	}
	else
	{
	    xg_params_enable(XG_PARAMS_TESTING);
	    printf("XG_PARAMS_TESTING is ON\n");
	}
	break;
	
    case 'y':
	xg_lod_update_node_visibilities(xglod, view, ins);
	xg_lod_test_describe_collapses(xglod, view, ins);
	break;
	
	/* print active nodes */
    case 'u':
	xg_lod_print_active_nodes(xglod);
	printf("\n");
	break;
    	
	/* print active polygons */
    case 'l':
	xg_lod_print_active_polygons_summary(xglod);
	printf("\n");
	break;

	/* print uncollapsed edges */
    case 'o':
	xg_topology_test(xglod->topology);
	xg_topology_print_uncollapsed_edges(xglod->topology);
	printf("\n");
	break;
	
	/* translate positive x */
    case 'w':
	{
	    CLnormal plus_x;
	    cluSetNormal(&plus_x, XGM_MOVEMENT_STEP, 0.0f, 0.0f);
	    view->xg_view_translate(&plus_x);

	    xg_lod_refine(xglod, view, ins);
	    update_status_strings();

	    make_display_lists();
	    glutPostRedisplay();
	    break; 
	}
	  
	/* translate negative x */
    case 's':
	{
	    CLnormal minus_x;
	    cluSetNormal(&minus_x, -XGM_MOVEMENT_STEP, 0.0f, 0.0f);
	    view->xg_view_translate(&minus_x);

	    xg_lod_refine(xglod, view, ins);
	    update_status_strings();

	    make_display_lists();
	    glutPostRedisplay();
	    break; 
	}
	  
	/* translate positive y */
    case 'a':
	{
	    CLnormal plus_y;
	    cluSetNormal(&plus_y, 0.0f, XGM_MOVEMENT_STEP, 0.0f);
	    view->xg_view_translate(&plus_y);
	    
	    xg_lod_refine(xglod, view, ins);
	    update_status_strings();
	    
	    make_display_lists();
	    glutPostRedisplay();
	    break; 
	}
	  
	/* translate negative y */
    case 'd':
	{
	    CLnormal minus_y;
	    cluSetNormal(&minus_y, 0.0f, -XGM_MOVEMENT_STEP, 0.0f);
	    view->xg_view_translate(&minus_y);

	    xg_lod_refine(xglod, view, ins);
	    update_status_strings();
	    
	    make_display_lists();
	    glutPostRedisplay();
	    break; 
	}	
	  
	/* translate positive z */
    case 'q':
	{
	    CLnormal plus_z;
	    cluSetNormal(&plus_z, 0.0f, 0.0f, XGM_MOVEMENT_STEP);
	    view->xg_view_translate(&plus_z);

	    xg_lod_refine(xglod, view, ins);
	    update_status_strings();
	    
	    make_display_lists();
	    glutPostRedisplay();
	    break; 
	}
	  
	/* translate negative z */
    case 'e':
	{
	    CLnormal minus_z;
	    cluSetNormal(&minus_z, 0.0f, 0.0f, -XGM_MOVEMENT_STEP);
	    view->xg_view_translate(&minus_z);
	    
	    xg_lod_refine(xglod, view, ins);
	    update_status_strings();

	    make_display_lists();
	    glutPostRedisplay();
	    break; 
	}	
	
 	/* collapse one edge */
    case ',':
	xg_draw_disable(XG_DRAW_VIEW);
	
	switch(xg_lod_refine_remove_detail(xglod))
	{
	case -1:
	    sprintf(status_strings[0], "No collapse possible");
	    break;
	case 0:
	    sprintf(status_strings[0], "At minimum LOD");
	    break;
	default:
	    sprintf(status_strings[0], "VI COL node");
	    break;
	}	
	
	update_status_strings();

	make_display_lists();
	glutPostRedisplay();
	break; 
	
	/* split one vertex */
    case '.':
	xg_draw_disable(XG_DRAW_VIEW);

	switch(xg_lod_refine_add_detail(xglod))
	{
	case 0:
	    sprintf(status_strings[0], "At maximum LOD");
	    break;
	default:
	    sprintf(status_strings[0], "VI SPLIT node");
	    break;
	}
	
	update_status_strings();
	
	make_display_lists();
	glutPostRedisplay();
	break; 

    case 'n':
	master_depth--;
	printf("master depth now %u, volume of spheres is %f/%f\n", master_depth, xg_merge_tree_sphere_volume_at_depth(xgmodel->merge_tree, master_depth), total_volume);
	make_display_lists();
	glutPostRedisplay();
	break;

    case 'm':
	master_depth++;
	printf("master depth now %u, volume of spheres is %f/%f\n", master_depth, xg_merge_tree_sphere_volume_at_depth(xgmodel->merge_tree, master_depth), total_volume);
	make_display_lists();
	glutPostRedisplay();
	break;

    case 'c':
	xg_lod_update_active_polygons_all(xglod);
	update_status_strings();
	glutPostRedisplay();
	break;

    case 'v':
	xg_lod_update_active_polygons_visible(xglod);
	update_status_strings();
	glutPostRedisplay();
	break;

    case 'z':
	if (xg_params_is_enabled(XG_PARAMS_VERBOSE))
	{
	    printf("verbose OFF\n");
	    xg_params_disable(XG_PARAMS_VERBOSE);
	}
	else
	{
	    printf("verbose ON\n");
	    xg_params_enable(XG_PARAMS_VERBOSE);
	}

	
    case 'h':
	xg_lod_print_quality();
	break;

	break;
    }
}

/*!
  \todo In xgmrender.c, sort out the deal with front and back facing
  polygons, some of spheres and cones do not render completely when culling is
  enabled

  \todo In xgmrender.c, another render mode that tries a hierarchical
  decomposition using nodes close to the root to for the ancestors of
  groups. All descendant nodes become part of the group. Try use mesh colours
  to colour the verts used by different groups. Make sure xgmrender actually
  renders the colours.
  
  \todo In xgmrender.c, another render mode that draws the sub-tree normals to
  make sure they all fall within each parent node normal cone.

  \todo In xgmrender.c, edge indices are not drawn very well. Two edge indices
  appear on top of each other at the mid_point of the edge.
  
  \todo In xgmrender.c, add FPS counter.
  
  \todo In xgmrender.c, use delete lists to cleanup.
*/

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(600, 600);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgmrender");
    
    clut_register_callbacks();
    
    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);
    
    xg_params_handler(argc, argv, "xgmrender", GL_TRUE, GL_FALSE);

    master_depth = 0;
    
    init();

    xg_draw_disable(XG_DRAW_INFORMATION);
    xg_draw_disable(XG_DRAW_VIEW);
    xg_draw_disable(XG_DRAW_AXIS);

    glutMainLoop();
    
    return 1;
}
