#include <xg.h>

#define CONE_LENGTH 6.0f
#define CONE_HALF_ANGLE 10.0f
#define NUM_SPHERES 128

bool            rotate;
float           rotation_angle;  /* degrees */
CLUquaternion*  rotation_quat;
CLmatrix*       rotation_matrix;
CLnormal*       rotation_axis;

XGShadowVolume* shadow_volume;
CLUsphere**     spheres;
CLUcone**       temp_cones;
int*            sphere_intersections;

unsigned int    width;
unsigned int    height;

static void print_sphere_information(void)
{
    unsigned int i = 0;

    printf("shadow_volume\n");
    xg_shadow_volume_print(shadow_volume);
    printf("\n");

    for (i = 0 ; i < NUM_SPHERES ; i++)
    {
	switch (sphere_intersections[i])
	{
	case XG_SHADOW_IN:
	    printf("sphere %u\n", i);
	    xg_shadow_volume_intersect_sphere(shadow_volume, spheres[i]);
	    printf("sphere %u is IN\n", i);
	    cluPrintSphere(spheres[i]);
	    printf("\n");
	    break;
	
	case XG_SHADOW_SPAN:
	    printf("sphere %u\n", i);
	    xg_shadow_volume_intersect_sphere(shadow_volume, spheres[i]);
	    printf("sphere %u is SPAN\n", i);
	    cluPrintSphere(spheres[i]);
	    printf("\n");
	    break;
	    
	case XG_SHADOW_OUT:
	    break;
	}
    }
}

static void update_cone(CLUcone* cone)
{
    rotation_angle += 1.0f;

    /* reset cone to (0.0f, 0.0f, 1.0f) */
    cluSetNormal(&cone->direction,
		 0.0f, 0.0f, 1.0f);

    /* update the rotation_quaternion */
    rotation_quat = cluSetQuaternionAxisAngle(rotation_quat,
					      rotation_axis,
					      rotation_angle);
    
    /* use quaternion to generate rotation matrix */
    cluSetMatrixOrientation(rotation_matrix, rotation_quat);
    
    /* rotate cone->direction using rotation matrix */
    cluNormalTransform(&cone->direction, rotation_matrix);
}

static void test_intersections(void)
{
    unsigned int i;
    
    for (i = 0 ; i < NUM_SPHERES ; i++)
    {
	sphere_intersections[i] = xg_shadow_volume_intersect_sphere(shadow_volume, spheres[i]);
    }
}

static void draw_axis(void)
{
    glPointSize(5.0f);

    /* draw a dot at the origin */
    glColor4f(0.0f, 1.0f, 0.0f, 1.0f);
    glBegin(GL_POINTS);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glEnd();

    /* draw the red axis */
    glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(1.0f, 0.0f, 0.0f);
    glEnd();

    /* draw the green axis */
    glColor4f(0.0f, 1.0f, 0.0f, 1.0f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 1.0f, 0.0f);
    glEnd();

    /* draw the blue axis */
    glColor4f(0.0f, 0.0f, 1.0f, 1.0f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 1.0f);
    glEnd();
}

static void draw_cone(CLUcone* cone)
{
    glPushMatrix();
    
    /* translate to the cone origin */
    glTranslatef(cone->origin.x, cone->origin.y, cone->origin.z);

#if 0
    /* debug - draw cone origin */
    glPointSize(5.0f);
    glColor4f(1.0f, 1.0f, 0.0f, 1.0f);
    glBegin(GL_POINTS);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glEnd();
#endif    

    /* align the cone correctly */
    glRotatef(CL_RAD2DEG(-acos(cone->direction.k)), cone->direction.j, -cone->direction.i, 0.0f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    
    /* move the cone slightly */
    glTranslatef(0.0f, 0.0f, -CONE_LENGTH);
    
#if 0
    /* debug - draw cone origin */
    glPointSize(5.0f);
    glColor4f(0.0f, 1.0f, 1.0f, 1.0f);
    glBegin(GL_POINTS);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glEnd();
#endif    

    glColor4f(1.0f, 1.0f, 0.0f, 0.5f);

    /* render the cone */ 
    //glEnable(GL_COLOR_MATERIAL);
    
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutSolidCone((CONE_LENGTH * tan(CL_DEG2RAD(cone->half_angle))), CONE_LENGTH, 24, 2);
    glDisable(GL_BLEND);
    
    glEnable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glColor4f(0.0f, 0.0f, 0.0f, 0.25f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutSolidCone((CONE_LENGTH * tan(CL_DEG2RAD(cone->half_angle))), CONE_LENGTH, 24, 2);
    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    glDepthMask(GL_TRUE);

    //glDisable(GL_COLOR_MATERIAL);
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);    
    
    glPopMatrix();		
}

static void draw_spheres(void)
{
    unsigned int i;
    unsigned int in_count = 0;
    unsigned int out_count = 0;
    unsigned int span_count = 0;

    for (i = 0 ; i < NUM_SPHERES ; i++)
    {
	/* set the color for this sphere according to intersection */
	switch(sphere_intersections[i])
	{
	case XG_SHADOW_IN:
	    glColor4f(0.0f, 1.0f, 0.0f, 0.8f);
	    in_count++;
	    break;

	case XG_SHADOW_OUT:
	    glColor4f(1.0f, 0.0f, 0.0f, 0.8f);
	    out_count++;
	    break;
	    
	case XG_SHADOW_SPAN:
	    glColor4f(0.0f, 1.0f, 1.0f, 0.8f);
	    span_count++;
	    break;
	}
	
	glPushMatrix();

	/* translate to the sphere origin */
	glTranslatef(spheres[i]->origin.x, spheres[i]->origin.y, spheres[i]->origin.z);

	/* render the sphere */
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glutSolidSphere(spheres[i]->radius, 24, 8);
	glDisable(GL_BLEND);

	/* render the sphere wireframe */
	glEnable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glutSolidSphere(spheres[i]->radius, 24, 8);
	glDisable(GL_BLEND);
	glDisable(GL_LINE_SMOOTH);

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	glPopMatrix();
    }
    
#if 0
    /* debug */
    printf("%u spheres (%u in, %u out, %u span)\n",
	   NUM_SPHERES,
	   in_count,
	   out_count,
	   span_count);
    /* end debug */
#endif

}

static void draw_temp_cones(void)
{
    unsigned int i;

    for (i = 0 ; i < NUM_SPHERES ; i++)
    {
	switch(sphere_intersections[i])
	{
	case XG_SHADOW_IN:
	case XG_SHADOW_SPAN:
	    draw_cone(temp_cones[i]);
	    break;
	}
    }
}

static void draw_infos(void)
{
    glPushMatrix();
    glLoadIdentity();
    
    /* top left : opengl renderer information */
    glRasterPos2f(0.0f, 0.0f);
    clut_render_string("hello");

    glPopMatrix();
}

static void draw(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.0f, 0.0f, 0.3f, 1.0f);

    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();
    
    glDisable(GL_LIGHTING);
    
    draw_axis();
    draw_spheres();
    draw_cone(&shadow_volume->cone);
    draw_temp_cones();
    draw_infos();
    
    glEnable(GL_LIGHTING);
    
    glPopMatrix();
    
    glutSwapBuffers();
}

static void key(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 27:  /* quit */
	exit(0);
	break;
	
    case 'r': /* toggle rotation */
	rotate = !rotate;
	break;

    case 'i': /* print some info on the spheres */
	print_sphere_information();
	break;
    }
}

static void timer(int value)
{
    if (rotate)
    {
	/* move the camera */
	update_cone(&shadow_volume->cone);

	/* test each intersection */
	test_intersections();
	
	/* re draw */
	glutPostRedisplay();
    }

    glutTimerFunc(10, timer, 0);
}


static void init()
{
    /* create the cone */
    shadow_volume = xg_shadow_volume_default(xg_shadow_volume_new());
    shadow_volume->cone.half_angle = CONE_HALF_ANGLE;

    /* create the spheres */
    spheres = (CLUsphere**) malloc (NUM_SPHERES * sizeof(CLUsphere*));
    
    /* create the temp_cones */
    temp_cones = (CLUcone**) malloc (NUM_SPHERES * sizeof(CLUcone*));
    
    /* create the sphere_intersections array */
    sphere_intersections = (int*) malloc (NUM_SPHERES * sizeof(int));

    {
	unsigned int i;

	for (i = 0 ; i < NUM_SPHERES ; i++)
	{
	    /* create a new sphere */
	    spheres[i] = cluDefaultSphere(cluNewSphere());

	    /* randomly place it */
	    cluSetVertex(&spheres[i]->origin,
			 -5.0f + (rand() * 10.0f) / RAND_MAX,
			 -5.0f + (rand() * 10.0f) / RAND_MAX,
			 -5.0f + (rand() * 10.0f) / RAND_MAX);

	    /* make a sphere of random size */
	    spheres[i]->radius = (rand() * 0.5f) / RAND_MAX;

	    /* make a default cone */
	    temp_cones[i] = cluDefaultCone(cluNewCone());
	}
    }

    /* zoom out from scene */
    clut_set_zoom(-15.0f);

    /* set initial rotation to zero */
    rotate = true;
    rotation_angle = 0.0f;
    rotation_axis = cluSetNormal(clDefaultNormal(clNewNormal()), 1.0f, 0.0f, 0.0f);
    rotation_quat = cluDefaultQuaternion(cluNewQuaternion());
    rotation_matrix = clDefaultMatrix(clNewMatrix());

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glEnable(GL_COLOR_MATERIAL);
}

int main(int argc, char *argv[])
{
    glutInit(&argc, argv);
    
    glutInitWindowSize(640, 480);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutCreateWindow("cluConeIntersectSphere() test");

    /* register the standard clut callbacks for motion and keys etc. */
    clut_register_callbacks();
    
    glutDisplayFunc(&draw);
    glutKeyboardFunc(&key);
    glutTimerFunc(10, &timer, 0);

    printf("keys:\n");
    printf("\tr\t\ttoggle rotation\n");
    printf("\ti\t\tprint sphere information\n");

    init();

    glutMainLoop();

    return 1;
}
