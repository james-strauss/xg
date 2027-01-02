/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions common to all implementations of the XGView struct.
*/

#include <xg.h>

/* the static methods are placeholders that if called , alert the user of their mistake */

static unsigned int xg_view_node_visibility(XGLod* lod, unsigned int node_index, XGInstrumentation* ins)
{
    CL_ERROR("XGView->%s() function pointer has not yet been set\n", __FUNCTION__);
    /* Batch 5 (session 21): unset-view dispatch used to kill the host
     * mid-frame; report the setup bug and return UNKNOWN so refine
     * re-tests rather than dying (void placeholders below just return). */
    return XG_VIS_UNKNOWN;
}

static void xg_view_render(void)
{
    CL_ERROR("XGView->%s() function pointer has not yet been set\n", __FUNCTION__);
    return;   /* Batch 5: report the setup bug, do not abort the host */
}

static void xg_view_print(void)
{
    CL_ERROR("XGView->%s() function pointer has not yet been set\n", __FUNCTION__);
    return;   /* Batch 5: report the setup bug, do not abort the host */
}

static void xg_view_set_position(const CLvertex* position)
{
    CL_ERROR("XGView->%s() function pointer has not yet been set\n", __FUNCTION__);
    return;   /* Batch 5: report the setup bug, do not abort the host */
}

static void xg_view_set_orientation(const CLnormal* orientation)
{
    CL_ERROR("XGView->%s() function pointer has not yet been set\n", __FUNCTION__);
    return;   /* Batch 5: report the setup bug, do not abort the host */
}

static void xg_view_translate(const CLnormal* normal)
{
    CL_ERROR("XGView->%s() function pointer has not yet been set\n", __FUNCTION__);
    return;   /* Batch 5: report the setup bug, do not abort the host */
}

static void xg_view_rotate(float angle, const CLnormal* normal)
{
    CL_ERROR("XGView->%s() function pointer has not yet been set\n", __FUNCTION__);
    return;   /* Batch 5: report the setup bug, do not abort the host */
}

static void xg_view_scale(float factor)
{
    CL_ERROR("XGView->%s() function pointer has not yet been set\n", __FUNCTION__);
    return;   /* Batch 5: report the setup bug, do not abort the host */
}

/*!
  \brief Mallocs space for a new XGView struct

  \return A pointer to the new space
*/
XGView* xg_view_new(void)
{
    return (XGView*) CL_MALLOC(sizeof(XGView));
}

/*!
  \brief Frees the space used by a XGView struct

  \param view A pointer to the view to delete
*/
void xg_view_delete(XGView* view)
{
    free(view);
}

/*!
  \brief Sets the contents of a XGView struct to sensible default values.

  \param view A pointer to the XGView struct to set to default.

  \return A pointer to the same struct.
*/
XGView* xg_view_default(XGView* view)
{
    if (!view)
    {
	return NULL;
    }
    
    view->type = XG_VIEW_TYPE_NONE;
    view->xg_view_node_visibility = xg_view_node_visibility;
    view->xg_view_render = xg_view_render;
    view->xg_view_print = xg_view_print;
    view->xg_view_set_position = xg_view_set_position;
    view->xg_view_set_orientation = xg_view_set_orientation;
    view->xg_view_translate = xg_view_translate;
    view->xg_view_rotate = xg_view_rotate;
    view->xg_view_scale = xg_view_scale;
    
    return view;
}

