#include <cl.h>
#include <clu.h>
#include <clio.h>
#include <clut.h>
#include <xg.h>

#ifdef __LINUX__
#include <GL/glut.h>
#endif

#ifdef __APPLE__
#include <GLUT/glut.h>
#endif

#define SIZE5 20
#define SIZE4 16
#define SIZE3 12
#define SIZE2 8
#define SIZE1 4

CLlight light0;

void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    clLoadLight(&light0);
    
    glPushMatrix();
 
    clut_motion_translate();
    clut_motion_rotate();

#if 0
    glDisable(GL_LIGHTING);
    clut_render_axis(1.0f);
    glEnable(GL_LIGHTING);
#endif

    glColor4f(0.0f, 0.0f, 0.0f, 1.0f);

    glTranslatef(-2.0f, 1.35f, 0.0f);
    glutSolidSphere(0.5f, SIZE5, SIZE5);
    
    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.5f, SIZE4, SIZE4);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.5f, SIZE3, SIZE3);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.5f, SIZE2, SIZE2);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.5f, SIZE1, SIZE1);




    glTranslatef(-4.0f, -1.0f, 0.0f);
    glutSolidSphere(0.4f, SIZE5, SIZE5);
    
    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.4f, SIZE4, SIZE4);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.4f, SIZE3, SIZE3);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.4f, SIZE2, SIZE2);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.4f, SIZE1, SIZE1);




    glTranslatef(-4.0f, -0.8f, 0.0f);
    glutSolidSphere(0.3f, SIZE5, SIZE5);
    
    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.3f, SIZE4, SIZE4);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.3f, SIZE3, SIZE3);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.3f, SIZE2, SIZE2);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.3f, SIZE1, SIZE1);





    glTranslatef(-4.0f, -0.6f, 0.0f);
    glutSolidSphere(0.2f, SIZE5, SIZE5);
    
    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.2f, SIZE4, SIZE4);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.2f, SIZE3, SIZE3);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.2f, SIZE2, SIZE2);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.2f, SIZE1, SIZE1);





    glTranslatef(-4.0f, -0.4f, 0.0f);
    glutSolidSphere(0.1f, SIZE5, SIZE5);
    
    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.1f, SIZE4, SIZE4);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.1f, SIZE3, SIZE3);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.1f, SIZE2, SIZE2);

    glTranslatef(1.0f, 0.0f, 0.0f);
    glutSolidSphere(0.1f, SIZE1, SIZE1);


    glPopMatrix();
    
    glFlush();
    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
    case 27:
	exit(0);
    }
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800,600);
    glutInitWindowPosition(0,0);
    glutCreateWindow("figure3");

    clut_set_projection(CLUT_PROJECTION_ORTHOGRAPHIC);
    clut_register_callbacks();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    
    xg_params_disable(XG_PARAMS_VERBOSE);
    
    xg_params_handler(argc, argv, "xgtreeviewer", false, false);
    
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    cluSetLightSubtle(clDefaultLight(&light0));
    light0.position[2] = -10.0f;
    
    glEnable(GL_LIGHTING);
    glEnable(light0.id);
    
    glutMainLoop();
    
    return 1;
}
