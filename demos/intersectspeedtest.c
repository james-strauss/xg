/* speed test */

#include <cl.h>
#include <clu.h>
#include <clio.h>

#include <xg.h>

CLvertex   ray_origin;

CLUray     ray;

CLvertex   v0;
CLvertex   v1;
CLvertex   v2;

CLUsphere  sphere;

CLvertex   result;

bool       intersection;

static void init(void)
{
    /* setup ray origin */
    cluSetVertex(&ray.origin, 0.0f, 0.0f, 0.0f);
    cluSetNormal(&ray.direction, 0.0f, 0.0f, 1.0f);   

    /* create a triangle */
    cluSetVertex(&v0, -0.5f, -0.5f, -0.5f);
    cluSetVertex(&v1, 0.5f, -0.5f, -0.5f);
    cluSetVertex(&v2, 0.0f, 0.5f, -0.5f);

    /* create the sphere */
    cluSetVertex(&sphere.origin, 0.0f, 0.0f, -1.0f);
    sphere.radius = 0.5;
}

static void test(void)
{
    unsigned int i;
    int start;
    int end;

    /* triangle test */

    /* start timer */
    start = glutGet(GLUT_ELAPSED_TIME);

    for (i = 0 ; i < 10000000 ; i++)
    {
#if 0
	intersection = cluRayIntersectTriangle(&result, &ray, &v0, &v1, &v2);
#else
	intersection = cluRayIntersectSphere(&result.x, &ray, &sphere);
#endif
    }

    /* end timer */
    end = glutGet(GLUT_ELAPSED_TIME);

    /* printout */
    if (intersection)
    {
	printf("intersection TRUE\n");
    }
    else
    {
	printf("intersection FALSE\n");
    }

    printf("%d to %d = %d\n", start, end, end-start);

}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    init();

    test();
    
    return 0;
}
