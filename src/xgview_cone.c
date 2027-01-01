/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions for the cone implementation of the XGView interface.
*/

#include <xg.h>

static CLUcone view_cone;
static GLfloat view_cone_length;

/*!
  \todo Documentation and comments.
*/
static unsigned int xg_view_cone_node_visibility(XGLod* lod, unsigned int node_index, XGInstrumentation* ins)
{
    XGNode*        node;

    /* if the visibility of this node is already known, just return it */
    if (lod->node_visibilities[node_index] != XG_VIS_UNKNOWN)
    {
	ins->num_vis_tests_avoided++;
	return lod->node_visibilities[node_index];
    }
    else
    {
	node = &lod->creator->merge_tree->nodes[node_index];
	
	if (cluConeIntersectSphere(&view_cone, &node->vertex_bound))
	{
	    lod->node_visibilities[node_index] = XG_VIS_VISIBLE;
	    ins->num_visible++;
	    return XG_VIS_VISIBLE;
	}
	else
	{
	    lod->node_visibilities[node_index] = XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME;
	    ins->num_invisible_outside_view_volume++;
	    return XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME;  
	}
    }
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_cone_render(void)
{
    glPushMatrix();
    
    /* translate to the view_cone.origin */
    glTranslatef(view_cone.origin.x, view_cone.origin.y, view_cone.origin.z);
    
    /* rotate to top of cone */
    glRotatef(CL_RAD2DEG(-xg_acos(view_cone.direction.k)), view_cone.direction.j, -view_cone.direction.i, 0.0f);
    
    /* align the cone correctly */
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    
    /* move the cone slightly */
    glTranslatef(0.0f, 0.0f, -view_cone_length);
    
    /* render the view cone */
    glEnable(GL_COLOR_MATERIAL);
    glColor4f(0.0f, 1.0f, 0.0f, 0.15f);
    glDepthMask(GL_FALSE);	
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    glutSolidCone(view_cone_length * tan(CL_DEG2RAD(view_cone.half_angle)), view_cone_length, 32, 4);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    
    /* render the view cone wireframe */
    glEnable(GL_LINE_SMOOTH);
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glColor4f(0.0f, 1.0f, 0.0f, 0.25f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glutSolidCone(view_cone_length * tan(CL_DEG2RAD(view_cone.half_angle)), view_cone_length, 32, 4);

    glDisable(GL_BLEND);
    
    glDisable(GL_LINE_SMOOTH);
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    
    glDisable(GL_COLOR_MATERIAL);
    
    glEnable(GL_LIGHTING);
    
    glPopMatrix();
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_cone_print(void)
{
    printf("XGView{\n");
    printf("- view_cone : ");
    cluPrintCone(&view_cone);
    printf("- view_cone_length : %f\n", view_cone_length);
    printf("}\n");
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_cone_set_position(const CLvertex* position)
{
    clCopyVertex(&view_cone.origin, position);
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_cone_set_orientation(const CLnormal* orientation)
{
    clCopyNormal(&view_cone.direction, orientation);
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_cone_translate(const CLnormal* normal)
{
    cluVertexAdd(&view_cone.origin, normal);
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_cone_rotate(float angle, const CLnormal* normal)
{
    CLmatrix      transform;
    CLUquaternion quat;
    
    /* build quat */
    cluDefaultQuaternion(&quat);
    cluSetQuaternionAxisAngle(&quat, normal, angle);

    /* use quat to build transform */
    cluSetMatrixOrientation(&transform, &quat);

    /* transform view_cone direction */
    cluNormalTransform(&view_cone.direction, &transform);
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_cone_scale(float scale)
{
    view_cone.half_angle = scale;
}

/*!
  \todo Documentation and comments.
*/
XGView* xg_view_cone_setup(XGView* view)
{
    /* setup the local view cone */
    cluSetNormal(&view_cone.direction, -1.0f, 0.0f, 0.0f);
    cluSetVertex(&view_cone.origin, 1.0f, 0.0f, 0.0f);
    view_cone.half_angle = 45.0f;
    view_cone_length = 0.5f;

    view->type = XG_VIEW_TYPE_CONE;
    view->instrument = false;

    view->xg_view_node_visibility = xg_view_cone_node_visibility;
    view->xg_view_render = xg_view_cone_render;
    view->xg_view_print = xg_view_cone_print;
    view->xg_view_set_position = xg_view_cone_set_position;
    view->xg_view_set_orientation = xg_view_cone_set_orientation;
    view->xg_view_translate = xg_view_cone_translate;
    view->xg_view_rotate = xg_view_cone_rotate;
    view->xg_view_scale = xg_view_cone_scale;

    return view;
}
