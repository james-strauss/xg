/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Measure how long it takes to render each of the LODs from
  a merge tree.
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

const int TIMER_INTERVAL = 1000;
const int LOD_INTERVAL = 1;

CLlight            light0;                                 /* lights for in front of and behind the object */
CLlight            light1;
CLmaterial*        material;
CLmodel*           model;
CLcontext*         context;
CLmesh*            mesh;

XGModel*           xgmodel;
XGLod*             xglod;

unsigned int       lod_level;
unsigned int       max_lod_level;
unsigned int       min_lod_level;

unsigned int       frame_count = 0;

struct timeval*    start_time;
struct timeval*    end_time;
unsigned int       total_time;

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

    /* record min and max lod level */
    min_lod_level = xg_model_min_level( xgmodel );
    max_lod_level = xg_model_max_level( xgmodel );
    lod_level = max_lod_level;

    /* make context */;
    context = clDefaultContext(clNewContext());    
    clContextAddLight(context, &light0);
    clContextAddLight(context, &light1);
    clContextAddMaterial(context, material);

    printf("add mesh to model\n");
    model = clDefaultModel(clNewModel());

    printf("add model to context\n");
    clContextAddModel(context, model);

    start_time = xg_instrumentation_get_time();

    /* disable the mesh display lists in case the model is too large for a display list */
    //clDisable(CL_MESH_DISPLAY_LIST);
    
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    
    glEnable(GL_LIGHTING);
    glEnable(light0.id);
    glEnable(light1.id);

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    printf( "init() complete\n" );
}

void display(void)
{
    //printf("display()\n");

    /* update frame count */
    frame_count++;

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    //printf("load lights\n");

    clLoadLight(&light0);
    clLoadLight(&light1);

    glPushMatrix();
    
    //printf("clut motion\n");

    clut_motion_translate();
    clut_motion_rotate();

    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_POLYGON_OFFSET_FILL);

    /* render the lod */
    if ( context->models[0]->meshes )
    {
        //clPrintContext( context );

        //printf("render start\n");

        glColor4f (1.0, 1.0, 1.0, 1.0f);

        /* warning: const casting is generally a bad idea */
        clRenderMeshVisible(context->models[0]->meshes[0],
			    (const bool**) xglod->active_polygons);

	//printf("render end\n");


	/* render the wireframe */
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
    
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_COLOR_MATERIAL);

    
    glPopMatrix();
    
    glFlush();
    glutSwapBuffers();

    glutPostRedisplay();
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
    }

    glutPostRedisplay();
}

void timer(int value)
{
    /* get end time */
    end_time = xg_instrumentation_get_time();

    /* calc total time */
    total_time = xg_instrumentation_calc_time( end_time, start_time );

    //printf( "timer() %d\n", value );
    //printf("LOD level %u (%u frames in %u ms)\n", lod_level, frame_count, total_time );
    printf("%u %f\n", lod_level, (float) total_time / (float) frame_count );
    frame_count = 0;
    
    /* remove old mesh from model */
    //printf( "remove old mesh from model\n");
    clModelRemoveMesh( model, 0 );

    /* delete old mesh */
    //printf( "delete old LOD\n");
    //clDeleteMesh( mesh );
    xg_lod_delete( xglod );

    /* build a lod */
    //printf("build lod\n");
    //mesh = clDefaultMesh(clNewMesh());
    xglod = xg_model_get_LOD( xgmodel, lod_level );

    /* add lod to model */
    //printf("add lod to model\n");
    clModelAddMesh(model, xglod->topology->mesh);
    //clModelAddMesh(model, mesh);

    //printf("update material index\n");
    model->meshes[0]->material_index = 0;

    //printf("trial\n");
    model->meshes[0]->context = context;

    start_time = xg_instrumentation_get_time();

    glutPostRedisplay();

    /* decrement lod level */
    lod_level = lod_level - LOD_INTERVAL;

    /* reset to highest lod level if too low */
    if ( lod_level < min_lod_level )
      exit(0);
    
    glutTimerFunc( TIMER_INTERVAL, timer, 0 );
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(960,960);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgrenderspeed");
    
    clut_register_callbacks();

    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);
    glutSpecialFunc(&special);
        
    xg_params_handler(argc, argv, "xgrenderspeed", GL_TRUE, GL_FALSE);
    
    init();

    glutTimerFunc( TIMER_INTERVAL, timer, 0 );

    glutMainLoop();
    
    return 1;
}
