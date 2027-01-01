#include <xg.h>

#define CONE_LENGTH 6.0f
#define CONE_HALF_ANGLE 10.0f

CLUray*    ray;
CLvertex*  ray_destination;

CLvertex*  v0;
CLvertex*  v1;
CLvertex*  v2;

CLUsphere* sphere;

CLvertex*  result;

bool       triangle_mode = true;  /* true == triangle mode, false == sphere mode */

bool       intersection = false;
char       render_string[XG_DEFAULT_STRING_LENGTH];

bool       draw_uv = true;

static void render_triangle(void)
{
    glBegin(GL_TRIANGLES);
    glVertex3f(v0->x, v0->y, v0->z);
    glVertex3f(v1->x, v1->y, v1->z);
    glVertex3f(v2->x, v2->y, v2->z);
    glEnd();
}

static void render_sphere(void)
{
    glPushMatrix();
    glTranslatef(sphere->origin.x, sphere->origin.y, sphere->origin.z);
    glutSolidSphere(sphere->radius, 32, 32);
    glPopMatrix();
}

/*!
  \todo Use clut_render_string instead, once it works!
*/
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

static void draw(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();
    
    /* draw target */
    glDisable(GL_LIGHTING);

    glColor4f(0.0f, 0.66f, 1.0f, 1.0f);
    
    //glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    if (triangle_mode)
    {
	render_triangle();
    }
    else
    {
	render_sphere();
    }

    glDisable(GL_BLEND);

#if 0    
    glColor4f(0.0f, 0.66f, 1.0f, 1.0f);

    glEnable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (triangle_mode)
    {
	render_triangle();
    }
    else
    {
	render_sphere();
    }
	
    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    
    glDepthMask(GL_TRUE);
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
#endif    

    /* draw axis */
    glDisable(GL_LIGHTING);
    glPushMatrix();
    glTranslatef(ray->origin.x, ray->origin.y, ray->origin.z);
    clut_render_axis(0.05f);
    glPopMatrix();
    glEnable(GL_LIGHTING);
    
    /* draw ray */
    glLineWidth(4.0f);
    if (intersection)
    {
	glColor4f(0.0f, 0.5f, 0.0f, 1.0f);
    }
    else
    {
	glColor4f(0.5f, 0.0f, 0.0f, 1.0f);
    }
    
    glDisable(GL_LIGHTING);

    {   
	CLvertex dest;
	
	clCopyVertex(&dest, &ray->origin);
	cluVertexAdd(&dest, &ray->direction);

	glBegin(GL_LINES);
	glVertex3f(ray->origin.x, ray->origin.y, ray->origin.z);
	glVertex3f(dest.x, dest.y, dest.z);
	glEnd();
    }

    glEnable(GL_LIGHTING);

#if 0
    /* draw ray_destination */
    glColor3f(0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glBegin(GL_POINTS);
    glVertex3f(ray_destination->x, ray_destination->y, ray_destination->z);
    glEnd();
    glPopMatrix();
#endif

    glPopMatrix();

    if (draw_uv)
    {
	/* draw information string */
	glDisable(GL_LIGHTING);
	glColor3f(0.0f, 0.0f, 0.0f);
	
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glRasterPos2f(-0.25f, -0.95f);
	drawstring(GLUT_BITMAP_8_BY_13, render_string);    
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
    }
   
    glutSwapBuffers();
}

static void update_ray()
{
    CLnormal difference;

    /* find the vector from ray->origin to ray_destination */
    cluNormalDifference(&difference, ray_destination, &ray->origin);

    /* copy to ray */
    clCopyNormal(&ray->direction, &difference);

    /* normalise */
    cluNormalNormalise(&ray->direction);

    /* test ray intersection */
    if (triangle_mode)
    {
	intersection = cluRayIntersectTriangle(result, ray, v0, v1, v2);
    }
    else
    {
	intersection = cluRayIntersectSphere(&result->x, ray, sphere);
    }

#if 0
    /* debug */
    printf("t= %f, u = %f, v = %f\n",
	   result->x,
	   result->y,
	   result->z);
#endif

    /* setup the string to be rendered */
    if (triangle_mode)
    {
	sprintf(render_string, "(t = %.2f, u = %.2f, v = %.2f)",
		result->x,
		result->y,
		result->z);
    }
    else
    {
	sprintf(render_string, "(t = %.2f)",
		result->x);
    }
}

static void key(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 27:  /* quit */
	exit(0);
	break;

    case 'w':
	ray_destination->y += 0.02;
	update_ray();
	break;

    case 's':
	ray_destination->y -= 0.02;
	update_ray();
	break;

    case 'a':
	ray_destination->z += 0.02;
	update_ray();
	break;
	
    case 'd':
	ray_destination->z -= 0.02;
	update_ray();
	break;

    case 't':
	triangle_mode = !triangle_mode;
	update_ray();
	break;

    case 'p':
	clut_motion_print();
	printf("zoom = %f\n", clut_get_zoom());
	break;

    case 'i':
	draw_uv = !draw_uv;
	break;
    }

    
 
    glutPostRedisplay();
}

static void init()
{
    printf("init\n");

    /* create the ray */
    ray = cluDefaultRay(cluNewRay());    
    cluSetVertex(&ray->origin, 0.5f, 0.0f, 0.0f);

    /* create ray destination */
    ray_destination = cluSetVertex(clNewVertex(), -0.5f, 0.0f, 0.0f);

    /* create result */
    result = clDefaultVertex(clNewVertex());

    /* create a triangle */
    v0 = cluSetVertex(clNewVertex(), 0.0f, -0.5f, -0.5f);

    v1 = cluSetVertex(clNewVertex(), 0.0f, 0.5f, 0.0f);
    v2 = cluSetVertex(clNewVertex(), 0.0f, -0.5f, 0.5f);

    /* create the sphere */
    sphere = cluDefaultSphere(cluNewSphere());
    cluSetVertex(&sphere->origin, 0.0f, 0.0f, 0.0f);
    sphere->radius = 0.1;

    /* update the ray state */
    update_ray();

    /* zoom out from scene */
    clut_set_zoom(1.3f);
    clut_motion_set(0.25f, -1.25f, 0.0f);

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glEnable(GL_COLOR_MATERIAL);

    glLineWidth(2.0f);
    glPointSize(3.0f);

    printf("init done\n");
}

int main(int argc, char *argv[])
{
    glutInit(&argc, argv);
    
    glutInitWindowSize(768, 768);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutCreateWindow("cluRayIntersectTriangle() test");

    /* register the standard clut callbacks for motion and keys etc. */
    clut_register_callbacks();
    
    /* clut_set_projection(CLUT_PROJECTION_ORTHOGRAPHIC); */
    
    glutDisplayFunc(&draw);
    glutKeyboardFunc(&key);

    init();

    glutMainLoop();

    return 1;
}
