/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions for the silhouette implementation of the XGView
  interface.
*/

#include <xg.h>

static CLUcone view_cone;
static GLfloat view_cone_length;
static GLfloat silhouette_width; /* 1.0 equals 0.5 deg either side of exactly perpendicular */

/*!
  \todo Documentation and comments.

  \note silhouette_width is not used in the current implementation.
*/
static unsigned int xg_view_silhouette_node_visibility(XGLod* lod, unsigned int node_index, XGInstrumentation* ins)
{
    CLnormal viewvector;   /* the vector from the viewpoint to the node */
    float    cos_gamma;    /* cos of the angle between the view vector and the node's normal cone direction */
    float    gamma;        /* angle between the view vector and the node's normal cone direction */
    
    XGNode*  node;	   /* pointer to the node in the merge tree we are examining */
    
    /* if the visibility of this node is already known, just return it */
    if (lod->node_visibilities[node_index] != XG_VIS_UNKNOWN)
    {
	ins->num_vis_tests_avoided++;
	return lod->node_visibilities[node_index];
    }
    else
    {
	/* get a pointer to the node */
	node = &lod->creator->merge_tree->nodes[node_index];
	
	/* check intersection of sphere and view_cone.
	   if the bounding sphere of the node doesn't intersect the view cone,
	   there is no way the node can be visible, so return. */
	/*if (!cluConeIntersectSphere(&view_cone, &node->bounding_sphere))
	  {
	  lod->node_visibilities[node_index] = XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME;
	  ins->num_invisible_outside_view_volume++;
	  return XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME;
	  }*/
	
	/* compute the view vector */
	viewvector.i = node->normal_cone.origin.x - view_cone.origin.x;
	viewvector.j = node->normal_cone.origin.y - view_cone.origin.y;
	viewvector.k = node->normal_cone.origin.z - view_cone.origin.z;
	
	/* normalise the view vector (i.e. make it unit length) */
	cluNormalNormalise(&viewvector);
	
	/* get the angle, gamma, between the view vector and the normal cone direction */
	cos_gamma = cluNormalDotProduct(&viewvector, &node->normal_cone.direction);
	gamma = CL_RAD2DEG(xg_acos(cos_gamma));  /* batch4: NaN-proof (C9 class) */
	
	/* if the angle from the node normal to the view vector is less than the node's
	   normal cone's half angle, the node is visible. */
	if ( (gamma - 90.0f < node->normal_cone.half_angle)
	     && (gamma - 90.0f > - node->normal_cone.half_angle) )
	{
	    lod->node_visibilities[node_index] = XG_VIS_VISIBLE;
	    ins->num_visible++;
	    return XG_VIS_VISIBLE;
	}
	else
	{
	    lod->node_visibilities[node_index] = XG_VIS_INVISIBLE_NOT_SILHOUETTE;
	    ins->num_invisible_not_silhouette++;
	    return XG_VIS_INVISIBLE_NOT_SILHOUETTE;
	}
    }
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_silhouette_render(void)
{
#if 0	/* D9 triage session 22: deliberately dormant 2007 code; git history holds it */
    glPushMatrix();

    glTranslatef(view_cone.origin.x, view_cone.origin.y, view_cone.origin.z);
    
    glutSolidSphere(0.05f, 32, 32);

    glPopMatrix();

#else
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
#endif
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_silhouette_print(void)
{
    printf("XGview{\n");
    printf("- view_cone : ");
    cluPrintCone(&view_cone);
    printf("- view_cone_length : %f\n", view_cone_length);
    printf("}\n");
}

/*!
  \todo Documentation and comments.
*/
void xg_view_silhouette_set_position(const CLvertex* position)
{
    clCopyVertex(&view_cone.origin, position);
}

/*!
  \todo Documentation and comments.
*/
void xg_view_silhouette_set_orientation(const CLnormal* orientation)
{
    clCopyNormal(&view_cone.direction, orientation);
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_silhouette_translate(const CLnormal* normal)
{
    cluVertexAdd(&view_cone.origin, normal);
}

/*!
  \todo Documentation and comments.
*/
static void xg_view_silhouette_rotate(float angle, const CLnormal* normal)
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
static void xg_view_silhouette_scale(float scale)
{
    view_cone.half_angle = scale;
}

/*!
  \brief Setup an existing XGView struct to be a silhouette view.
*/
XGView* xg_view_silhouette_setup(XGView* view)
{
    /* setup the local view cone */
    cluSetNormal(&view_cone.direction, 0.0f, 0.0f, -1.0f);
    cluSetVertex(&view_cone.origin, 0.0f, 0.0f, 1.0f);
    view_cone.half_angle = 45.0f;
    view_cone_length = 0.5f;
    silhouette_width = 1.0f;

    view->type = XG_VIEW_TYPE_SILHOUETTE;
    view->instrument = false;
    
    view->xg_view_node_visibility = xg_view_silhouette_node_visibility;
    view->xg_view_render = xg_view_silhouette_render;
    view->xg_view_print = xg_view_silhouette_print;
    view->xg_view_set_position = xg_view_silhouette_set_position;
    view->xg_view_set_orientation = xg_view_silhouette_set_orientation;
    view->xg_view_translate = xg_view_silhouette_translate;
    view->xg_view_rotate = xg_view_silhouette_rotate;
    view->xg_view_scale = xg_view_silhouette_scale;
    
    return view;
}
