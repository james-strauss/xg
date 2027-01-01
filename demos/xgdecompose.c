/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Draw a XGModel using different colours for the regions of
  the model collapsed into common nodes.
*/

#include <math.h>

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

#define WIREFRAME_RENDER_MODE 0
#define FILLED_RENDER_MODE 1
#define NUM_RENDER_MODES 2

CLlight            light0;                                 /* lights for in front of and behind the object */
CLlight            light1;
CLmaterial*        material;
CLmodel*           model;
CLcontext*         context;

XGModel*           xgmodel;
XGLod*             xglod;

char*              opengl_strings[3];                     /* strings with opengl renderer, vendor and version information */

XGList*            interest_nodes;                        /* list of the currently visualised high level nodes of interest */
XGList*            num_descendents;                       /* corresponding list (counts of descendents of each interest node) */ 
unsigned int       max_descendents;                       /* max number of descendents for any given interest node */
unsigned int*      node_ancestors;                        /* an array of the current ancestor of interest for all nodes */

unsigned int       num_region_colours;                    /* a count and array for the colour palette used for visualisation */
CLcolour*          region_colours;

char               centroid_string[8];                    /* temp string for drawing the node index */
char               max_desc_string[64];                   /* temp string for drawing the max_descendents */

unsigned int       render_mode = WIREFRAME_RENDER_MODE;   /* current render mode */

static void init_opengl_strings(void)
{
    opengl_strings[0] = (char *) malloc (strlen((char *)glGetString(GL_RENDERER)) * sizeof(char));
    opengl_strings[1] = (char *) malloc (strlen((char *)glGetString(GL_VENDOR)) * sizeof(char));
    opengl_strings[2] = (char *) malloc (strlen((char *)glGetString(GL_VERSION)) * sizeof(char));
    
    strcpy(opengl_strings[0], (char *)glGetString(GL_RENDERER));
    strcpy(opengl_strings[1], (char *)glGetString(GL_VENDOR));
    strcpy(opengl_strings[2], (char *)glGetString(GL_VERSION));
}

static void find_ancestor(unsigned int node_index)
{
    unsigned int ancestor_index;
    XGListLink*  item;

    /* find this node's ancestor in the list */
    node_ancestors[node_index] = xg_merge_tree_node_get_highest_ancestor_from_list(xgmodel->merge_tree,
										   node_index,
										   interest_nodes);
    
    /* find the index of that ancestor within the ancestor list */
    ancestor_index = xg_list_index_of(interest_nodes, node_ancestors[node_index]);
    
    /* find the corresponding entry in the num_descendents list */
    item = xg_list_link_at(num_descendents, ancestor_index);
    
    /* increment the count in the num_descendents list */
    xg_list_replace_item(item, item->item + 1);
}

static void init_node_ancestors(void)
{
    unsigned int i;
    XGListLink*  iterator;

    /*
      create the interest_nodes array - to begin with, we copy the MT
      superroot children list
    */
    interest_nodes = xg_list_default(xg_list_new());
    xg_list_copy(interest_nodes, xgmodel->merge_tree->superroot_children);
    
    /*
      print the interest_nodes array
    */
    printf("interest_nodes:");
    xg_list_print(interest_nodes);
    printf("\n");

    /*
      create the num_descendents list - same size as the interest_nodes list
      above but initialised to zeros
    */
    num_descendents = xg_list_default(xg_list_new());
    xg_list_copy(num_descendents, interest_nodes);
    for (iterator = num_descendents->first ; iterator ; iterator = iterator->next)
    {
	xg_list_replace_item(iterator, 0);
    }

    /*
      create (and init) the node_ancestors array
    */
    node_ancestors = (unsigned int*) malloc (xgmodel->merge_tree->num_nodes * sizeof(unsigned int));
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	node_ancestors[i] = (unsigned int) -1;	
    }    
    
    /*
      find the ancestor of each node and update the arrays
    */
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	find_ancestor(i);
    }	
    
    /*
      print the num_descendents array
    */
    printf("num_descendents:");
    xg_list_print(num_descendents);
    printf("\n");

    /*
      determine max_descendents
    */
    max_descendents = 0;
    for (iterator = num_descendents->first ; iterator ; iterator = iterator->next)
    {
	if (iterator->item > max_descendents)
	{
	    max_descendents = iterator->item;
	}
    }
    sprintf(max_desc_string, "%u GROUPS, MAX DESC %u", interest_nodes->length, max_descendents);

    printf("max_descendents = %u\n", max_descendents);
}

void init(void)
{
    FILE* in_file;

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
	printf("ERROR : Cant open file %s\n", xg_params_input_filename());
	exit(1);
    }

    /* if testing, test the XGModel */
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	if (!xg_model_test(xgmodel))
	{
	    printf("ERROR : xgmodel failed test\n");
	    exit(1);
	}
    }

    /* get the original fine detail model as a XGLod */
    xglod = xg_model_get_highest_LOD(xgmodel);

    /* if testing, test the XGLod */
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	if (!xg_lod_test(xglod))
	{
	    printf("xglod test fail\n");
	    exit(1);
	}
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

    init_opengl_strings();
    init_node_ancestors();
}

static void colour_node(unsigned int node_index)
{
    unsigned int interest_index;
    
    /* debug */
    /*
      CL_FUNCENTRY();
      printf("node_index = %u\n", node_index);
    */

    

    /*
      check that node ancestor is present in the interest_nodes list
    */
    if (!xg_list_contains(interest_nodes, node_ancestors[node_index]))
    {
	CL_ERROR("Unable to colour node %u, ancestor %u is not present in interest_nodes list.\n",
		 node_index,
		 node_ancestors[node_index]);
	xg_list_print(interest_nodes);
	printf("\n");
	
	/* just colour it with the first available colour and return */
	clCopyColour(xglod->topology->mesh->colours + xgmodel->merge_tree->nodes[node_index].vertex_index,
		     region_colours);
	return;
    }

    /* find the index of this nodes ancestor in the interest_node list */
    interest_index = interest_nodes->length - xg_list_index_of(interest_nodes, node_ancestors[node_index]);
    
    /* debug */
    /*
    printf("node %u interest_index = %u - %u = %u\n",
	   node_index,
	   g_list_length(interest_nodes),
	   xg_list_index_of(interest_nodes, node_ancestors[node_index]),
	   interest_index);
    */

    /*
      check that node vertex_index is a valid vertex - if the vertex_index is
      invalid, we cant display it anyway, so dont set a colour
    */
    if (xgmodel->merge_tree->nodes[node_index].vertex_index > xglod->topology->mesh->num_vertices)
    {
	CL_ERROR("node %u vertex_index %u > mesh->num_vertices %u\n",
		 node_index,
		 xgmodel->merge_tree->nodes[node_index].vertex_index,
		 xglod->topology->mesh->num_vertices);
	return;
    }

    /*
      copy the colour assigned to that ancestor to the vertex of this
      node
    */
    clCopyColour(xglod->topology->mesh->colours + xgmodel->merge_tree->nodes[node_index].vertex_index,
		 region_colours + (interest_index % num_region_colours));    
}

static void colour_mesh(void)
{
    unsigned int i;

    CL_FUNCENTRY();

    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	colour_node(i);
    }

    CL_FUNCEXIT();
}

/*!
  \todo item->item (eek!)
*/
static void update_node_ancestors(void)
{
    XGListLink*  item;
    XGListLink*  iterator;
    unsigned int node_index;
    unsigned int list_index = 0;
    unsigned int i;

    /* check if any nodes exceed the max_descendents */
    for (iterator = num_descendents->first ; iterator ; iterator = iterator->next)
    {
	/* if too many descendents*/
	if (iterator->item > max_descendents)
	{
	    /* find the node in the interest_nodes list */
	    item = xg_list_link_at(interest_nodes, list_index);
	    
	    /* set some local variables */
	    node_index = item->item;

	    printf("node %u has too many descendents (%u > %u)\n",
		   node_index,
		   iterator->item,
		   max_descendents);
	    
	    /* replace this node with one child */
	    xg_list_replace_item(item,
				 xgmodel->merge_tree->nodes[node_index].children[0]);
	    
	    /* add the other child to the end of the interest_nodes list */
	    xg_list_add_item_end(interest_nodes,
			     xgmodel->merge_tree->nodes[node_index].children[1]);
	    
	    /* update the num_descendents of the two new interest nodes to 0 */
	    xg_list_replace_item(iterator, 0);
	    xg_list_add_item_end(num_descendents, 0);
	    
	    printf("mid\n");
	    xg_list_print(interest_nodes);
	    printf("\n");
	    xg_list_print(num_descendents);
	    printf("\n");

	    /*
	      search the node_ancestors array for all nodes that are
	      ancestors of the old node, they must be updated to one of the
	      two children
	      - simultaneously update the num_descendents list
	    */
	    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
	    {
		if (xg_node_is_root(&xgmodel->merge_tree->nodes[i]))
		{
		    continue;
		}
		
		if (node_ancestors[i] == node_index)
		{
		    /*
		    printf("node %u ancestor is %u, finding new\n",
			   i,
			   node_ancestors[i]);

		    xg_node_print(&xgmodel->merge_tree->nodes[i]);
		    */

		    find_ancestor(i);
		    /* colour_node(i); */
		}
	    }

	    printf("new\n");
	    xg_list_print(interest_nodes);
	    printf("\n");
	    xg_list_print(num_descendents);
	    printf("\n");
	    
	}
	
	list_index++;
    }
}

static void render_centroids(XGMergeTree* mt, unsigned int node_index)
{
    XGNode* node;
    
    node = &mt->nodes[node_index];

    switch(node->type)
    {
    case XG_NODE_TYPE_LEAF:
	{
	    /* glVertex3fv((GLfloat *) &node->centroid); */
	    /* printf("%u is a leaf\n", node_index); */
	    break;
	}
	
    case XG_NODE_TYPE_INTERNAL:
	{
	    /*
	      printf("%u is a internal\n", node_index);
	      break;
	    */
	}

    default:
	{
	    unsigned int i;

	    for (i = 0; i < 2 ; i++)
	    {
		/* use the group colour for the line */
		glColor3f((GLfloat) xglod->topology->mesh->colours[xgmodel->merge_tree->nodes[node->children[i]].vertex_index].r,
			  (GLfloat) xglod->topology->mesh->colours[xgmodel->merge_tree->nodes[node->children[i]].vertex_index].g,
			  (GLfloat) xglod->topology->mesh->colours[xgmodel->merge_tree->nodes[node->children[i]].vertex_index].b);
		
		/* draw the line */
		glBegin(GL_LINES);
		glVertex3fv((GLfloat *) &node->centroid);
		glVertex3fv((GLfloat *) &xgmodel->merge_tree->nodes[node->children[i]].centroid);
		glEnd();
		
		/* recurse to the children of this node */
		render_centroids(xgmodel->merge_tree, node->children[i]);
	    }
	}
    }

    /* CL_FUNCEXIT(); */
}

void display(void)
{
    XGListLink*  iterator;
    unsigned int node_index;
        
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    clLoadLight(&light0);
    clLoadLight(&light1);

    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();

    switch (render_mode)
    {
    case WIREFRAME_RENDER_MODE:
	{
	    /* render the centroids */
	    glDisable(GL_LIGHTING);

	    /*!
	      \todo Here we assume that the superroot is THE LAST node in
	      the nodes array. Should be a safe assumption, but still.
	    */
	    render_centroids(xgmodel->merge_tree, xgmodel->merge_tree->num_nodes - 1);
	    glEnable(GL_LIGHTING);

	    break;
	}

    case FILLED_RENDER_MODE:
	{
	    /* render the lod */
	    glEnable(GL_COLOR_MATERIAL);
	    glEnable(GL_POLYGON_OFFSET_FILL);
	    
	    /* warning: const casting is generally a bad idea */
	    clRenderMeshVisible(context->models[0]->meshes[0],
				(const bool**) xglod->active_polygons);
	    
	    glDisable(GL_POLYGON_OFFSET_FILL);
	    glDisable(GL_COLOR_MATERIAL);

	    break;
	}
    }

#if 0    
    /* render the roots of the tree as points */
    glDisable(GL_LIGHTING);
    glPointSize(10.0f);
    glBegin(GL_POINTS);
    for (iterator = interest_nodes->first ; iterator ; iterator = iterator->next)
    {
	node_index = iterator->item;
	
	glColor3f((GLfloat) xglod->topology->mesh->colours[xgmodel->merge_tree->nodes[node_index].vertex_index].r,
		  (GLfloat) xglod->topology->mesh->colours[xgmodel->merge_tree->nodes[node_index].vertex_index].g,
		  (GLfloat) xglod->topology->mesh->colours[xgmodel->merge_tree->nodes[node_index].vertex_index].b);
	
	glVertex3fv((GLfloat *) &xgmodel->merge_tree->nodes[node_index].centroid);
    }
    glEnd();
#endif

#if 0
    {
	unsigned int i;
	
	/* draw the node indices */
	glColor3f(1.0f, 1.0f, 1.0f);
	for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
	{
	    glPushMatrix();
	    glTranslatef((GLfloat) xglod->topology->mesh->vertices[xgmodel->merge_tree->nodes[i].vertex_index].x,
			 (GLfloat) xglod->topology->mesh->vertices[xgmodel->merge_tree->nodes[i].vertex_index].y,
			 (GLfloat) xglod->topology->mesh->vertices[xgmodel->merge_tree->nodes[i].vertex_index].z);
	    sprintf(centroid_string, "%u", (unsigned int) i);
	    glRasterPos2f(0.0f, 0.0f);
	    clut_render_string(centroid_string);
	    glPopMatrix();
	}
    }
#endif
    
    glEnable(GL_LIGHTING);
    glPopMatrix();
    
    /* draw info */
    glColor3f(1.0f, 1.0f, 1.0f);

#if 0    
    glDisable(GL_LIGHTING);
    
    glMatrixMode(GL_PROJECTION);
    
    glPushMatrix();
    glLoadIdentity();
    
    /* top left : opengl renderer information */
    glRasterPos2f(-0.95f, 0.95f);
    clut_render_string(opengl_strings[0]);
    glRasterPos2f(-0.95f, 0.90f);
    clut_render_string(opengl_strings[1]);
    glRasterPos2f(-0.95f, 0.85f);
    clut_render_string(opengl_strings[2]);

    /* bottom left : max_descendents */
    glRasterPos2f(-0.95f, -0.95f);
    clut_render_string(max_desc_string);

    switch (render_mode)
    {
    case WIREFRAME_RENDER_MODE:
	{
	    glRasterPos2f(-0.95f, 0.80f);
	    clut_render_string("Wireframe Mode");
	    break;
	}
    case FILLED_RENDER_MODE:
	{
	    glRasterPos2f(-0.95f, 0.80f);
	    clut_render_string("Filled Mode");
	    break;
	}
    }
    
    glPopMatrix();
#endif
    
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_LIGHTING);
    
    glPopMatrix();
    
    glFlush();
    glutSwapBuffers();
}

static void special(int key, int x, int y)
{
    switch (key)
    {
    case GLUT_KEY_UP:
	clut_set_zoom(clut_get_zoom() - 0.1f);
	break;
	
    case GLUT_KEY_DOWN:
	clut_set_zoom(clut_get_zoom() + 0.1f);
	break;
    }
    
    glutPostRedisplay();

}

static void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
    case 27:
	/* Esc quits the program */
	exit(0);
	break;
	
    case 'm':
	render_mode = (render_mode + 1) % NUM_RENDER_MODES;
	break;
	
    case ',':
	max_descendents--;
	update_node_ancestors();
	colour_mesh();
	sprintf(max_desc_string, "%u GROUPS, MAX DESC %u",
		interest_nodes->length,
		max_descendents);
	max_descendents = xg_list_highest(num_descendents, 9999999)->item;
	break;

    case '.':
	max_descendents++;
	update_node_ancestors();
	colour_mesh();
	sprintf(max_desc_string, "%u GROUPS, MAX DESC %u",
		interest_nodes->length,
		max_descendents);
	break;
    }

    glutPostRedisplay();
}

void print_keys(void)
{
    printf("keys:\n");
    printf("\tm\t\ttoggle render mode\n");
    printf("\t,\t\tfewer groupings\n");
    printf("\t.\t\tmore groupings\n");
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(640,640);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgdecompose");
    
    clut_register_callbacks();

    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);
    glutSpecialFunc(&special);
        
    xg_params_handler(argc, argv, "xgdecompose", GL_TRUE, GL_FALSE);
    
    init();

    /*
      print some stats
    */
    printf("merge_tree has %u leafroots\n", xg_merge_tree_count_leafroot_nodes(xgmodel->merge_tree));
    printf("merge_tree has %u total roots\n", xgmodel->merge_tree->superroot_children->length);

    /*!
      \todo Check the mesh first to see if it already has a colours
      array. Only add a new one if none exists.
    */
    /*
      add colours array to the mesh
    */
    xglod->topology->mesh->colours = (CLcolour *) malloc (xglod->topology->mesh->num_vertices * sizeof(CLcolour));
    
    /*
      build a colour palette
    */
    region_colours = cluColourGeneratePalette(3, 3, 3);
    num_region_colours = 27;

    /*
      colour the mesh according to the ancestors list
    */
    colour_mesh();
    
    glutMainLoop();
    
    return 1;
}
