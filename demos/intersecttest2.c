#include <xg.h>

#define CONE_LENGTH 6.0f
#define CONE_HALF_ANGLE 10.0f

XGShadowVolume* shadow_volume;
CLUsphere*      sphere;
CLUcone*        temp_cone;
int             sphere_intersection;

int shadow_volume_intersect_sphere(const XGShadowVolume* volume, const CLUsphere* sphere)
{
    float angle;
    float temp_cone_angle; /* radians */
    float volume_cone_angle; /* radians */
	
    /*
      create a temporary cone whose:
      - origin is the same as the shadow volume cone origin.
      - direction points toward the center of sphere
      - half_angle is sufficient to tightly enclose sphere.
    */
    cluSetConeSphereVertex(temp_cone, sphere, &volume->cone.origin);
    
    /*
      calculate the angle between the shadow volume cone direction and the
      temp cone direction
    */
    angle = xg_acos((cluNormalDotProduct(&volume->cone.direction,
					 &temp_cone->direction)));  /* batch4: NaN-proof */
    
    /*
      determine the correct values for temp_cone_angle and volume_cone_angle
      in radians
    */
    temp_cone_angle =   CL_DEG2RAD(temp_cone->half_angle);
    volume_cone_angle = CL_DEG2RAD(volume->cone.half_angle);
    
    if (!cluConeIntersect(&volume->cone, &sphere->origin))
    {
	return XG_SHADOW_IN;
    }
    else
    {
	return XG_SHADOW_OUT;
    }

#if 0    
    /* determine if sphere origin is in cone */
    if (angle <= volume_cone_angle)
    {
	return XG_SHADOW_IN;
    }
    else
    {
	return XG_SHADOW_OUT;
    }
#endif    

#if 0
    /* debug */
    printf("angle %f (%fdeg)\n", angle, CL_RAD2DEG(angle));
    /* end debug */

    if (angle > CL_DEG2RAD(volume->cone.half_angle + temp_cone.half_angle))
    {
	/* debug */
	printf("angle %f > (volume half angle %f + temp cone half angle %f) \n",
	       CL_RAD2DEG(angle),
	       volume->cone.half_angle,
	       temp_cone.half_angle);
	/* end debug */

	return XG_SHADOW_OUT;
    }
    
    if (volume->cone.half_angle > temp_cone.half_angle)
    {
	if (angle + CL_DEG2RAD(temp_cone.half_angle) <= CL_DEG2RAD(volume->cone.half_angle))
	{
	    return XG_SHADOW_IN;
	}
    }

    /* debug */
    printf("angle + temp cone angle %f ... volume half angle %f\n",
	   angle + CL_DEG2RAD(temp_cone.half_angle),
	   CL_DEG2RAD(volume->cone.half_angle));
    /* end debug */
    
    return XG_SHADOW_SPAN;
#endif
    
}

static void print_sphere_information(void)
{
    printf("shadow_volume\n");
    xg_shadow_volume_print(shadow_volume);
    printf("\n");

    switch (sphere_intersection)
    {
    case XG_SHADOW_IN:
	shadow_volume_intersect_sphere(shadow_volume, sphere);
	printf("sphere is IN\n");
	cluPrintSphere(sphere);
	printf("\n");
	break;
	
    case XG_SHADOW_SPAN:
	shadow_volume_intersect_sphere(shadow_volume, sphere);
	printf("sphere is SPAN\n");
	cluPrintSphere(sphere);
	printf("\n");
	break;
	
    case XG_SHADOW_OUT:
	break;
    }
}

static void test_intersection(void)
{
    sphere_intersection = shadow_volume_intersect_sphere(shadow_volume, sphere);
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
    glRotatef(CL_RAD2DEG(-xg_acos(cone->direction.k)), cone->direction.j, -cone->direction.i, 0.0f);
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
    /* set the color for this sphere according to intersection */
    switch(sphere_intersection)
    {
    case XG_SHADOW_IN:
	glColor4f(0.0f, 1.0f, 0.0f, 0.8f);
	break;
	
    case XG_SHADOW_OUT:
	glColor4f(1.0f, 0.0f, 0.0f, 0.8f);
	break;
	
    case XG_SHADOW_SPAN:
	glColor4f(0.0f, 1.0f, 1.0f, 0.8f);
	break;
    }
    
    glPushMatrix();
    
    /* translate to the sphere origin */
    glTranslatef(sphere->origin.x, sphere->origin.y, sphere->origin.z);
    
    /* render the sphere */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutSolidSphere(sphere->radius, 24, 8);
    glDisable(GL_BLEND);
    
    /* render the sphere wireframe */
    glEnable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutSolidSphere(sphere->radius, 24, 8);
    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    
    glPopMatrix();
    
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

static void draw(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.0f, 0.0f, 0.3f, 1.0f);
    
    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();
    
    glDisable(GL_LIGHTING);

    test_intersection();

    clut_render_axis(1.0f);
    draw_spheres();
    draw_cone(&shadow_volume->cone);

    /* draw the 45 degree lines */
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(5.0f, 5.0f, 0.0f);
    glEnd();

    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(5.0f, -5.0f, 0.0f);
    glEnd();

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

    case 'o': /* change projection to ortho */
	clut_set_projection(CLUT_PROJECTION_ORTHOGRAPHIC);
	break;

    case 'p': /* change projection to perspective */
	clut_set_projection(CLUT_PROJECTION_PERSPECTIVE);
	break;

    case ',': /* narrow cone angle */
	shadow_volume->cone.half_angle -= 1.0f;
	printf("half_angle = %f\n", shadow_volume->cone.half_angle);
	break;

    case '.': /* widen cone angle */
	shadow_volume->cone.half_angle += 1.0f;
	printf("half_angle = %f\n", shadow_volume->cone.half_angle);
	break;

    case 'a': /* move sphere UP */
	sphere->origin.y += 0.1f;
	break;

    case 'z': /* move sphere DOWN */
	sphere->origin.y -= 0.1f;
	break;
	
    case 'i': /* print some info on the spheres */
	print_sphere_information();
	break;
    }
    glutPostRedisplay();
}

static void init()
{
    /* create the cone */
    shadow_volume = xg_shadow_volume_default(xg_shadow_volume_new());
    shadow_volume->cone.half_angle = CONE_HALF_ANGLE;
    cluSetNormal(&shadow_volume->cone.direction, 1.0f, 0.0f, 0.0f);

    /* create the sphere */
    sphere = cluDefaultSphere(cluNewSphere());
    cluSetVertex(&sphere->origin, 5.0f, 0.0f, 0.0f);
    sphere->radius = 1.0f;

    /* create the temp_cone */
    temp_cone = cluDefaultCone(cluNewCone());
    
    /* zoom out from scene */
    clut_set_zoom(-20.0f);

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
    clut_set_projection(CLUT_PROJECTION_ORTHOGRAPHIC);
    
    glutDisplayFunc(&draw);
    glutKeyboardFunc(&key);

    printf("keys:\n");
    printf("\to\t\tchange to orthographic projection\n");
    printf("\tp\t\tchange to perspective projection\n");
    printf("\t,\t\tnarrow cone angle\n");
    printf("\t.\t\twiden cone angle\n");
    printf("\ta\t\tmove sphere up\n");
    printf("\tz\t\tmove sphere down\n");
    printf("\ti\t\tprint information\n");

    init();

    glutMainLoop();

    return 1;
}
