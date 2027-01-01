/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Visualisation of merge tree within a given XGModel file.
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

const GLdouble XGM_NODE_SIZE = 5.0;
const GLdouble XGM_ACTIVE_NODE_SIZE = 7.5;
const GLdouble XGM_CURRENT_NODE_SIZE = 10.0;
const GLint    XGM_SPHERE_SLICES = 8;
const GLint    XGM_SPHERE_STACKS = 8;
const GLdouble TEXT_OFFSET = 15.0;
const GLuint   WINDOW_WIDTH = 1000;
const GLuint   WINDOW_HEIGHT = 700;
const GLfloat  XG_TREEVIEWER_GENERATION_GAP = 50.0f;

#define XG_TREEVIEWER_VIEW_TREE 1        /* view the whole tree and once with the three (or more) roots at the top and the whole tree below */
#define XG_TREEVIEWER_VIEW_NODE 2        /* view centered on one node at the top */

XGView*          view;

XGModel*         xgmodel;
XGLod*           xglod;

XGNode*          nodes;

FILE*            in_file;

GLuint           font_base;

char*            temp_string;
unsigned int     current_node_index;

unsigned int     view_mode = XG_TREEVIEWER_VIEW_NODE;

XGInstrumentation* ins;

CLcolour         vis_unknown_node_colour;
CLcolour         invisible_outside_view_volume_node_colour;
CLcolour         invisible_backfacing_normals_node_colour;
CLcolour         invisible_insufficient_screenspace_node_colour;
CLcolour         invisible_not_silhouette_node_colour;
CLcolour         visible_partial_node_colour;
CLcolour         visible_node_colour;
CLcolour         superroot_colour;

/*!
  \todo In xgtreeviewer.c, leaf nodes should be aligned at bottom rather than root nodes aligned at top.
  \todo In xgtreeviewer.c, add ability to view the set of other nodes that can be reached via left_index and right_index traversals.
  \todo In xgtreeviewer.c, improve the display, maybe draw the activeness first so that it doesnt overlap the nodes themselves.
*/

void init(void)
{
    /* load the XGModel from a file */
    in_file = fopen(xg_params_input_filename(), "r");
    xgmodel = xg_model_default(xg_model_new());
    xg_model_read(xgmodel, in_file);
    fclose(in_file);
    
    /* get the highest LOD available from this XGModel */
    xglod = xg_model_get_highest_LOD(xgmodel);

    /* make xgview */
    view = xg_view_cone_setup(xg_view_default(xg_view_new()));
    
    /* create a temporary string */
    temp_string = (char*)malloc(XG_DEFAULT_STRING_LENGTH * sizeof(char));

    /* temporary pointer directly to the nodes array */
    nodes = xgmodel->merge_tree->nodes;

    /* make XGInstrumentation struct */
    ins = xg_instrumentation_default(xg_instrumentation_new());

    /* make colours */
    cluSetColour(&vis_unknown_node_colour, 1.0f, 1.0f, 1.0f, 1.0f); /* white */
    cluSetColour(&invisible_outside_view_volume_node_colour, 0.0f, 1.0f, 1.0f, 1.0f); /* light blue */
    cluSetColour(&invisible_backfacing_normals_node_colour, 1.0f, 1.0f, 0.0f, 1.0f); /* yellow */
    cluSetColour(&invisible_insufficient_screenspace_node_colour, 1.0f, 0.0f, 1.0f, 1.0f); /* purple */
    cluSetColour(&invisible_not_silhouette_node_colour, 1.0f, 0.0f, 0.0f, 1.0f); /* red */
    cluSetColour(&visible_partial_node_colour, 0.0f, 0.0f, 1.0f, 1.0f); /* blue */
    cluSetColour(&visible_node_colour, 0.0f, 1.0f, 0.0f, 1.0f); /* green */
    cluSetColour(&superroot_colour, 1.0f, 0.5f, 0.0f, 1.0f); /* orange */
    
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    printf("1\ttree view\n");
    printf("2\tnode view\n");
    printf("e\tmove to parent\n");
    printf("a\tmove to left sibling\n");
    printf("f\tmove to right sibling\n");
    printf("s\tmove to left child\n");
    printf("d\tmove to right child\n");
}

void print_stroke_string_fast(char* s)
{
    glPushAttrib(GL_LIST_BIT);
    glListBase(font_base);
    glCallLists(strlen(s), GL_UNSIGNED_BYTE, (GLubyte*) s);
    glPopAttrib();
}

void render_node(unsigned int node_index, float width)
{
    float       child_width;
    
    glPushMatrix();

    /* draw red sphere for current_node */
    if (node_index == current_node_index)
    {
	glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
	glutSolidSphere(XGM_CURRENT_NODE_SIZE, XGM_SPHERE_SLICES, XGM_SPHERE_STACKS);
    }

    /* draw blue sphere for active_nodes */
    if (xg_lod_node_is_active(xglod, node_index))
    {
	glColor4f(0.0f, 0.0f, 1.0f, 1.0f);
	glutSolidSphere(XGM_ACTIVE_NODE_SIZE, XGM_SPHERE_SLICES, XGM_SPHERE_STACKS);
    }

    /* change colour */
    switch (view->xg_view_node_visibility(xglod, node_index, ins))
    {
    case XG_VIS_UNKNOWN:
	glColor4fv((GLfloat*) &vis_unknown_node_colour);
	break;
	
    case XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME:
	glColor4fv((GLfloat*) &invisible_outside_view_volume_node_colour);
	break;
	
    case XG_VIS_INVISIBLE_BACKFACING_NORMALS:
	glColor4fv((GLfloat*) &invisible_backfacing_normals_node_colour);
	break;
	
    case XG_VIS_INVISIBLE_INSUFFICIENT_SCREENSPACE:
	glColor4fv((GLfloat*) &invisible_insufficient_screenspace_node_colour);
	break;

    case XG_VIS_INVISIBLE_NOT_SILHOUETTE:
	glColor4fv((GLfloat*) &invisible_not_silhouette_node_colour);
	break;
	
    case XG_VIS_VISIBLE_PARTIAL:
	glColor4fv((GLfloat*) &visible_partial_node_colour);
	break;
	
    case XG_VIS_VISIBLE:
	glColor4fv((GLfloat*) &visible_node_colour);
	break;

    default:
	printf("%s() : ERROR : unrecognised visibility type\n", __FUNCTION__);
	exit(1);
    }

    /* change colour for superroots */
    if (xg_node_is_superroot(&xgmodel->merge_tree->nodes[node_index]))
    {
	glColor4fv((GLfloat*) &superroot_colour);
    }
    
    /* draw sphere */
    glutSolidSphere(XGM_NODE_SIZE, XGM_SPHERE_SLICES, XGM_SPHERE_STACKS);
    
    if (width > 10)
    {
	/* draw node_index text */
	glPushMatrix();
	glTranslatef(0.0f, TEXT_OFFSET, 0.0f);
	glScalef(0.1f, 0.1f, 1.0f);
	sprintf(temp_string, "%d", (unsigned int) node_index); 
	print_stroke_string_fast(temp_string);
	glPopMatrix();
    }
    
    /* divide width into num_children */
    child_width = width / 2;
    
    /* go all the way left */
    glTranslatef(-width / 2.0f, -XG_TREEVIEWER_GENERATION_GAP, 0.0f);
    
    glTranslatef(child_width / 2.0f, 0.0f, 0.0f);
    render_node(nodes[node_index].children[0], child_width);
    glTranslatef(child_width, 0.0f, 0.0f);
    render_node(nodes[node_index].children[1], child_width);

    glPopMatrix();
}

void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    /* translate to top left, write the filename along top of screen */
    glPushMatrix();
    
    glTranslatef(-WINDOW_WIDTH / 2.0f + TEXT_OFFSET, WINDOW_HEIGHT / 2.0f - XGM_NODE_SIZE * 2.0f - TEXT_OFFSET, 0.0f);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glScalef(0.1f, 0.1f, 1.0f);
    sprintf(temp_string, "%s", xg_params_input_filename());
    print_stroke_string_fast(temp_string);
    
    glPopMatrix();

    /* translate to bottom center, write some status information down the bottom of the screen */
    glPushMatrix();
    
    glTranslatef(0.0f , -WINDOW_HEIGHT / 2.0f + XGM_NODE_SIZE * 2.0f + TEXT_OFFSET, 0.0f);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glScalef(0.1f, 0.1f, 1.0f);
    sprintf(temp_string, "node index : %u type : %s", (unsigned int) current_node_index, xg_define_translate(nodes[current_node_index].type));
    print_stroke_string_fast(temp_string);
    
    glPopMatrix();

    /* translate to bottom left, draw the legend */
    glPushMatrix();
    glTranslatef(-WINDOW_WIDTH / 2.0f + TEXT_OFFSET, -WINDOW_HEIGHT / 2.0f + XGM_NODE_SIZE * 2.0f + TEXT_OFFSET, 0.0f);
    glScalef(0.1f, 0.1f, 1.0f);

    glColor4fv((GLfloat*) &vis_unknown_node_colour);
    sprintf(temp_string, "UNKNOWN ");
    print_stroke_string_fast(temp_string);
    
    glColor4fv((GLfloat*) &invisible_outside_view_volume_node_colour);
    sprintf(temp_string, "VIEW_VOLUME ");
    print_stroke_string_fast(temp_string);

    glColor4fv((GLfloat*) &invisible_backfacing_normals_node_colour);
    sprintf(temp_string, "BACKFACE ");
    print_stroke_string_fast(temp_string); 

    glColor4fv((GLfloat*) &invisible_insufficient_screenspace_node_colour);
    sprintf(temp_string, "SCREENSPACE ");
    print_stroke_string_fast(temp_string);
    
    glColor4fv((GLfloat*) &invisible_not_silhouette_node_colour);
    sprintf(temp_string, "SILHOUETTE ");
    print_stroke_string_fast(temp_string);
	
    glColor4fv((GLfloat*) &visible_partial_node_colour);
    sprintf(temp_string, "PARTIAL ");
    print_stroke_string_fast(temp_string); 
    
    glColor4fv((GLfloat*) &visible_node_colour);
    sprintf(temp_string, "FULL ");
    print_stroke_string_fast(temp_string); 	
    
    glPopMatrix();

    switch(view_mode)
    {
    case XG_TREEVIEWER_VIEW_NODE:
	{
	    glPushMatrix();
	    /* translate to top center, draw the current_node using the entire window width */
	    glTranslatef(0.0f , WINDOW_HEIGHT / 2.0f - XGM_NODE_SIZE * 2.0f - TEXT_OFFSET, 0.0f);
	    
	    render_node(current_node_index, WINDOW_WIDTH);
	    
	    glPopMatrix();
	    break;
	}
	
    case XG_TREEVIEWER_VIEW_TREE:
	{
	    XGListLink* iterator;
	    float       root_width;

	    glPushMatrix();
	    /* translate to top center, draw the tree itself */
	    glTranslatef(-WINDOW_WIDTH / 2.0f + XGM_NODE_SIZE * 2.0f + TEXT_OFFSET, WINDOW_HEIGHT / 2.0f - XGM_NODE_SIZE * 2.0f - TEXT_OFFSET, 0.0f);
	    
	    /* calc to root_width */
	    root_width = WINDOW_WIDTH / xgmodel->merge_tree->superroot_children->length;
	    	    
	    for (iterator = xgmodel->merge_tree->superroot_children->first ; iterator ; iterator = iterator->next)
	    {
		/* move right to halfway along width */
		glTranslatef(root_width / 2.0f, 0.0f, 0.0f);
		
		render_node(iterator->item, root_width);
		
		/* move right to end of width */
		glTranslatef(root_width / 2.0f, 0.0f, 0.0f);
	    }
	    glPopMatrix();
	    break;
	}

    default:
	{
	    printf("unknown initial view mode\n");
	    exit(1);
	}
    }

    glFlush();
    glutSwapBuffers();
}



void reshape(int width, int height)
{
  GLdouble size;
  GLdouble aspect;

   /* Use the whole window. */
   glViewport(0, 0, width, height);

   /* We are going to do some 2-D orthographic drawing. */
   glMatrixMode(GL_PROJECTION);
   glLoadIdentity();
   size = (GLdouble)((width >= height) ? width : height) / 2.0;
   if (width <= height) {
      aspect = (GLdouble)height/(GLdouble)width;
      glOrtho(-size, size, -size*aspect, size*aspect, -100000.0, 100000.0);
   }
   else {
      aspect = (GLdouble)width/(GLdouble)height;
      glOrtho(-size*aspect, size*aspect, -size, size, -100000.0, 100000.0);
   }

   /* Make the world and window coordinates coincide so that 1.0 in */
   /* model space equals one pixel in window space.                 */
   glScaled(aspect, aspect, 1.0);

   /* Now determine where to draw things. */
   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
}

void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
    case 27:
	exit(0);
	
    case 'z':
	{
	    CLnormal z_axis;
	    
	    cluSetNormal(&z_axis, 0.0f, 1.0f, 0.0f);
	    
	    view->xg_view_rotate(180.0f, &z_axis);
	    
	    xg_lod_refine(xglod, view, ins);
	    glutPostRedisplay();
	    break;
	}
	
    case 'x':
	xg_lod_refine(xglod, view, ins);
	glutPostRedisplay();
	break;
	
    case 'e': /* move to parent */
	if (nodes[current_node_index].type != XG_NODE_TYPE_ROOT && nodes[current_node_index].type != XG_NODE_TYPE_LEAFROOT)
	{
	    current_node_index = nodes[current_node_index].parent_index;
	    glutPostRedisplay();
	}
	break;

    case 'a': /* move to left sibling */
	if (nodes[current_node_index].span_link_left != (unsigned int)-1)
	{
	    current_node_index = nodes[current_node_index].span_link_left;
	    glutPostRedisplay();
	}
	break;
	
    case 's': /* move to left child */
	if (nodes[current_node_index].type != XG_NODE_TYPE_LEAF && nodes[current_node_index].type != XG_NODE_TYPE_LEAFROOT)
	{
	    current_node_index = nodes[current_node_index].children[0];
	    glutPostRedisplay();
	}
	break;
	
    case 'd': /* move to right child */
	if (nodes[current_node_index].type != XG_NODE_TYPE_LEAF && nodes[current_node_index].type != XG_NODE_TYPE_LEAFROOT)
	{
	    current_node_index = nodes[current_node_index].children[1];
	    glutPostRedisplay();
	}
	break;


    case 'f': /* move to right sibling */
      	if (nodes[current_node_index].span_link_right != (unsigned int)-1)
	{
	    current_node_index = nodes[current_node_index].span_link_right;
	    glutPostRedisplay();
	}
	break;
	
    case '1': /* tree view */
	view_mode = XG_TREEVIEWER_VIEW_TREE;
	glutPostRedisplay();
	break;

    case '2': /* node view */
	view_mode = XG_TREEVIEWER_VIEW_NODE;
	glutPostRedisplay();
	break;
    }
}

void font_init(void* font)
{
  GLuint i;
  
  font_base = glGenLists(256);
  
  for (i = 0; i < 256; i++)
    {
      glNewList(font_base + i, GL_COMPILE);
      glutStrokeCharacter(font, '\0' + i);
      glEndList();
    }
}

int main(int argc, char** argv)
{
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
  glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
  glutInitWindowPosition(0,0);
  glutCreateWindow("xgtreeviewer");
  
  glutDisplayFunc(display);
  glutReshapeFunc(reshape);
  glutKeyboardFunc(keyboard);
  
  xg_params_disable(XG_PARAMS_VERBOSE);
  
  xg_params_handler(argc, argv, "xgtreeviewer", GL_TRUE, GL_FALSE);
  
  init();

  font_init(GLUT_STROKE_MONO_ROMAN);

#if 1
  xg_merge_tree_test(xgmodel->merge_tree);
#endif

  CL_PRINTF("get initial node index\n");
  xg_list_print(xgmodel->merge_tree->superroot_children);
  CL_PRINTF("A\n");
  current_node_index = xgmodel->merge_tree->superroot_children->first->item;
  CL_PRINTF("initial node index = %u\n", current_node_index);

  glutMainLoop();

  return 1;
}
