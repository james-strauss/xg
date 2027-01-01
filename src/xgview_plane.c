/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions for the plane implementation of the XGView
  interface.
*/

#include <xg.h>

static float z;

/*!
  \todo Documentation and comments.
  
  \todo Should use a proper CLUplane rather than just always using an XY
  plane with position specified by z
*/
static unsigned int xg_view_plane_node_visibility(XGLod* lod, unsigned int node_index, XGInstrumentation* ins)
{
    CLnormal       ev;
    GLfloat        ev_len = 0.0f;
    
    GLfloat        c = 0.0f;
    
    CLvertex       plane_origin;
    CLnormal       plane_direction;

    XGNode*        node;

    if (lod->node_visibilities[node_index] != XG_VIS_UNKNOWN)
    {
	ins->num_vis_tests_avoided++;
	return lod->node_visibilities[node_index];
    }
    
    node = &lod->creator->merge_tree->nodes[node_index];
    
    /* setup plane */
    cluSetVertex(&plane_origin, 0.0f, 0.0f, z);
    cluSetNormal(&plane_direction, 0.0f, 0.0f, 1.0f);

    clDefaultNormal(&ev);

    /* get the vector ev (v - e), and its magnitude */
    cluNormalDifference(&ev, &node->normal_cone.origin, &plane_origin);
    ev_len = cluNormalMagnitude(&ev);
    
    /* check if mesh element is in front of viewpoint */
    c = cluNormalDotProduct(&ev, &plane_direction);
    if (c <= 0.0)
    {
	lod->node_visibilities[node_index] = XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME;
	ins->num_invisible_outside_view_volume++;
	return XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME;
    }
    else
    {
	lod->node_visibilities[node_index] = XG_VIS_VISIBLE;
	ins->num_visible++;
	return XG_VIS_VISIBLE;
    }
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_plane_render(void)
{
    glPushMatrix();

    glTranslatef(0.0f, 0.0f, z);

    glDisable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);

    glColor4f(0.0f, 1.0f, 0.0f, 0.15f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDepthMask(GL_FALSE);

    glBegin(GL_QUADS);
    glVertex3f(-1.0f,  1.0f,  0.0f);
    glVertex3f( 1.0f,  1.0f,  0.0f);
    glVertex3f( 1.0f, -1.0f,  0.0f);
    glVertex3f(-1.0f, -1.0f,  0.0f);
    glEnd();

    glDepthMask(GL_TRUE);

    glEnable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glColor4f(0.0f, 1.0f, 0.0f, 0.25f);

    glBegin(GL_QUADS);
    glVertex3f(-1.0f,  1.0f,  0.0f);
    glVertex3f( 1.0f,  1.0f,  0.0f);
    glVertex3f( 1.0f, -1.0f,  0.0f);
    glVertex3f(-1.0f, -1.0f,  0.0f);
    glEnd();

    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    
    glEnable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);    

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glPopMatrix();
}

/*!
  \todo Documentation and comments.

  \todo Incomplete. Figure out the right way to access the generic XGView
  attributes from any of the XGView subtypes. Whether this is an ugly pointer
  to the XGView or whether I re-arrange the XGView type so that this print
  call starts at the parent and then calls a subtype specific
  function. Probably the later. Needs some work.
*/
static void xg_view_plane_print(void)
{
    CL_FUNCENTRY();
    
    /* print generic XGView attributes */
    printf("name = \n");
    
    /* print specific xg_view_plane attributes */
    printf("z = %f\n", z);

    CL_FUNCEXIT();
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_plane_set_position(const CLvertex* position)
{
    z = position->z;
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_plane_set_orientation(const CLnormal* orientation)
{
    
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_plane_translate(const CLnormal* normal)
{
    printf("%s() : normal = ", __FUNCTION__);
    clPrintNormal(normal);
    printf("\n");
    z += normal->k;
    printf("%s() : z = %f\n", __FUNCTION__, z);
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_plane_rotate(float angle, const CLnormal* normal)
{
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_plane_scale(float scale)
{
}

/*!
  \todo Documentation and comments.
*/
XGView* xg_view_plane_setup(XGView* view)
{
    view->type = XG_VIEW_TYPE_PLANE;
    view->instrument = false;

    view->xg_view_node_visibility = xg_view_plane_node_visibility;
    view->xg_view_render = xg_view_plane_render;
    view->xg_view_print = xg_view_plane_print;
    view->xg_view_set_position = xg_view_plane_set_position;
    view->xg_view_set_orientation = xg_view_plane_set_orientation;
    view->xg_view_translate = xg_view_plane_translate;
    view->xg_view_rotate = xg_view_plane_rotate;
    view->xg_view_scale = xg_view_plane_scale;

    return view;
}
