/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 534 $
  $Date: 2014-07-25 01:22:38 +0800 (Fri, 25 Jul 2014) $

  Purpose : Functions operating on the XGModel struct.
*/

#include <xg.h>

/*!
  \brief Mallocs space for a new XGmodel struct.

  \return A pointer to the new XGmodel struct.
*/
XGModel* xg_model_new(void)
{
    return (XGModel*) CL_MALLOC(sizeof(XGModel));
}

/*!
  \brief Frees the space malloc'ed for this XGModel struct.

  \param model The XGModel struct to free.
*/
void xg_model_delete(XGModel* model)
{
    xg_merge_tree_delete(model->merge_tree);

    xg_topology_delete(model->fine_topology);
    xg_topology_delete(model->coarse_topology);

    free(model);
}

/*!
  \brief Copies the contents of a XGModel to a second XGModel.

  \param dest The destination XGModel.

  \param src The source XGModel.

  \return A pointer to the destination.
*/
XGModel* xg_model_copy(XGModel* dest, const XGModel* src)
{
    dest->merge_tree = xg_merge_tree_copy(dest->merge_tree, src->merge_tree);
    dest->fine_topology = xg_topology_copy(dest->fine_topology, src->fine_topology);
    dest->coarse_topology = xg_topology_copy(dest->coarse_topology, src->coarse_topology);
    
    return dest;
}

/*!
  \brief Sets the values in an existing XGModel to suitable defaults.

  \param model The XGModel structure to default.

  \return A pointer to the existing XGModel.
*/
XGModel* xg_model_default(XGModel* model)
{
    model->merge_tree = 0;
    model->fine_topology = 0;
    model->coarse_topology = 0;
    return model;
}

/*!
  \brief Prints a XGModel structure to the console.

  \param model The model to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_model_print(const XGModel* model)
{
    xg_topology_print(model->fine_topology);
    xg_topology_print(model->coarse_topology);
    xg_merge_tree_print(model->merge_tree);

    return true;
}

/*!
  \brief Builds a XGModel. The XGModel is the structure that holds both the
  minimal coarse base half-edge topology of a mesh and the merge_tree
  describing the vertex splits necessary to reproduce the original complex
  mesh. So building a XGModel involves first building a half-edge topology for
  some arbitrary mesh (xgTopologyBuild()), then building the merge-tree from
  this topology (xg_merge_tree_Build()).

  \param xgmodel The model to be built.

  \param clmodel The CLmodel to build it from.

  \param cost_metric_type The type of cost metric to use in building the merge
  tree. For example, XG_COST_METRIC_RANDOM, XG_COST_METRIC_CENTROID.

  \return True, if the model was build without error.
*/
bool xg_model_build(XGModel* xgmodel, CLmodel* clmodel, unsigned int cost_metric_type)
{
    CL_FUNCENTRY();

    /* build topologies */
    xg_topology_build(xgmodel, clmodel);

    /* test fine_topology */
    if (!xg_topology_test(xgmodel->fine_topology))
    {
	CL_ERROR("build produced an incorrect initial fine_topology\n");
	return false;   /* Batch 5: build failed - report via bool, do not abort */
    }

    /* test coarse_topology */
    if (!xg_topology_test(xgmodel->coarse_topology))
    {
	CL_ERROR("build produced an incorrect initial coarse_topology\n");
	return false;   /* Batch 5: build failed - report via bool, do not abort */
    }
    
    /* build merge-tree */
    xg_merge_tree_build(xgmodel, clmodel, cost_metric_type);
    
    /* test merge-tree */
    if (!xg_merge_tree_test(xgmodel->merge_tree))
    {
	CL_ERROR("build produced an incorrect merge_tree\n");
	return false;   /* Batch 5: build failed - report via bool, do not abort */
    }
    
    CL_FUNCEXIT();

    return GL_TRUE;
}

bool xg_model_build_single_pass(XGModel* xgmodel, CLmodel* clmodel, unsigned int cost_metric_type)
{
    CL_FUNCENTRY();

    /* build topologies */
    xg_topology_build(xgmodel, clmodel);

    /* test fine_topology */
    if (!xg_topology_test(xgmodel->fine_topology))
    {
	CL_ERROR("build produced an incorrect initial fine_topology\n");
	return false;   /* Batch 5: build failed - report via bool, do not abort */
    }

    /* test coarse_topology */
    if (!xg_topology_test(xgmodel->coarse_topology))
    {
	CL_ERROR("build produced an incorrect initial coarse_topology\n");
	return false;   /* Batch 5: build failed - report via bool, do not abort */
    }
    
    /* build merge-tree */
    xg_merge_tree_build_single_pass(xgmodel, clmodel, cost_metric_type);
    
    /* test merge-tree */
    if (!xg_merge_tree_test(xgmodel->merge_tree))
    {
	CL_ERROR("build produced an incorrect merge_tree\n");
	return false;   /* Batch 5: build failed - report via bool, do not abort */
    }
    
    CL_FUNCEXIT();

    return GL_TRUE;
}

/*!
  \brief Produces a LOD from the given XGModel that contains the coarse
  base mesh.

  \param model The model from which to produce a LOD.

  \return A LOD containing the coarse base mesh from this model.
*/
XGLod* xg_model_get_lowest_LOD(XGModel* model)
{
    XGLod*       lod;              /* the lod to be returned */
    unsigned int i;                /* looper */

    XGList*      active_polygons;  
    XGListLink*  iterator;         /* iterator for both active_polygons and roots */
    
    /* create the result lod */
    lod = xg_lod_default(xg_lod_new());
    
    /* init the creator */
    lod->creator = model;

    /* B3 fix (session 21): xg_lod_default() already created and
     * installed lod->active_nodes; the old code replaced it with a
     * fresh list here, leaking the defaulted one on every call.
     * (get_highest_LOD never had this bug - it uses the default.) */

    /* init the list positions */    
    lod->size_list_positions = model->merge_tree->num_nodes;
    lod->list_positions = (XGListLink**) CL_MALLOC(lod->size_list_positions * sizeof(XGListLink*));
    if (!lod->list_positions)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }
    for (i = 0 ; i < model->merge_tree->num_nodes ; i++)
    {
	lod->list_positions[i] = 0;
    }
    
    /*
      set active_nodes and list_positions, add all merge_tree roots to
      lod->active_nodes and record list_positions
    */
    for (iterator = model->merge_tree->superroot_children->first ; iterator ; iterator = iterator->next)
    {
	lod->list_positions[iterator->item] = xg_list_add_item_end(lod->active_nodes, iterator->item);
    }
    
    /* init the node states */    
    lod->size_node_states = model->merge_tree->num_nodes;
    lod->node_states = (unsigned int*) CL_MALLOC(lod->size_node_states * sizeof(unsigned int));
    if (!lod->node_states)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }    
    for (i = 0 ; i < lod->size_node_states ; i++)
    {
   	lod->node_states[i] = XG_NODE_STATE_COLLAPSE;
    }

    /* init the node ops */    
    lod->size_node_ops = model->merge_tree->num_nodes;
    lod->node_ops = (unsigned int*) CL_MALLOC(lod->size_node_ops * sizeof(unsigned int));
    if (!lod->node_ops)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }    
    for (i = 0 ; i < lod->size_node_ops ; i++)
    {
   	lod->node_ops[i] = XG_OP_UNKNOWN;
    }

    /* init the node visibilities */    
    lod->size_node_visibilities = model->merge_tree->num_nodes;
    lod->node_visibilities = (unsigned int*) CL_MALLOC(lod->size_node_visibilities * sizeof(unsigned int));
    if (!lod->node_visibilities)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }    
    for (i = 0 ; i < lod->size_node_visibilities ; i++)
    {
  	lod->node_visibilities[i] = XG_VIS_UNKNOWN;
    }
    
    /* init active_polygons */
    lod->size_active_polygons = model->coarse_topology->mesh->primitivesets[0]->num_indices / 3;
    lod->active_polygons = (bool **) CL_MALLOC(sizeof(bool*));
    if (!lod->active_polygons)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }
    lod->active_polygons[0] = (bool *) CL_MALLOC(lod->size_active_polygons * sizeof(bool));
    for (i = 0 ; i < lod->size_active_polygons ; i++)
    {
 	lod->active_polygons[0][i] = false;
    }
    
    /* set active_polygons */
    active_polygons = xg_topology_get_active_polygons(model->coarse_topology);
    if (!active_polygons)
    {
	CL_ERROR("xg_model_get_LOD() : ERROR : could not collect active polygons\n");
	return lod;
    }
    
    for (iterator = active_polygons->first ; iterator ; iterator = iterator->next)
    {
	lod->active_polygons[0][iterator->item] = true;
	lod->num_active_polygons++;
    }
    
    /* init topology */
    lod->topology = xg_topology_default(xg_topology_new());
    
    /* set topology */
    xg_topology_copy(lod->topology, model->coarse_topology); 
    
    xg_list_delete(active_polygons);
    
    return lod;
}

/*!
  \brief Get a XGLod from a XGModel. This function produces the highest
  level of detail stored in the XGModel.

  \param model The XGModel from which to generate a XGLod.

  \return The highest LOD stored in the input XGModel
*/
XGLod* xg_model_get_highest_LOD(XGModel* model)
{
    XGLod*       lod;              /* return */
    unsigned int i;
    
    lod = xg_lod_default(xg_lod_new());
    
    /* init the creator */
    lod->creator = model;

    /* init the list positions */    
    lod->size_list_positions = model->merge_tree->num_nodes;
    lod->list_positions = (XGListLink**) CL_MALLOC(lod->size_list_positions * sizeof(XGListLink*));
    if (!lod->list_positions)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }
    for (i = 0 ; i < model->merge_tree->num_nodes ; i++)
    {
	lod->list_positions[i] = 0;
    }
    
    /* set active_nodes and list_positions - all merge_tree leaves are active */
    for (i = 0 ; i < model->merge_tree->num_nodes ; i++)
    {
	if (model->merge_tree->nodes[i].type == XG_NODE_TYPE_LEAF || model->merge_tree->nodes[i].type == XG_NODE_TYPE_LEAFROOT)
	{
	    /* printf("%s() : adding node %u to active_nodes\n", __FUNCTION__, i); */
	    lod->list_positions[i] = xg_list_add_item_end(lod->active_nodes, i);
	}
    }
    
    /* init the node states */    
    lod->size_node_states = model->merge_tree->num_nodes;
    lod->node_states = (unsigned int*) CL_MALLOC(lod->size_node_states * sizeof(unsigned int));
    if (!lod->node_states)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }    
    
    /* set the node_states - the leaves are active, others are split */
    for (i = 0 ; i < model->merge_tree->num_nodes ; i++)
    {
	if (model->merge_tree->nodes[i].type == XG_NODE_TYPE_LEAF || model->merge_tree->nodes[i].type == XG_NODE_TYPE_LEAFROOT)
	{
	    lod->node_states[i] = XG_NODE_STATE_ACTIVE;
	}
	else
	{
	    lod->node_states[i] = XG_NODE_STATE_SPLIT;
	}
    }
    
    /* init the node ops */    
    lod->size_node_ops = model->merge_tree->num_nodes;
    lod->node_ops = (unsigned int*) CL_MALLOC(lod->size_node_ops * sizeof(unsigned int));
    if (!lod->node_ops)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }    

    /* set the node_ops - all are unknown */
    for (i = 0 ; i < model->merge_tree->num_nodes ; i++)
    {
	lod->node_ops[i] = XG_OP_UNKNOWN;
    }

    /* init the node visibilities */    
    lod->size_node_visibilities = model->merge_tree->num_nodes;
    lod->node_visibilities = (unsigned int*) CL_MALLOC(lod->size_node_visibilities * sizeof(unsigned int));
    if (!lod->node_visibilities)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }    

    /* set the node_visibilities - all are unknown */
    for (i = 0 ; i < model->merge_tree->num_nodes ; i++)
    {
	lod->node_visibilities[i] = XG_VIS_UNKNOWN;
    }
    
    /* init and set active_polygons - all polygons are active */
    lod->size_active_polygons = model->fine_topology->mesh->primitivesets[0]->num_indices / 3;
    lod->active_polygons = (bool **) CL_MALLOC(sizeof(bool*));
    if (!lod->active_polygons)
    {
	/* Batch D2: report the partially built LOD instead of writing through NULL */
	CL_ERROR("xg_model_get_LOD() : ERROR : allocation failed - partial LOD returned\n");
	return lod;
    }
    lod->active_polygons[0] = (bool *) CL_MALLOC(lod->size_active_polygons * sizeof(bool));
    for (i = 0 ; i < lod->size_active_polygons ; i++)
    {
 	lod->active_polygons[0][i] = true;
    }
    lod->num_active_polygons = lod->size_active_polygons;

    /* init topology */
    lod->topology = xg_topology_default(xg_topology_new());

    /* set topology */
    xg_topology_copy(lod->topology, model->fine_topology); 
    
    return lod;
}

/*!

  \brief Get a XGLod from a XGModel. This function produces the LOD
  at a specified level, somewhere inbetween the maximum and minimum
  LOD levels.

  \param model The XGModel from which to generate a XGLod.
  \param level The level of the XGLod to generate.

  \return The LOD stored in the input XGModel at the specified level.

  \todo Always begins with highest lod and collapses to get specified
  level. It may be faster to start with the lowest LOD and split, but
  this causes segfaults sometimes.
*/
XGLod* xg_model_get_LOD( XGModel* model, unsigned int level )
{
    XGLod*       lod;              /* return */
    
    unsigned int min_level;
    unsigned int max_level;
    unsigned int i;

    /* determine min and max lod level for this model and check that
       input level is possible */
    min_level = xg_model_min_level( model );
    max_level = xg_model_max_level( model );
    if ( min_level > level || level > max_level )
    {
        printf( "Requested LOD level (%u) must be between %u and %u\n", level, min_level, max_level );
	return 0;
    }

    /* determine whether we are closer to the minimum or maximum level */
    /* BOTTOM-UP BRANCH STATUS (A2, session 20): the bottom-up machinery
     * (xg_lod_refine_add_detail) is now crash-safe on all probe models -
     * every split goes through a snapshot/rollback verified-split gate
     * (see xglod.c), and open-boundary candidates that cannot split
     * cleanly are refused instead of corrupting the topology.
     * This branch stays disabled because its loop body still contains
     * the hardcoded xg_lod_remove_item(lod, 3000) hack and because the
     * open-boundary (rle) tree refuses ALL of its root splits under the
     * verification gate, so bottom-up would add no detail there anyway.
     * Enabling it properly means fixing the 3000 hack and giving the
     * boundary-region merge-tree builder splits worth performing. */
#if 0  /* D9 triage session 22: deliberately dormant - first half of the
	  documented bottom-up branch below */
    if ( level - min_level > max_level - level )
#endif

    {
        /* start with highest LOD */
        //printf( "Starting with highest LOD\n" );
        lod = xg_model_get_highest_LOD( model );

	/* refine down */
	for ( i = max_level ; i > level ; i-- )
	{
	    //printf( "Refine remove detail (%u)\n", i );
	    xg_lod_refine_remove_detail( lod );
	} 
    }

#if 0	/* D9 triage session 22: deliberately dormant 2007 code; git history holds it */
    else
    {
        /* start with lowest LOD */
        printf( "Starting with lowest LOD\n" );
        lod = xg_model_get_lowest_LOD( model );

	/* refine up */
	for ( i = min_level ; i < level ; i++ )
	{
	    printf( "Refine add detail (%u)\n", i );
	    xg_lod_refine_add_detail( lod );
	} 
    }
#endif

    return lod;
}

/*!
  \brief Get the maximum LOD level that this model is capable of
  generating. For example, if the original geometry that created the XGModel
  had 1000 vertices, the highest LOD that can be produced is level 1000.

  \param model A XGModel to query.

  \return The maximum LOD level.
*/
unsigned int xg_model_max_level(const XGModel* model)
{
    return model->merge_tree->max_level;
}

/*!
  \brief Get the minimum LOD level that this model is capable of
  generating. For example, if the original geometry that created the XGModel
  had 1000 vertices, the highest LOD that can be produced might be level 10
  (determined by the merge tree build).

  \param model A XGModel to query.

  \return The minimum LOD level.
*/
unsigned int xg_model_min_level(const XGModel* model)
{
    return model->merge_tree->min_level;
}

/*!
  \brief Check the XGModel struct for internal consistency.

  \param model The model to test.

  \return TRUE, if the model is correct.
 */
bool xg_model_test(const XGModel* model)
{
    bool result;

    CL_FUNCENTRY();

    result = true;

    if (!xg_topology_test(model->fine_topology))
    {
	XG_DEBUGPRINT("Incorrect model->fine_topology\n");
	result = false;
    }

    if (!xg_topology_test(model->coarse_topology))
    {
	XG_DEBUGPRINT("Incorrect model->coarse_topology\n");
	result = false;
    }
    
    if (!xg_merge_tree_test(model->merge_tree))
    {
	XG_DEBUGPRINT("Incorrect model->merge_tree\n");
	result = false;
    }
    
    CL_FUNCEXIT();
    
    return result;
}

/*!
  \brief Writes a XGModel struct to a file

  \param src The source XGModel.

  \param file A pointer to the file to write.
*/
void xg_model_write(const XGModel* src, FILE* file)
{
    xg_topology_write(src->fine_topology, file);
    xg_topology_write(src->coarse_topology, file);
    xg_merge_tree_write(src->merge_tree, file);
}

/*!
  \brief Reads a XGModel struct from a file

  \param dest The destination XGModel.

  \param file A pointer to the file to read.
*/
void xg_model_read(XGModel* dest, FILE* file)
{
    dest->fine_topology = xg_topology_default(xg_topology_new());
    xg_topology_read(dest->fine_topology, file);

    dest->coarse_topology = xg_topology_default(xg_topology_new());
    xg_topology_read(dest->coarse_topology, file);
    
    dest->merge_tree = xg_merge_tree_default(xg_merge_tree_new());
    xg_merge_tree_read(dest->merge_tree, file);
}
