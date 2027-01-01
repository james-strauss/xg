/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Use oriented and scaled splat sprites to render a XGModel.
*/


/*
  http://gpwiki.org/index.php/OpenGL_Tutorial_Framework:Ortho_and_Alpha

  http://www.gamedev.net/community/forums/topic.asp?topic_id=150076

  http://www.geometrictools.com/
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

CLimage*   image;
CLtexture* texture;

XGModel*   xgmodel;
XGLod*     xglod;
XGView*    view;
XGInstrumentation* ins;

FILE*      in_file;

/*!
  Initialise.
 */
void init(void)
{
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

    /* print a summary of the xgmodel */
    printf("merge tree (nodes = %u) (leafs = %u)\n",
	   xgmodel->merge_tree->num_nodes,
	   xg_merge_tree_count_leaf_nodes(xgmodel->merge_tree));

    /* get the original fine detail model as a XGLod */
    printf("generating an initial LOD\n");
    xglod = xg_model_get_highest_LOD(xgmodel);

    /* if testing, test the XGLod */
    if (!xg_lod_test(xglod))
    {
	CL_ERROR("xglod test fail\n");
	exit(1);
    }

    /* create view parameters for the xglod */
    printf("create view\n");
    view = xg_view_projection_setup(xg_view_new());

    /* create logging struct */
    printf("create ins\n");
    ins = xg_instrumentation_default(xg_instrumentation_new());

    /* refine the xglod using view parameters */
    printf("refine\n");
    xg_lod_refine(xglod, view, ins);

    /* load up the image */
    printf("load textures\n");
    if (!(image = clioLoadImage("/home/local/jamess/heightmaps/test16x16.png")))
    {
	CL_ERROR("could not load image from file\n");
	exit(1);
    }
    
    /* create a texture from the loaded image */
    texture = cluSetTextureImage(clDefaultTexture(clNewTexture()), image);
    clPrintTexture(texture);

    /* disable the mesh display lists in case the model is too large for a display list */
    clDisable(CL_MESH_DISPLAY_LIST);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glAlphaFunc(GL_GREATER,0.1f);

    glEnable(GL_TEXTURE_2D);
    
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
}

static void draw_sprite(CLvertex* v, CLnormal* n, float width, float height)
{
    float half_width;
    float half_height;
    
    /* get half width and height */
    half_width = width / 2.0f;
    half_height = height / 2.0f;
    
    glPushMatrix();
   
    /* translate */
    glTranslatef(v->x, v->y, v->z);
   
    /* rotate */
    glRotatef(CL_RAD2DEG(-acos(n->k)),
	      n->j,
	      -n->i,
	      0.0f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    
    /* white color */
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    /* draw */
    glBegin(GL_QUADS);
    
    glTexCoord2f(0.0f,0.0f);
    glVertex3f(-half_width, half_height, 0.0f);
    
    glTexCoord2f(0.0f,1.0f);
    glVertex3f(-half_width, -half_height, 0.0f);
    
    glTexCoord2f(1.0f,1.0f);
    glVertex3f(half_width, -half_height, 0.0f);
    
    glTexCoord2f(1.0f,0.0f);
    glVertex3f(half_width, half_height, 0.0f);
    
    glEnd();
    
    glPopMatrix();
}

void render_sprites()
{
  /*
    CLvertex     v;
    CLnormal     n;
  */
  /* unsigned int i; */
    unsigned int vertex_index;
    unsigned int count = 0;
    XGListLink*  iterator;
    
    clLoadTexture(texture);

#if 0
    /* render some example sprites */
    cluSetVertex(&v, 0.0f, 0.0f, 0.0f);
    draw_sprite(&v, &n, 0.1f, 0.1f);
    
    cluSetVertex(&v, 0.1f, 0.0f, 0.0f);
    draw_sprite(&v, &n, 0.1f, 0.1f);

    cluSetVertex(&v, 0.0f, 0.1f, 0.0f);
    draw_sprite(&v, &n, 0.1f, 0.1f);

    cluSetVertex(&v, 0.0f, 0.0f, 0.1f);
    draw_sprite(&v, &n, 0.1f, 0.1f);
#endif

#if 0
    /* render all leaf nodes from the merge tree */
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	/* only draw leaf nodes */
	if (xg_node_is_leaf(&xgmodel->merge_tree->nodes[i]))
	{
	    vertex_index = xgmodel->merge_tree->nodes[i].vertex_index;
	    
	    draw_sprite((CLvertex*) &xgmodel->fine_topology->mesh->vertices[vertex_index],
			&xgmodel->merge_tree->nodes[i].normal_cone.direction,
			xgmodel->merge_tree->nodes[i].triangle_bound.radius,
			xgmodel->merge_tree->nodes[i].triangle_bound.radius);

	    count++;
	}
    }
#endif

#if 1
    /* render all nodes in the xglod active nodes list */
    for (iterator = xglod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	vertex_index = xgmodel->merge_tree->nodes[iterator->item].vertex_index;

	draw_sprite((CLvertex*) &xgmodel->fine_topology->mesh->vertices[vertex_index],
		    &xgmodel->merge_tree->nodes[iterator->item].normal_cone.direction,
		    xgmodel->merge_tree->nodes[iterator->item].triangle_bound.radius,
		    xgmodel->merge_tree->nodes[iterator->item].triangle_bound.radius);
	
	count++;
    }
#endif

    /*
    printf("%s() : leaf count = %u\n",
	   __FUNCTION__,
	   count);
    */
}

/*!
  
*/
void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glPushMatrix();

    clut_motion_translate();
    clut_motion_rotate();

    /* render sprites */
    glDisable(GL_LIGHTING);
    render_sprites();
    glEnable(GL_LIGHTING);

#if 1
    /* render axis */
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
#endif



    glPopMatrix();

    glFlush();
    glutSwapBuffers();
}

/*!
 */
static void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
    case 27:
	exit(0);
	break;
    }
}

/*!
 */
int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(480, 480);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgmsplat");
    
    /* register callbacks */
    clut_register_callbacks();    
    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);
    
    /* handle cmd line params */
    xg_params_handler(argc, argv, "xgmsplat", GL_TRUE, GL_FALSE);
    
    init();

    glutMainLoop();
    
    return 1;
}
