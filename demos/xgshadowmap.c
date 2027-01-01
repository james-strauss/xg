/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose: Produces a figure used in the thesis.
*/

#include <xg.h>

CLlight*          light;
CLcontext*        context;

XGModel*          occluder_xgmodel;
XGModel*          receiver_xgmodel;

FILE*             in_file = NULL;

CLvertex          occluder_offset;
CLvertex          receiver_offset;

float             angle = 0.0f;       /* controls light source location */

unsigned int      frame = 0;
unsigned int      new_time = 0;
unsigned int      old_time = 0;
float             fps = 0.0f;

CLUcone           view_cone;

float             occluder_bound;

static void xg_lod_render(XGLod* xglod, bool render_model, bool render_wireframe)
{
    if (render_model)
    {
	/* render the mesh */
	glEnable(GL_POLYGON_OFFSET_FILL);
	
	clRenderMeshVisible(xglod->topology->mesh, (const bool**)xglod->active_polygons);
	
	glDisable(GL_POLYGON_OFFSET_FILL);
    }

    if (render_wireframe)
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

static float mesh_get_furthest_vertex()
{
    unsigned int i;
    CLmesh*      mesh;
    CLvertex     origin;
    CLnormal     vector;
    float        distance;
    float        max_distance = 0;

    mesh = occluder_xgmodel->fine_topology->mesh;

    cluSetVertex(&origin, 0.0f, 0.0f, 0.0f);

    for (i = 0 ; i < mesh->num_vertices ; i++)
    {
	/* get vector to this vertex */
	cluNormalDifference(&vector, &origin, &mesh->vertices[i]);

	/* measure length of vector */
	distance = cluNormalMagnitude(&vector);

	//printf("mesh vert %u distance = %f\n", i, distance);

	if (distance > max_distance)
	{
	    max_distance = distance;
	}
    }
 
    return max_distance;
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

    /* make a clean context and add the light and default material */
    CL_PRINTF("make context\n");
    context = clDefaultContext(clNewContext());
    clContextAddLight(context, light);

    /* gl setup */
    clDisable(CL_MESH_DISPLAY_LIST);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_LIGHTING);
    glEnable(light->id);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    /* bring the occluder up and away from the receiver */
    cluSetVertex(&occluder_offset, 0.0f, 0.0f, 0.0f);
    cluSetVertex(&receiver_offset, 0.0f, -1.0f, 0.0f);

    /* zoom out from the scene */
    clut_set_zoom(2.5f);
    printf("zoom = %f\n", clut_get_zoom());

    /* set the correct view angle */
    clut_motion_set(CL_PI/2.0f, CL_PI/2.0f, 0.0);
    clut_set_zoom(8.0f);

    /* create the view cone */
    cluDefaultCone(&view_cone);
    cluSetVertex(&view_cone.origin, 0.0f, 0.0f, 0.0f);
    cluSetNormal(&view_cone.direction, 0.0f, 0.0f, -1.0f);
    view_cone.half_angle = 26.5f;

    /* bounding sphere */
    occluder_bound = mesh_get_furthest_vertex();
    printf("furthest vert = %f\n", occluder_bound);

    return true;
}

static void render_frustum(void)
{
    //glTranslatef(0.0f, 0.0f, 0.2f);

    /* draw view frustum */
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex3f(-0.1f, -0.1f, 0.1f);
    glVertex3f(-0.5f, -0.5f, 0.5f);
    glVertex3f(0.1f, -0.1f, 0.1f);
    glVertex3f(0.5f, -0.5f, 0.5f);
    glVertex3f(0.1f, 0.1f, 0.1f);
    glVertex3f(0.5f, 0.5f, 0.5f);
    glVertex3f(-0.1f, 0.1f, 0.1f);
    glVertex3f(-0.5f, 0.5f, 0.5f);
    glEnd();

    /* draw near plane */
    glBegin(GL_LINE_LOOP);
    glVertex3f(-0.1f, -0.1f, 0.1f);
    glVertex3f(0.1f, -0.1f, 0.1f);
    glVertex3f(0.1f, 0.1f, 0.1f);
    glVertex3f(-0.1f, 0.1f, 0.1f);
    glEnd();

    /* draw viewport on viewplane */
    glBegin(GL_LINE_LOOP);
    glVertex3f(-0.5f, -0.5f, 0.5f);
    glVertex3f(0.5f, -0.5f, 0.5f);
    glVertex3f(0.5f, 0.5f, 0.5f);
    glVertex3f(-0.5f, 0.5f, 0.5f);
    glEnd();
    glLineWidth(1.0f);
}

void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    clLoadLight(light);
    
    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();

#if 0
    /* render axis */
    glDisable(GL_LIGHTING);
    clut_render_axis(5.0f);
    glEnable(GL_LIGHTING);
#endif    

    /* horse */
#if 1
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    /* move to occluder's offset position */
    glPushMatrix();
    glTranslatef(occluder_offset.x, occluder_offset.y, occluder_offset.z);

    /* render geometry */
    cluRenderMesh(occluder_xgmodel->fine_topology->mesh);
    
    glPopMatrix();
#endif

#if 1
    /* move to occluder's offset position */
    glPushMatrix();
    glTranslatef(occluder_offset.x, occluder_offset.y, occluder_offset.z);

    /* draw sphere */
    glEnable(GL_COLOR_MATERIAL);

    glColor4f(0.0f, 0.0f, 1.0f, 0.2f);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    /* render geometry */
    glutSolidSphere(occluder_bound, 64, 64);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    
    glEnable(GL_LINE_SMOOTH);

    glColor4f(0.0f, 0.0f, 1.0f, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LINE_SMOOTH);
    
    glPopMatrix();
#endif

    /* in */
#if 1
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    /* move to occluder's offset position */
    glPushMatrix();
    glTranslatef(1.0f, 0.0f, -2.0f);

    /* render geometry */
    glEnable(GL_COLOR_MATERIAL);
    cluRenderMesh(occluder_xgmodel->fine_topology->mesh);
    
    glPopMatrix();
#endif

#if 1
    /* move to occluder's offset position */
    glPushMatrix();
    glTranslatef(1.0f, 0.0f, -2.0f);

    /* draw sphere */
    glEnable(GL_COLOR_MATERIAL);

    glColor4f(0.0f, 1.0f, 0.0f, 0.2f);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    /* render geometry */
    glutSolidSphere(occluder_bound, 64, 64);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    
    glEnable(GL_LINE_SMOOTH);

    glColor4f(0.0f, 1.0f, 0.0f, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LINE_SMOOTH);
    
    glPopMatrix();
#endif

    /* out */
#if 1
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    /* move to occluder's offset position */
    glPushMatrix();
    glTranslatef(-1.65f, 0.0f, -1.0f);

    /* render geometry */
    glEnable(GL_COLOR_MATERIAL);
    cluRenderMesh(occluder_xgmodel->fine_topology->mesh);
    
    glPopMatrix();
#endif

#if 1
    /* move to occluder's offset position */
    glPushMatrix();
    glTranslatef(-1.65f, 0.0f, -1.0f);

    /* draw sphere */
    glEnable(GL_COLOR_MATERIAL);

    glColor4f(1.0f, 0.0f, 0.0f, 0.2f);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    /* render geometry */
    glutSolidSphere(occluder_bound, 64, 64);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    
    glEnable(GL_LINE_SMOOTH);

    glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LINE_SMOOTH);
    
    glPopMatrix();
#endif




#if 0
    /* move to receiver's offset position */
    glPushMatrix();
    glTranslatef(receiver_offset.x, receiver_offset.y, receiver_offset.z);

    /* render geometry */
    cluRenderMesh(receiver_xgmodel->fine_topology->mesh);
    
    glPopMatrix();
#endif


    
#if 0
    /* render the light yellow */
    glDisable(GL_LIGHTING);
    glColor4f(0.0f, 0.0f, 0.0f, 1.0f);

    glPushMatrix();

    /* draw origin */
    glutSolidSphere(0.05f, 64, 64);

    //glColor4f(0.0f, 0.0f, 1.0f, 1.0f);
    /* one */
    glPushMatrix();
    render_frustum();
    glPopMatrix();

    //glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
    /* two */
    glPushMatrix();
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    render_frustum();
    glPopMatrix();

    //glColor4f(0.0f, 0.0f, 1.0f, 1.0f);
    /* three */
    glPushMatrix();
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    render_frustum();
    glPopMatrix();

    //glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
    /* four */
    glPushMatrix();
    glRotatef(270.0f, 0.0f, 1.0f, 0.0f);
    render_frustum();
    glPopMatrix();

    //glColor4f(0.0f, 1.0f, 0.0f, 1.0f);
    /* bottom */
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    render_frustum();
    glPopMatrix();

    //glColor4f(0.0f, 1.0f, 0.0f, 1.0f);
    /* top */
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    render_frustum();
    glPopMatrix();
#endif

#if 1
    glPushMatrix();

    glTranslatef(0.0f, 0.0f, 2.5f);

    glDisable(GL_LIGHTING);
    glColor4f(1.0f, 1.0f, 0.0f, 1.0f);
    glutSolidSphere(0.05f, 32, 32);

    glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(1.32f, 0.0f, -5.0f);

    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(-1.32f, 0.0f, -5.0f);
    glEnd();
    glLineWidth(1.0f);
    /* draw view cone */
    /*
    glEnable(GL_COLOR_MATERIAL);

    glColor4f(0.0f, 0.8f, 0.0f, 0.3f);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    clut_render_cone(&view_cone, 1.0f, 64, 1);
    
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    
    glEnable(GL_LINE_SMOOTH);

    glColor4f(0.0f, 0.8f, 0.0f, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    clut_render_cone(&view_cone, 1.0f, 64, 1);
    
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LINE_SMOOTH);
    */
    glPopMatrix();
#endif

#if 0
    /* draw sphere */
    glEnable(GL_COLOR_MATERIAL);

    glColor4f(0.0f, 1.0f, 0.0f, 0.2f);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glutSolidSphere(0.85f, 64, 64);
    
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    
    glEnable(GL_LINE_SMOOTH);

    glColor4f(0.0f, 0.8f, 0.0f, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    //glutSolidSphere(0.85f, 64, 64);
    
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_COLOR_MATERIAL);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LINE_SMOOTH);
#endif

#if 0
    /* simple cube */
    glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
    glLineWidth(3.0f);
    glutWireCube(1.0f);
    glLineWidth(1.0f);
#endif


    glPopMatrix();

    /* pop xgmanip */
    glPopMatrix();
    
    glFlush();
    glutSwapBuffers();

    /* increment frame count */
    frame++;
}

static void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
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
    glutInitWindowSize(1024, 768);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgshadowmap");
    
    clut_register_callbacks();
    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);

    xg_params_handler(argc, argv, "xgshadowmap", GL_TRUE, GL_TRUE);

    init();

    glutMainLoop();
    
    return 1;
}
