/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Output is a figure for the thesis depicting some aspect of raytracing.
*/

/* raytrace */

#include <cl.h>
#include <clu.h>
#include <clio.h>

#include <xg.h>

#define    NUM_RAYS_X 640
#define    NUM_RAYS_Y 480

#define    SWEEP_X 1.0f
#define    SWEEP_Y 1.0f

XGModel*   xgmodel;
XGLod*     xglod;

char*      filename;
FILE*      in_file;

CLvertex   ray_origin;
CLvertex   object_origin;

CLUray**   rays;                 /* the rays */
bool**     rays_hits;            /* boolean for hits */
float**    rays_ts;              /* t value of hits */

CLimage*   image;
CLtexture* texture;

bool*      node_visited;

/* rendering */
bool draw_mode_axis = true;
bool draw_mode_camera = true;
bool draw_mode_object = true;
bool draw_mode_object_wireframe = true;
bool draw_mode_rays = true;
bool draw_mode_rays_hits = true;
bool draw_mode_image = true;

char polygon_string[XG_DEFAULT_STRING_LENGTH];

/* instrumentation */
unsigned int num_rays = 0;
unsigned int num_hits = 0;
unsigned int num_sphere_tests = 0;
unsigned int num_triangle_tests = 0;

XGList** adjacent_polygons;

/*!
  \todo Get rid of this!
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

#if 1
	    if ((i < 288 || i > 292) || (j < 248 || j > 252))
#else
	    if ((i < 280 || i > 300))
#endif
	    {
		cluSetVertex(&ray_destination,
			     0.0f, 0.0f, 0.0f);
	    }
	    else
	    {
		/* calc destination for this ray */
		cluSetVertex(&ray_destination,
			     start_x + (interval_x * i), start_y + (interval_y * j), -1.0f + ray_origin.z);
	    }
	    
	    /* setup a ray */
	    cluSetRayOriginDestination(&rays[i][j],
				       &ray_origin,
				       &ray_destination);

	    /* scale rays */
	    cluNormalScale(&rays[i][j].direction, 3.0f);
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
	    clut_render_ray(&rays[i][j]);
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

    glDisable(GL_LIGHTING);

    /* draw viewport on viewplane */
    glColor3f(1.0f, 0.0f, 1.0f);
    
    glBegin(GL_LINE_LOOP);
    glVertex3f(-0.5f, -0.5f, -1.0f);
    glVertex3f(0.5f, -0.5f, -1.0f);
    glVertex3f(0.5f, 0.5f, -1.0f);
    glVertex3f(-0.5f, 0.5f, -1.0f);
    glEnd();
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

    //glRotatef(270.0f, 0.0f, 0.0f, 1.0f);
    //glTranslatef(1.0f, 0.0f, 0.0f);

    /* orient the scene correctly */
    clut_motion_translate();
    clut_motion_rotate();

    if (draw_mode_axis)
    {
	/* draw the origin */
	glDisable(GL_LIGHTING);
	//glTranslatef(-object_origin.x, -object_origin.y, -object_origin.z);
	clut_render_axis(1.0f);
    }

    if (draw_mode_camera)
    {
	/* draw the camera */
	glPushMatrix();
	glTranslatef(-object_origin.x, -object_origin.y, -object_origin.z);
	draw_camera();
	glPopMatrix();
    }

    if (draw_mode_object)
    {
	/* draw the object */
	glEnable(GL_LIGHTING);
	glPushMatrix();
	//glTranslatef(object_origin.x, object_origin.y, object_origin.z);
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
	//glTranslatef(object_origin.x, object_origin.y, object_origin.z);
	clRenderMeshVisible(xglod->topology->mesh, (const bool**)xglod->active_polygons);
	glPopMatrix();
	clEnable(CL_COLOURS);
	glDisable(GL_LINE_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_BLEND);

	glEnable(GL_LIGHTING);
    }

    if (draw_mode_rays)
    {
	/* draw rays */
	glDisable(GL_LIGHTING);
	glPushMatrix();
	//glTranslatef(object_origin.x, object_origin.y, object_origin.z);
	draw_rays();
	glPopMatrix();
    }

#if 0
    if (draw_mode_image)
    {
	/* draw the image */
	glEnable(GL_TEXTURE_2D);
	clLoadTexture(texture);
	glTranslatef(-object_origin.x, -object_origin.y, -object_origin.z);
	draw_sprite();
	glDisable(GL_TEXTURE_2D);
    }
#endif

#if 0
    /* draw polygon indices */
    glPushMatrix();
    //glTranslatef(object_origin.x, object_origin.y, object_origin.z);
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

    /* setup object origin */
    object_origin.x = 0.0f;
    object_origin.y = 0.0f;
    object_origin.z = -2.0f;
    
    /* setup ray origin */
    ray_origin.x = -object_origin.x;
    ray_origin.y = -object_origin.y;
    ray_origin.z = -object_origin.z;

    /* set initial zoom */
    clut_set_zoom(2.0f);
    clut_motion_set(0.0f, 1.5f, 0.0f);

    glPointSize(2.0f);

    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);

    glEnable(GL_DEPTH_TEST);

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    /* create the rays */
    printf("create rays\n");
    create_rays();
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
    //clut_set_projection(CLUT_PROJECTION_ORTHOGRAPHIC);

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
