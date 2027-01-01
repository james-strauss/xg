/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : 
*/

#include <xg.h>

#define XG_PARTICLE_LIFESPAN 500
#define XG_NUM_PARTICLES     1

typedef struct XGParticle           XGParticle;

struct XGParticle
{
    CLvertex     origin;            /* */
    CLnormal     velocity;          /* */

    unsigned int life;
    bool         collide;
};

XGParticle**  particles;

XGModel*      xgmodel;
XGLod*        xglod;

float         fps;
unsigned int  frame_count;

/*!
  \todo This is code copied from xg/demos/xgraytrace.c Remove the
  duplication and add to API.
*/
static bool ray_intersect_xgmodel(float* t, const CLUray* ray, const XGModel* xgmodel, unsigned int node_index)
{
    bool intercept;
    XGNode* this_node;
    float t_new = FLT_MAX;

    CLmesh* mesh;
    CLprimitiveset* primitiveset;

    mesh = xgmodel->fine_topology->mesh;
    primitiveset = mesh->primitivesets[0];
    
#if 1
    printf("%s() : node %u (t = %f) \n", __FUNCTION__, node_index, *t);
#endif

    /* get a pointer to this node */
    this_node = &xgmodel->merge_tree->nodes[node_index];

    /* determine intersection */
    intercept = cluRayIntersectSphere(&t_new, ray, &this_node->triangle_bound);
        
    /* if intercept is false, return false */
    if (!intercept)
    {
#if 1
	printf("%s() : node %u (t = %f) top level return false\n", __FUNCTION__, node_index, *t);
#endif
	return false;
    }
    
    /*
      if this is a leaf node, check the geometry within
      otherwise, check the node's children
    */
    if (xg_node_is_leaf(this_node) || (this_node->triangle_bound.radius < 0.0f))
    {
	bool ray_sphere_result;

	ray_sphere_result = cluRayIntersectSphere(t, ray, &this_node->triangle_bound);
	
#if 1
	printf("%s() : node %u (t = %f) leaf return %s\n",
	       __FUNCTION__,
	       node_index,
	       *t,
	       xg_bool_translate(ray_sphere_result));
#endif
#if 0
	cluPrintRay(ray);
	cluPrintSphere(&this_node->triangle_bound);
	printf("t= %f\n", *t);
#endif
	
	/* check for intersection with triangle bounding sphere */
	return ray_sphere_result;
    }
    else
    {
	/* check this node's children */	
	bool   intersection = false;
	
	if (xg_node_is_superroot(this_node))
	{
	    XGListLink* iterator;

	    for(iterator = xgmodel->merge_tree->superroot_children->first ; iterator ; iterator = iterator->next)
	    {
		if (ray_intersect_xgmodel(&t_new, ray, xgmodel, iterator->item))
		{
		    intersection = true;

		    /* update t */
		    if (t_new < *t)
		    {
			printf("update t to %f\n", t_new);
			*t = t_new;
		    }
		}		
	    }
	}
	else
	{
	    /* for each child */
	    //printf("try child %u\n", this_node->children[0]);
	    if (ray_intersect_xgmodel(t, ray, xgmodel, this_node->children[0]))
	    {
		intersection = true;

		/* update t */
		if (t_new < *t)
		{
		    printf("update t to %f\n", t_new);
		    *t = t_new;
		}
	    }
	    
	    //printf("try child %u\n", this_node->children[1]);
	    if (ray_intersect_xgmodel(t, ray, xgmodel, this_node->children[1]))
	    {
		intersection = true;
		
		/* update t */
		if (t_new < *t)
		{
		    printf("update t to %f\n", t_new);
		    *t = t_new;
		}
	    }
	}
	
#if 1
	printf("%s() : node %u (t = %f) children return %s\n",
	       __FUNCTION__,
	       node_index,
	       *t,
	       xg_bool_translate(intersection));
#endif
	return intersection;
    }
}

bool particle_intersect_xgmodel(XGParticle* particle, const XGModel* xgmodel)
{
    float  t    = FLT_MAX;
    CLUray ray;
    
    clCopyVertex(&ray.origin, &particle->origin);
    clCopyNormal(&ray.direction, &particle->velocity);

    /* do something with the t value */
    /* if (t < cluNormalMagnitude(&offset) + CL_EPSILON) */

    return ray_intersect_xgmodel(&t, &ray, xgmodel, xgmodel->merge_tree->num_nodes - 1);
}

static void draw_string(char* s)
{
    static GLuint display_lists;
    static GLboolean first_run = GL_TRUE;
    
    if (first_run)
    {
	unsigned int i;
	
	display_lists = glGenLists(95);

	for (i = 32; i <= 127; i++)
	{
	    glNewList(display_lists + i, GL_COMPILE);
	    glutBitmapCharacter(GLUT_BITMAP_8_BY_13, (char)i);
	    glEndList();
	}

	first_run = GL_FALSE;
    }

    if (s && strlen(s)) 
    {
	while (*s) 
	{
	    glCallList(display_lists + *s);
	    s++;
	}
    }
}






XGParticle* xg_particle_new()
{
    XGParticle* particle;

    /* malloc new particle */
    particle = (XGParticle*) CL_MALLOC (sizeof(XGParticle));

    /* create random origin */
#if 0
    cluSetVertex(&particle->origin,
		 (float) rand() / (float) RAND_MAX - 0.5f,
		 (float) rand() / (float) RAND_MAX + 1.0f,
		 (float) rand() / (float) RAND_MAX - 0.5f);
#else
    cluSetVertex(&particle->origin, 0.0f, 2.0f, 0.0f);
#endif
    
    /* create 0 velocity vector */
    cluSetNormal(&particle->velocity, 0.0f, -0.2f, 0.0f);
    
    particle->life = XG_PARTICLE_LIFESPAN;

    return particle;
}




void particles_step(void)
{
    unsigned int i;

    //CL_FUNCENTRY();
    
    for (i = 0 ; i < XG_NUM_PARTICLES ; i++)
    {
	XGParticle* p;

	/* get quick pointer to the particle */
	p = particles[i];

	/* decrement life */
	p->life--;
	
	/* if remaining particle life is zero or particle falls out of the simulation volume, replace it */
	if ((p->life == 0) || (p->origin.y < -2.0f))
	{
	    /* replace it */
	    free(p);
	    
	    particles[i] = xg_particle_new();
	}
	
	/* add gravity */
	p->velocity.j -= 0.000098f;

	/* swap old origin and new origin */
	cluVertexAdd(&p->origin, &p->velocity);

	/* check for object intersection */
	if (particle_intersect_xgmodel(p, xgmodel))
	{
	    float dot;
	    CLnormal normal_component;
	    CLnormal tangential_component;
	    CLnormal normal;
	    
#if 1
	    printf("%s() : collide\n", __FUNCTION__);
	    p->collide = true;
#endif
	    
	    /* generate normal component */
	    dot = cluNormalDotProduct(&normal, &p->velocity);
	    clCopyNormal(&normal_component, &normal);
	    cluNormalScale(&normal_component, dot);
	    
	    /* generate tangential component */
	    clCopyNormal(&tangential_component, &p->velocity);
	    cluNormalSubtract(&tangential_component, &normal_component);
	    cluNormalScale(&tangential_component,
			   0.5f); /* friction */
	    
	    /* generate reflection vector */
	    cluVertexSubtract(&p->origin, &tangential_component);
	    cluNormalScale(&normal_component,
			   -0.5f); /* restitution */
	    
	    cluVertexSubtract(&p->origin, &normal_component);
	    
	}
	else
	{
#if 1
	    printf("%s() : NO collide\n", __FUNCTION__);
	    p->collide = false;
#endif 
	}
	cluVertexAdd(&p->origin, &p->velocity);
    }

    //    CL_FUNCEXIT();

}

static void particles_draw(void)
{
    unsigned int i;
    XGParticle* particle;
    CLvertex    ray_destination;

    for (i = 0 ; i < XG_NUM_PARTICLES ; i++)
    {
	particle = particles[i];
		
	/* green for colliding particles, red for others */
	if (particle->collide)
	{
	    glColor4f(0.0f, 1.0f, 0.0f, 1.0f);
	}
	else
	{
	    glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
	}
	
#if 1
	/* render as points */
	glBegin(GL_POINTS);
	glVertex3fv((GLfloat*)&particle->origin);
	glEnd();
#else
	/* render as spheres */
	
	/* draw origin */
	glPushMatrix();
	glTranslatef(particle->origin.x, particle->origin.y, particle->origin.z);
	glutSolidSphere(0.02f, 16, 16);
	glPopMatrix();

	/* draw old origin */
	glPushMatrix();
	glTranslatef(particle->last_origin.x, particle->last_origin.y, particle->last_origin.z);
	glutSolidSphere(0.005f, 16, 16);
	glPopMatrix();
#endif

	/* draw ray */
	clCopyVertex(&ray_destination, &particle->origin);
	cluVertexAdd(&ray_destination, &particle->velocity);
	glBegin(GL_LINES);
	glVertex3fv((GLfloat*) &particle->origin);
	glVertex3fv((GLfloat*) &ray_destination);
	glEnd();
    }
}

static void draw(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

#if 0
    glPushMatrix();
    gluLookAt(0.0, 0.5, 1.0,
	      0.0, 0.0, 0.0,
	      0.0, 1.0, 0.0);
#endif

    glPushMatrix();

    clut_motion_translate();
    clut_motion_rotate();

    //clut_render_axis(5.0f);

#if 1
    /* render the model */
    clRenderMeshVisible(xglod->topology->mesh, (const bool**)xglod->active_polygons);    
#endif

    /* draw node indices */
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
	    glTranslatef(0.1 * normal->i, 0.1 * normal->j, 0.1 * normal->k);
	    sprintf(node_string, "%u", iterator->item);
	    glRasterPos2f(0.0f, 0.0f);
	    draw_string(node_string);
	    glPopMatrix();  
	}

	glEnable(GL_LIGHTING);
    }

    /* render particles */
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPointSize(4.0f);
    glColor3f(1.0f, 0.0f, 0.0f);
    particles_draw();
    glDisable(GL_BLEND);
    glPopMatrix();

    /* draw num_particles string */
    {
	static char string0[80];
	static char string1[80];

	sprintf(string0, "num_particles: %u\n", XG_NUM_PARTICLES);
	sprintf(string1, "fps = %f\n", fps);

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glRasterPos2f(-0.9f, -0.9f);
	draw_string(string0);
	glRasterPos2f(-0.9f, -0.85f);
	draw_string(string1);
	glPopMatrix();	
    }

    glEnable(GL_LIGHTING);

    glPopMatrix();

    glutSwapBuffers();
    glutPostRedisplay();

    frame_count++;
}

/*!
  \todo Escape key doesnt free data before exit() !
*/
static void key(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 27: /* escape key */
	

	exit(0);
	break;

    case 's':
	particles_step();
	break;
    }
}

static void fps_timer(int value)
{
    static int old_time = 0;
    int new_time;
    int elapsed_time;

    /* get new time */
    new_time = glutGet(GLUT_ELAPSED_TIME);
    
    /* calc elapsed time */
    elapsed_time = new_time - old_time;

    /* swap old and new for next calc */
    old_time = new_time;

    /* calc fps */
    fps = (float) frame_count / (float) elapsed_time * 1000.0f;
    
    /* reset frame_count */
    frame_count = 0;

    glutTimerFunc(100, &fps_timer, 0); 
}

static void step_timer(int value)
{
    particles_step();

    glutTimerFunc(10, &step_timer, 0);
}

static void init(char* filename)
{
    unsigned int i;
    FILE*        in_file;

    CL_FUNCENTRY();
    
    /* load the xgmodel */
    printf("open file %s\n", xg_params_input_filename());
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
    printf("done\n");

    /* get the original fine detail model as a XGLod */
    printf("generating an initial LOD\n");
    xglod = xg_model_get_highest_LOD(xgmodel);
    printf("done\n");

    /* create the particles */
    printf("create %u particles\n", XG_NUM_PARTICLES);
    {
	particles = (XGParticle**) CL_MALLOC (XG_NUM_PARTICLES * sizeof(XGParticle*));
	
	for (i = 0 ; i < XG_NUM_PARTICLES ; i++)
	{
	    particles[i] = xg_particle_new();
	}
    }
    printf("done\n");

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    /* set zoom */
    clut_set_zoom(5.0f);
    printf("zoom = %f\n", clut_get_zoom());
    
    CL_FUNCEXIT();
}

int main(int argc, char *argv[])
{
    glutInit(&argc, argv);
    glutInitWindowSize(640, 480);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutCreateWindow("xgpointcollision");

    clut_register_callbacks();

    //glutReshapeFunc(&reshape);
    glutDisplayFunc(&draw);
    glutKeyboardFunc(&key);
    //glutTimerFunc(10, &step_timer, 0);
    glutTimerFunc(100, &fps_timer, 0);

    xg_params_handler(argc, argv, "xgpointcollision", true, false);

    init(argv[1]);

    glutMainLoop();

    return 1;
}
