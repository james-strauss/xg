/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions for the cone implementation of the XGView
  interface.
*/

#include <xg.h>

const int SPHERE_SLICES = 32;
const int SPHERE_STACKS = 32;

static CLUsphere sphere;

/*!
  \todo Documentation and comments.
*/
static unsigned int xg_view_sphere_node_visibility(XGLod* lod, unsigned int node_index, XGInstrumentation* ins)
{
    CLnormal       distance;
    float          magnitude;
    XGNode*        node;

    node = &lod->creator->merge_tree->nodes[node_index];

    /* setup plane */
    clDefaultNormal(&distance);
    
    cluNormalDifference(&distance, &sphere.origin, &node->vertex_bound.origin);
    magnitude = cluNormalMagnitude(&distance);

    if (magnitude > (sphere.radius + node->vertex_bound.radius))
    {
	ins->num_invisible_outside_view_volume++;
	return XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME;
    }
    else
    {
	ins->num_visible++;
	return XG_VIS_VISIBLE;
    }
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_sphere_render(void)
{
    glPushMatrix();

    glTranslatef(sphere.origin.x, sphere.origin.y, sphere.origin.z);

    glDisable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);

    glColor4f(0.0f, 1.0f, 0.0f, 0.15f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDepthMask(GL_FALSE);

    glutSolidSphere(sphere.radius, SPHERE_SLICES, SPHERE_STACKS);

    glDepthMask(GL_TRUE);

    glEnable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glColor4f(0.0f, 1.0f, 0.0f, 0.25f);

    glutSolidSphere(sphere.radius, SPHERE_SLICES, SPHERE_STACKS);

    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    
    glEnable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);    

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glPopMatrix();
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_sphere_print(void)
{
    cluPrintSphere(&sphere);
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_sphere_set_position(const CLvertex* position)
{
    clCopyVertex(&sphere.origin, position);
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_sphere_set_orientation(const CLnormal* orientation)
{

}

/*!
  \todo Documentation and comments.
*/
static void xg_view_sphere_translate(const CLnormal* normal)
{
    printf("%s() : normal = ", __FUNCTION__);
    clPrintNormal(normal);
    printf("\n");

    cluVertexAdd(&sphere.origin, normal);

    printf("%s() : sphere.origin = ", __FUNCTION__);
    clPrintVertex(&sphere.origin);
    printf("\n");
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_sphere_rotate(float angle, const CLnormal* normal)
{
    /* rotating the sphere is useless */
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_sphere_scale(float scale)
{
    sphere.radius *= scale;
}

/*!
  \todo Documentation and comments.
*/
XGView* xg_view_sphere_setup(XGView* view)
{
    sphere.radius = 0.25;
    cluSetVertex(&sphere.origin, 0.0f, 0.0f, 0.0f);

    view->type = XG_VIEW_TYPE_SPHERE;
    view->instrument = false;

    view->xg_view_node_visibility = xg_view_sphere_node_visibility;
    view->xg_view_render = xg_view_sphere_render;
    view->xg_view_print = xg_view_sphere_print;
    view->xg_view_set_position = xg_view_sphere_set_position;
    view->xg_view_set_orientation = xg_view_sphere_set_orientation;
    view->xg_view_translate = xg_view_sphere_translate;
    view->xg_view_rotate = xg_view_sphere_rotate;
    view->xg_view_scale = xg_view_sphere_scale;

    return view;
}
