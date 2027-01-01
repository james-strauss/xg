/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions for the screen-space projection implementation
  of the XGView interface.
*/

/*!
  \todo Documentation and comments.
*/

#include <xg.h>

static float    threshold = 0.2;
static CLvertex view_point;

static unsigned int node_visibility(XGLod* lod, unsigned int node_index, XGInstrumentation* ins)
{
    /* if the visibility is already known, then return it */
    if (lod->node_visibilities[node_index] != XG_VIS_UNKNOWN)
    {
	ins->num_vis_tests_avoided++;
	return lod->node_visibilities[node_index];
    }
    
    /* if the radius is below the threshold, then invisible, else visible */
    if (lod->creator->merge_tree->nodes[node_index].vertex_bound.radius < threshold)
    {
	lod->node_visibilities[node_index] = XG_VIS_INVISIBLE_INSUFFICIENT_SCREENSPACE;
	ins->num_invisible_insufficient_screenspace++;
	return XG_VIS_INVISIBLE_INSUFFICIENT_SCREENSPACE;
    }
    else
    {
	lod->node_visibilities[node_index] = XG_VIS_VISIBLE;
	ins->num_visible++;
	return XG_VIS_VISIBLE;
    }
}

static void render(void)
{
    glPushMatrix();

    glTranslatef(view_point.x, view_point.y, view_point.z);

    glDisable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);

    glColor4f(0.0f, 1.0f, 0.0f, 1.0f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glutSolidSphere(0.01f, 32, 32);

    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    
    glEnable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);    

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glPopMatrix();
}

static void print(void)
{
    printf("view_point = ");
    clPrintVertex(&view_point);
    printf("\n");
    printf("projections threshold is %f\n", threshold);
}

static void translate(const CLnormal* normal)
{
    cluVertexAdd(&view_point, normal);
}

/*! \todo Incomplete */
static void rotate(float angle, const CLnormal* normal)
{
    CLmatrix      transform;
    CLUquaternion quat;
    
    /* build quat */
    cluDefaultQuaternion(&quat);
    cluSetQuaternionAxisAngle(&quat, normal, angle);
    
    /* use quat to build transform */
    cluSetMatrixOrientation(&transform, &quat);
    
    /* transform view_cone direction */
    cluVertexTransform(&view_point, &transform);
}

static void scale(float scale)
{
    threshold = scale / 10.0f;
    printf("%s() : threshold is %f\n", __FUNCTION__, threshold);
}

XGView* xg_view_projection_setup(XGView* view)
{
    cluSetVertex(&view_point, 0.0f, 0.0f, 1.0f);

    view->type = XG_VIEW_TYPE_PROJECTION;
    view->instrument = false;

    view->xg_view_node_visibility = node_visibility;
    view->xg_view_render = render;
    view->xg_view_print = print;
    view->xg_view_translate = translate;
    view->xg_view_rotate = rotate;
    view->xg_view_scale = scale;

    return view;
}
