/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Load a XGModel from disk and then render it so that all
  the TECC edges are highlighted.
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

CLlight            light0;                      /* lights */
CLlight            light1;
CLmaterial*        material;
CLmodel*           model;
CLcontext*         context;

XGModel*           xgmodel;
XGLod*             xglod;

FILE*              in_file;

XGList*            tecc_edges;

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

    /* disable the mesh display lists in case the model is too large for a display list */
    clDisable(CL_MESH_DISPLAY_LIST);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    
    glEnable(GL_LIGHTING);
    glEnable(light0.id);
    glEnable(light1.id);

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
}

static void render_edge(unsigned int edge_index)
{
    XGHalfEdge* half_edges;
    CLvertex*   vertices;

    CLvertex*   start_vertex;
    CLvertex*   end_vertex;

    half_edges = xglod->topology->half_edges;
    vertices = xglod->topology->mesh->vertices;

    /* setup the start and end vertex pointers */
    end_vertex = &vertices[half_edges[edge_index].end_vertex];
    start_vertex = &vertices[half_edges[half_edges[edge_index].opposite].end_vertex];
    
    /* draw the edge */
    glBegin(GL_LINES);
    glVertex3fv((GLfloat*) start_vertex);
    glVertex3fv((GLfloat*) end_vertex);
    glEnd();
}

static void render_tecc_edges(void)
{
    XGListLink* iterator;

    for (iterator = tecc_edges->first ; iterator ; iterator = iterator->next)
    {
	render_edge(iterator->item);
    }

}

static void find_tecc_edges(void)
{
    unsigned int i;
 
    /* init the list */
    tecc_edges = xg_list_default(xg_list_new());

    /* begin testing edges */
    for (i = 0 ; i < xglod->topology->num_half_edges ; i++)
    {
	if (!xglod->topology->half_edges[i].collapsed)
        {
	    if (xg_topology_edge_test_TECC(xglod->topology, i))
	    {
		xg_list_add_item_end(tecc_edges, i);
	    }
	}
    }
    
    printf("tecc edges:\n");
    xg_list_print(tecc_edges);
    printf("\n");
}

void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    clLoadLight(&light0);
    clLoadLight(&light1);
    
    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();

#if 0
    /* render some axes */
    clut_render_axis(1.0f);
#endif

#if 1
    /* render the lod */
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    
    glEnable(GL_COLOR_MATERIAL);
    
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0, 2);	
    clRenderMeshVisible(context->models[0]->meshes[0],
			(const bool**)xglod->active_polygons);
    glDisable(GL_POLYGON_OFFSET_FILL);
    
    glDisable(GL_COLOR_MATERIAL);
#endif    

#if 0
    /* render the wireframe */
    glDisable(GL_LIGHTING);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glColor4f (0.0, 0.0, 0.0, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    clDisable(CL_COLOURS);
    clRenderMeshVisible(context->models[0]->meshes[0],
			(const bool**) xglod->active_polygons);
    clEnable(CL_COLOURS);
    glDisable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_BLEND);
    
    glEnable(GL_LIGHTING);
#endif

#if 1
    /* render tecc edges */
    glDisable(GL_LIGHTING);
    glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
    render_tecc_edges();
    glEnable(GL_LIGHTING);
#endif


    glPopMatrix();

    glFlush();
    glutSwapBuffers();
}

static void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
    case 27:
	exit(0);
	break;
    }
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(600, 600);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgmshowtecc");
    
    clut_register_callbacks();
    
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    
    xg_params_handler(argc, argv, "xgmshowtecc", GL_TRUE, GL_FALSE);

    init();

    find_tecc_edges();

    glutMainLoop();
    
    return 1;
}
