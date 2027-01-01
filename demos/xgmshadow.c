/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose :
*/

#include <xg.h>

const GLdouble    LIGHT_SIZE = 1.0;
const GLint       LIGHT_SLICES = 16;
const GLint       LIGHT_STACKS = 1;

const GLdouble    CONE_SIZE = 8.0;
const GLint       CONE_SLICES = 16;
const GLint       CONE_STACKS = 1;

const GLint       SPHERE_SLICES = 32;
const GLint       SPHERE_STACKS = 32;
const GLfloat     NORMAL_LENGTH = 0.05;

CLlight*          light;
CLmaterial*       material;
CLcontext*        context;

CLmodel*          occluder_model;
CLmodel*          receiver_model;

XGModel*          occluder_xgmodel;
XGLod*            occluder_xglod;
XGModel*          receiver_xgmodel;
XGLod*            receiver_xglod;

FILE*             in_file = NULL;

CLvertex          occluder_offset;

bool              draw_node_volumes = false;
unsigned int      num_node_volumes;    /* the shadow volume for each node in the blocker */
XGShadowVolume**  node_volumes;

bool              draw_triangle_bounds = false;
unsigned int      num_triangle_bounds; /* the in, out, span status of each triangle bound in the reciever */
unsigned int*     triangle_bounds;

unsigned int      occluder_index;
unsigned int      receiver_index;

/* for regular refinement (what is regular?)*/
XGInstrumentation* ins;

/* for silhouette refinement of occluder */
XGInstrumentation* silhouette_ins;
XGView*            silhouette_view;

/*!
  \todo Not sure where this function should be, do we need to
  xgrender.c/xgdraw.c source file?
*/
static void xg_shadow_volume_draw(XGShadowVolume* sv)
{
#if 0
    /* draw yellow light cone */
    glColor4f(1.0f, 1.0f, 0.0f, 0.25f);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    clut_render_cone(light_cone, LIGHT_SIZE, LIGHT_SLICES, LIGHT_STACKS);
    glDisable(GL_BLEND);
    glEnable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glColor4f(1.0f, 1.0f, 0.0f, 0.25f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    clut_render_cone(light_cone, LIGHT_SIZE, LIGHT_SLICES, LIGHT_STACKS);
    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    glDepthMask(GL_TRUE);    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
#endif

#if 1
    /* draw yellow shadow cone */
    glColor4f(1.0f, 1.0f, 0.0f, 0.25f);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    clut_render_cone(&sv->cone, CONE_SIZE, CONE_SLICES, CONE_STACKS);
    glDisable(GL_BLEND);
    glEnable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glColor4f(1.0f, 1.0f, 0.0f, 0.25f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    clut_render_cone(&sv->cone, CONE_SIZE, CONE_SLICES, CONE_STACKS);
    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    glDepthMask(GL_TRUE);    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
#endif

#if 0
    /* draw the plane */
    glPushMatrix();
    glTranslatef(sv->cone.origin.x,
		 sv->cone.origin.y,
		 sv->cone.origin.z);
    
    glRotatef(CL_RAD2DEG(-acos(sv->plane.c)),
	      sv->plane.b,
	      -sv->plane.a,
	      0.0f);
    
    glTranslatef(0.0f, 0.0f, sv->plane.d);
    
    glColor4f(0.0f, 1.0f, 1.0f, 1.0f);

    /* plane normal */
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 1.0f);
    glEnd();

    /* plane itself */
    glColor4f(0.0f, 1.0f, 1.0f, 0.25f);
    glDepthMask(GL_FALSE);	
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBegin(GL_QUADS);
    glVertex3f(-1.0f, 1.0f, 0.0f);
    glVertex3f(1.0f, 1.0f, 0.0f);
    glVertex3f(1.0f, -1.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, 0.0f);
    glEnd();

    glDisable(GL_BLEND);
    glEnable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glColor4f(0.0f, 1.0f, 1.0f, 0.25f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBegin(GL_QUADS);
    glVertex3f(-1.0f, 1.0f, 0.0f);
    glVertex3f(1.0f, 1.0f, 0.0f);
    glVertex3f(1.0f, -1.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, 0.0f);
    glEnd();

    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    glDepthMask(GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glPopMatrix();
#endif
}

static void draw_shadow_volumes()
{
    unsigned int i;

    CL_FUNCENTRY();

    /* debug */
    printf("num_node_volumes = %u\n", num_node_volumes);
    /* end debug */

    for (i = 0 ; i < num_node_volumes ; i++)
    {
	/* if this node_volume is NULL, skip it */
	if (node_volumes[i] == NULL)
	{
	    /* printf("NULL shadow volume at %u\n", i); */
	    continue;
	}
	
	/* otherwise, draw the node volume */
	if (i % 500 == 0)
	{
	    xg_shadow_volume_draw(node_volumes[i]);
	}
    }

    CL_FUNCEXIT();
}

/*!
  \todo This automatically colours the mesh from the receiver_xglod, even
  though that is not necessary obvious from the name of the function.
*/
static void colour_node(XGNode* node, CLcolour* colour)
{
    if (xg_node_is_leaf(node))
    {
        clCopyColour(&receiver_xglod->topology->mesh->colours[node->vertex_index], colour);
    }
}

/*!
  \brief Colour the given node as though it were in the shadow umbra.

  \param node The node to colour.
*/
static void shadow_node_umbra(XGNode* node)
{
    CLcolour c;

    cluSetColour(&c, 0.0f, 0.0f, 0.0f, 1.0f);
    colour_node(node, &c);
}

#if 0
/*!
  \brief Colour the given node as though it were in the shadow penumbra.

  \param node The node to colour.
*/
static void shadow_node_penumbra(XGNode* node)
{
    CLcolour c;

    cluSetColour(&c, 0.5f, 0.5f, 0.5f, 1.0f);
    colour_node(node, &c);
}
#endif

/*!
  \brief Colour the given node as though it were fully lit.

  \param node The node to colour.
*/
static void light_node(XGNode* node)
{
    CLcolour c;
    
    cluSetColour(&c, 1.0f, 1.0f, 1.0f, 1.0f);
    colour_node(node, &c);
}

/*
  XGView->xg_view_node_visibility
*/
static unsigned int shadow_visibility(XGLod* lod, unsigned int node_index, XGInstrumentation* ins)
{
    int shadow_result;
    XGNode* receiver_node;

    receiver_node = &lod->creator->merge_tree->nodes[node_index];

    /* check if the visibility is already visible, we can save some work */
    if (lod->node_visibilities[node_index] == XG_VIS_VISIBLE)
    {
	ins->num_vis_tests_avoided++;
	return lod->node_visibilities[node_index];
    }

    /* otherwise, do the shadowing test */
    shadow_result = xg_shadow_volume_intersect_sphere(node_volumes[occluder_index],
						      &receiver_node->triangle_bound);
    
#if 0
    /* debug */
    CL_ERROR("triangle_bounds[%u] already set to %u, but we are resetting to %u\n",
	     node_index,
	     triangle_bounds[node_index],
	     shadow_result);
    /* end debug */
#endif

    /* keep the result of the shadowind test in the global array, for debugging */
    triangle_bounds[node_index] = CL_MAX(triangle_bounds[node_index], shadow_result);
    
    /*
      store the result in the node_visibilities array
      update the XGInstrumentation variable
      translate the result into an XG_VIS_*
    */
    switch(shadow_result)
    {
    case XG_SHADOW_IN:
	lod->node_visibilities[node_index] = CL_MAX(XG_VIS_VISIBLE,
						    lod->node_visibilities[node_index]);
	ins->num_visible++;
	return XG_VIS_VISIBLE;
	
    case XG_SHADOW_SPAN:
	lod->node_visibilities[node_index] = CL_MAX(XG_VIS_VISIBLE_PARTIAL,
						    lod->node_visibilities[node_index]);
	ins->num_visible_partial++;
	return XG_VIS_VISIBLE_PARTIAL;
		
    case XG_SHADOW_OUT:
	lod->node_visibilities[node_index] = CL_MAX(XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME,
						    lod->node_visibilities[node_index]);
	ins->num_invisible_outside_view_volume++;
	return XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME;
	
    default:
	CL_ERROR("unknown result of cone_shadow_sphere()\n");
	exit(1);
    }
}

static void receiver_hierarchy(XGLod* receiver_xglod, unsigned int node_index, XGInstrumentation* ins)
{
    switch(shadow_visibility(receiver_xglod, node_index, ins))
    {
    case XG_VIS_VISIBLE:
    case XG_VIS_VISIBLE_PARTIAL:
	{
	    /* recurse over children */
	    receiver_hierarchy(receiver_xglod, receiver_xgmodel->merge_tree->nodes[node_index].children[0], ins);
	    receiver_hierarchy(receiver_xglod, receiver_xgmodel->merge_tree->nodes[node_index].children[1], ins);
	    break;
	}
	
    default:
	break;
    }
}

static void update_node_visibilities()
{
    unsigned int superroot_index;

    superroot_index = receiver_xgmodel->merge_tree->superroot - receiver_xgmodel->merge_tree->nodes;
    
    receiver_hierarchy(receiver_xglod, superroot_index, ins);
}

static void shadow_active_nodes(XGLod* lod)
{
    XGListLink*  iterator;
    unsigned int active_node_index;
    XGNode* active_node;

    for (iterator = lod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	active_node_index = iterator->item;
	active_node = &lod->creator->merge_tree->nodes[active_node_index];

	switch (lod->node_visibilities[active_node_index])
	{
	case XG_VIS_UNKNOWN:
	    continue;

	case XG_VIS_VISIBLE:
	case XG_VIS_VISIBLE_PARTIAL:
	    shadow_node_umbra(active_node);
	    break;
	    
 	case XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME:
	    light_node(active_node);
	    break;

	default:
	    CL_ERROR("unknown node_visibility (%u) %s\n",
		     lod->node_visibilities[active_node_index],
		     xg_define_translate(lod->node_visibilities[active_node_index]));
	    exit(1);
	}
    }
}

static void update_display(void)
{
    XGNode*      nodes;
    unsigned int i;

    CL_FUNCENTRY();

    /* zero the XGInstrumentation, ready for a xg_lod_refine() call */
    xg_instrumentation_default(ins);

    /* initialise the node visibilities */
    for (i = 0 ; i < receiver_xglod->size_node_visibilities ; i++)
    {
	receiver_xglod->node_visibilities[i] = XG_VIS_UNKNOWN;
    }

#if 0
    /* print visibilities */
    xg_lod_print_node_visibilities_summary(receiver_xglod);
#endif   

    /* setup */
    nodes = occluder_xgmodel->merge_tree->nodes;
    
    /* loop over all occluder nodes updating receiver node visibilities */
    for (occluder_index = 0 ; occluder_index < occluder_xgmodel->merge_tree->num_nodes ; occluder_index++)
    {
	if (xg_node_is_leaf(&nodes[occluder_index]))
	{
	    /* create a volume for this node */
	    node_volumes[occluder_index] = xg_shadow_volume_default(xg_shadow_volume_new());
	    
	    /* generate a shadow volume for this arrangement */
	    /* printf("set volume for node %u\n", occluder_index); */
	    xg_shadow_volume_set(node_volumes[occluder_index],
				 light,
				 &occluder_offset,
				 &nodes[occluder_index].triangle_bound);
	    
	    /* update node visibilities for this arrangement */
	    update_node_visibilities();
	    
	    /* print visibilities */
	    /* xg_lod_print_node_visibilities_summary(receiver_xglod); */
	}
    }
    
    /*!
      \todo we need to make sure xg_lod_refine() doesnt initialise the
      receiver_xglod node visibilities, otherwise we lose all the good work
      above
    */

    /* refine receiver xglod from this new viewpoint */
    /* xg_lod_refine(receiver_xglod, shadow_view, ins); */

    /* shadow appropriate nodes given the receiver_xglod */
    shadow_active_nodes(receiver_xglod);

    /* print some details */
    /* xg_shadow_volume_print(&sv); */
    /* xg_instrumentation_print(ins); */
    /* xg_lod_print_summary(receiver_xglod); */
	    
    CL_FUNCEXIT();
}

bool init(void)
{
    unsigned int i;

    /* setup the lights */
    CL_PRINTF("setup lights\n");
    light = cluSetLightSubtle(clDefaultLight(clNewLight()));
    light->position[0] = 0.0f;
    light->position[1] = 5.0f;
    light->position[2] = 0.0f;

    /* read occluder xgmodel */
    CL_PRINTF("read occluder_xgmodel\n");
    occluder_xgmodel = xg_model_default(xg_model_new());
    in_file = fopen(xg_params_input_filename(), "r");
    
    if (in_file)
    {
	xg_model_read(occluder_xgmodel, in_file);
        fclose(in_file);
    }
    else
    {
	CL_ERROR("Cant open file %s\n", xg_params_input_filename());
	exit(1);
    }

#if 0
    /* test occluder xgmodel */
    CL_PRINTF("test occluder_xgmodel\n");
    if (!xg_model_test(occluder_xgmodel))
    {
	CL_ERROR("occluder xgmodel test fail\n");
	exit(1);
    }
#endif    

    /* read receiver xgmodel */
    CL_PRINTF("read receiver_xgmodel\n");
    receiver_xgmodel = xg_model_default(xg_model_new());
    in_file = fopen(xg_params_output_filename(), "r");
    
    if (in_file)
    {
	xg_model_read(receiver_xgmodel, in_file);
        fclose(in_file);
    }
    else
    {
	CL_ERROR("Cant open file %s\n", xg_params_output_filename());
	exit(1);
    }

#if 0
    /* test receiver xgmodel */
    CL_PRINTF("test receiver_xgmodel\n");
    if (!xg_model_test(receiver_xgmodel))
    {
	CL_ERROR("receiver xgmodel test fail\n");
	exit(1);
    }
#endif

    /* get occluder highest xglod */
    CL_PRINTF("get occluder_xglod\n");
    occluder_xglod = xg_model_get_highest_LOD(occluder_xgmodel);
    
#if 1
    /* refine the occluder highest LOD to get the occluder silhouette LOD */
    {
	CLvertex           light_position;
	CLnormal           light_direction;

	CL_PRINTF("create silhouette XGview\n");
	silhouette_view = xg_view_silhouette_setup(xg_view_default(xg_view_new()));
	
	CL_PRINTF("setup silhouette XGview\n");
	/* setup position */
	light_position.x = light->position[0];
	light_position.y = light->position[1];
	light_position.z = light->position[2];
	xg_view_silhouette_set_position(&light_position);

	/* setup direction */
	light_direction.i = 0.0f;
	light_direction.j = -1.0f;
	light_direction.k = 0.0f;
	xg_view_silhouette_set_orientation(&light_direction);
	
	CL_PRINTF("create instrumentation\n");
	silhouette_ins = xg_instrumentation_default(xg_instrumentation_new());

	CL_PRINTF("before refine\n");
	xg_lod_print_summary(occluder_xglod);
	
	CL_PRINTF("get occluder_xglod\n");
	xg_lod_refine(occluder_xglod, silhouette_view, silhouette_ins);

	CL_PRINTF("after refine\n");
	xg_lod_print_summary(occluder_xglod);
    }
#endif    

#if 0
    /* test occluder xglod */
    if (!xg_lod_test(occluder_xglod))
    {
	CL_ERROR("occluder xglod test fail\n");
	exit(1);
    }
#endif

    /* get receiver highest xglod */
    CL_PRINTF("get receiver_xglod\n");
    receiver_xglod = xg_model_get_highest_LOD(receiver_xgmodel);
    receiver_xglod->update_topology = false;

#if 0
    /* test receiver xglod */
    if (!xg_lod_test(receiver_xglod))
    {
	CL_ERROR("receiver xglod test fail\n");
	exit(1);
    }
#endif

    /*
      set reciever_xglod->reset_visibility to false:
      we will update the visibilities manually
    */
    receiver_xglod->reset_visibility = false;
    
    /* make a clean context and add the light and default material */
    CL_PRINTF("make context\n");
    context = clDefaultContext(clNewContext());
    clContextAddLight(context, light);

    /* add colours array to receiver mesh */
    receiver_xglod->topology->mesh->colours = (CLcolour*) CL_MALLOC(receiver_xglod->topology->mesh->num_vertices * sizeof(CLcolour));
    
    /* initialise the receiver mesh colours to red */
    for (i = 0; i < receiver_xglod->topology->mesh->num_vertices; i++)
    {
	cluSetColour(receiver_xglod->topology->mesh->colours + i, 1.0f, 0.0f, 0.0f, 1.0f);
    }	
    glEnable(GL_COLOR_MATERIAL);
    
    /* add xgm meshes to clean models */
    CL_PRINTF("add occluder mesh to occluder model\n");
    occluder_model = clDefaultModel(clNewModel());
    clModelAddMesh(occluder_model, occluder_xglod->topology->mesh);

    CL_PRINTF("add occluder mesh to occluder model\n");
    receiver_model = clDefaultModel(clNewModel());
    clModelAddMesh(receiver_model, receiver_xglod->topology->mesh);
    
    /* add clean models to clean context */
    CL_PRINTF("add models to context\n");
    clContextAddModel(context, occluder_model);
    clContextAddModel(context, receiver_model);

    /* gl setup */
    clDisable(CL_MESH_DISPLAY_LIST);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_LIGHTING);
    glEnable(light->id);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    /* bring the occluder up and away from the receiver */
    cluSetVertex(&occluder_offset, 0.0f, 2.5f, 0.0f);

    /* zoom out from the scene */
    clut_set_zoom(15.0f);
    printf("zoom = %f\n", clut_get_zoom());

    /* init instrumentation */
    ins = xg_instrumentation_default(xg_instrumentation_new());

    /* init node_volumes */
    CL_PRINTF("init node_volumes\n");
    num_node_volumes = occluder_xgmodel->merge_tree->num_nodes;
    node_volumes = (XGShadowVolume**) calloc (num_node_volumes, sizeof(XGShadowVolume*));
    
#if 0
    /* clear the node_volumes */
    for (i = 0 ; i < num_node_volumes ; i++)
    {
	if (node_volumes[i])
	{
	    printf("free'd node volume %u\n", i);
	    free(node_volumes[i]);
	    node_volumes[i] = 0;
	}
    }
#endif    

    /* init the triangle_bounds status array */
    CL_PRINTF("init triangle bound status array\n");
    num_triangle_bounds = receiver_xgmodel->merge_tree->num_nodes;
    triangle_bounds = (unsigned int*) calloc (num_triangle_bounds, sizeof(unsigned int));
    
    for (i = 0 ; i < num_triangle_bounds ; i++)
    {
	triangle_bounds[i] = XG_SHADOW_UNKNOWN;
    }
    
    /* set the correct view angle */
    clut_motion_set(0.4, -0.75, 0);

    /* update the shadows */
    update_display();

    return true;
}

void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    clLoadLight(light);
    
    glPushMatrix();
    
    clut_motion_translate();
    clut_motion_rotate();

    glPushMatrix();

    /* move to occluder's offset position */
    glTranslatef(occluder_offset.x, occluder_offset.y, occluder_offset.z);

    /* render the occluder lod */
    glColor4f (1.0, 1.0, 1.0, 1.0f);
    glDisable(GL_LIGHTING);
    glEnable(GL_POLYGON_OFFSET_FILL);
    clRenderModel(occluder_model);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glEnable(GL_LIGHTING);

    /* render the occluder wireframe */
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glColor4f (0.0, 0.0, 0.0, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    clRenderModel(occluder_model);
    glDisable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glPopMatrix();

    /* render the receiver lod */
    glDisable(GL_LIGHTING);
    glEnable(GL_POLYGON_OFFSET_FILL);
    clRenderModel(receiver_model);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glEnable(GL_LIGHTING);

#if 0
    /* render the receiver wireframe */
    clDisable(CL_COLOURS);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glColor4f (0.0, 0.0, 0.0, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    clRenderModel(receiver_model);
    glDisable(GL_LINE_SMOOTH);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    clEnable(CL_COLOURS);
#endif

    /* render triangle_bounds */
    if (draw_triangle_bounds)
    {
	unsigned int i;
	
	unsigned int unknown_count = 0;
	unsigned int out_count = 0;
	unsigned int span_count = 0;
	unsigned int in_count = 0;
	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_LINE_SMOOTH);
	glColor4f(1.0f, 0.0f, 0.0f, 0.5f);
	for (i = 0 ; i < receiver_xgmodel->merge_tree->num_nodes ; i++)
	{
	    /*
	      render each triangle bound a different color depending on
	      whether it is in, out or span

	      - UNKNOWN are not drawn
	      - OUT are drawn red
	      - SPAN are drawn blue
	      - IN are drawn green
	    */
	    if (triangle_bounds[i] == XG_SHADOW_UNKNOWN)
	    {
		unknown_count++;
		continue;
	    }
	    
	    switch (triangle_bounds[i])
	    {
	    case XG_SHADOW_OUT:
		out_count++;
		glColor4f(1.0f, 0.0f, 0.0f, 1.0f);
		break;
		
	    case XG_SHADOW_SPAN:
		span_count++;
		glColor4f(0.0f, 1.0f, 1.0f, 1.0f);
		break;

	    case XG_SHADOW_IN:
		in_count++;
		glColor4f(0.0f, 1.0f, 0.0f, 1.0f);
		break;
		
	    default:
		CL_ERROR("unknown value at triangle_bounds[%u] (%u)\n", i, triangle_bounds[i]);
	    }
	    
	    if (xg_node_is_leaf(&receiver_xgmodel->merge_tree->nodes[i]))
	    {
		clut_render_sphere(&receiver_xgmodel->merge_tree->nodes[i].triangle_bound, 4, 4);
	    }
	}
	glDisable(GL_LINE_SMOOTH);
	glDisable(GL_BLEND);

	printf("%u unknown, %u out, %u span, %u in\n", unknown_count, out_count, span_count, in_count);
    }

    /* render axis */
    glDisable(GL_LIGHTING);
    clut_render_axis(5.0f);
    glEnable(GL_LIGHTING);
    
    /* render the light yellow */
    glPointSize(8.0f);
    glDisable(GL_LIGHTING);
    glBegin(GL_POINTS);
    glColor3f(1.0f, 1.0f, 0.0f);
    glVertex3fv((GLfloat*)&light->position);
    glEnd();

    /* render the shadow volumes */
    if (draw_node_volumes)
    {
	draw_shadow_volumes();
    }

    /* render the silhouette XGView */
    silhouette_view->xg_view_render();

    glPopMatrix(); /* xgManip matrix */
    
    glFlush();
    glutSwapBuffers();
}

static void keyboard(unsigned char key, int x, int y)
{
    switch ((int) key)
    {
	/* move the light */
    case 'w':
	light->position[1] += 0.1f;
	update_display();
	break;
    case 'a':
	light->position[0] -= 0.1f;
	update_display();
	break;
    case 's':
	light->position[1] -= 0.1f;
	update_display();
	break;
    case 'd':
	light->position[0] += 0.1f;
	update_display();
	break;
    case 'q':
	light->position[2] += 0.1f;
	update_display();
	break;
    case 'e':
	light->position[2] -= 0.1f;
	update_display();
	break;

	/* move the occluder */
    case 't':
	occluder_offset.x += 0.1f;
	update_display();
	break;
    case 'g':
	occluder_offset.x -= 0.1f;
	update_display();
	break;
    case 'f':
	occluder_offset.y -= 0.1f;
	update_display();
	break;
    case 'h':
	occluder_offset.y += 0.1f;
	update_display();
	break;
    case 'r':
	occluder_offset.z += 0.1f;
	update_display();
	break;
    case 'y':
	occluder_offset.z -= 0.1f;
	update_display();
	break;

    case 'p':
	clut_motion_print();
	break;

    case 'o':
	draw_node_volumes = !draw_node_volumes;
	break;

    case 'i':
	silhouette_view->xg_view_print();
	break;
	
    case 'u':
	draw_triangle_bounds = !draw_triangle_bounds;
	break;

    case 27:
	/* Esc quits the program */
	exit(0);
	break;
    }

    glutPostRedisplay();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(0,0);
    glutCreateWindow("xgmshadow");
    
    clut_register_callbacks();
    glutDisplayFunc(display);
    glutKeyboardFunc(&keyboard);
            
    xg_params_handler(argc, argv, "xgmshadow", GL_TRUE, GL_TRUE);

    init();

    glutMainLoop();
    
    return 1;
}
