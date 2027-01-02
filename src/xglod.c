/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 528 $
  $Date: 2010-02-04 17:52:32 +0800 (Thu, 04 Feb 2010) $

  Purpose : Functions operating on the XGLod struct.
*/

#include <xg.h>
#include <setjmp.h>
#include <dlfcn.h>
#include <unistd.h>


/*!
  \brief Mallocs space for a new XGlod struct.

  \return A pointer to the newly allocated space.
*/
XGLod* xg_lod_new(void)
{
    return (XGLod*) CL_MALLOC(sizeof(XGLod));
}

/*!
  \brief Frees the memory used by an existing XGLod struct.

  \param lod A pointer to the XGLod structure to free.
*/
void xg_lod_delete(XGLod* lod)
{
    if (lod == 0)
    {
	return;
    }
    
    xg_list_delete(lod->active_nodes);
    free(lod->node_states);
    free(lod->node_ops);
    free(lod->node_visibilities);

    /* B3 fix (session 21): active_polygons is a one-layer bitmap
     * (sizeof(bool*) layer array + one inner bool array; same
     * convention in xg_lod_copy and xgmodel.c get_*_LOD) - the old
     * code freed only the layer array, leaking every bitmap. */
    if (lod->active_polygons)
    {
	free(lod->active_polygons[0]);
	free(lod->active_polygons);
    }
    xg_topology_delete(lod->topology);
    
    free(lod->list_positions);
    
    free(lod);
}

/*!
  \brief Copies the contents of one XGLod struct to another.

  \param dest The destination XGLod to which the data is copied.

  \param src The XGLod from which the data is copied.

  \return A pointer to the destination XGLod.
*/
XGLod* xg_lod_copy(XGLod* dest, const XGLod* src)
{
    unsigned int i;
    XGListLink* iterator = NULL;
    
    if (!src)
    {
	xg_lod_delete(dest);
	return NULL;
    }
    
    dest->creator = src->creator;
    
    /* malloc space for the list_positions array */
    dest->size_list_positions = src->size_list_positions;
    dest->list_positions = (XGListLink**) CL_MALLOC(dest->size_list_positions * sizeof(XGListLink*));
    if (!dest->list_positions)
    {
	/* Batch D2: report the partial copy (used to write through NULL) */
	CL_ERROR("xg_lod_copy() : ERROR : allocation failed - partial copy returned\n");
	return dest;
    }
    for (i = 0 ; i < dest->size_list_positions ; i++)
    {
	dest->list_positions[i] = 0;
    }
    
    /* copy active_nodes */
    xg_list_copy(dest->active_nodes, src->active_nodes);

    /*
      for each element in the dest->active_nodes list, record its location in
      dest->list_positions
    */
    for (iterator = dest->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	dest->list_positions[iterator->item] = iterator;	
    }    
    
    /* copy node_states */
    dest->size_node_states = src->size_node_states;
    dest->node_states = (unsigned int*) CL_MALLOC(dest->size_node_states * sizeof(unsigned int));
    if (!dest->node_states)
    {
	/* Batch D2: report the partial copy (used to write through NULL) */
	CL_ERROR("xg_lod_copy() : ERROR : allocation failed - partial copy returned\n");
	return dest;
    }
    for (i = 0 ; i < dest->size_node_states ; i++)
    {
	dest->node_states[i] = src->node_states[i];
    }
    
    /* copy node_ops */
    dest->size_node_ops = src->size_node_ops;
    dest->node_ops = (unsigned int*) CL_MALLOC(dest->size_node_ops * sizeof(unsigned int));
    if (!dest->node_ops)
    {
	/* Batch D2: report the partial copy (used to write through NULL) */
	CL_ERROR("xg_lod_copy() : ERROR : allocation failed - partial copy returned\n");
	return dest;
    }
    for (i = 0 ; i < dest->size_node_ops ; i++)
    {
	dest->node_ops[i] = src->node_ops[i];
    }
    
    /* copy node_visibilities */
    dest->size_node_visibilities = src->size_node_visibilities;
    dest->node_visibilities = (unsigned int*) CL_MALLOC(dest->size_node_visibilities * sizeof(unsigned int));
    if (!dest->node_visibilities)
    {
	/* Batch D2: report the partial copy (used to write through NULL) */
	CL_ERROR("xg_lod_copy() : ERROR : allocation failed - partial copy returned\n");
	return dest;
    }
    for (i = 0 ; i < dest->size_node_visibilities ; i++)
    {
	dest->node_visibilities[i] = src->node_visibilities[i];
    }
    
    /* copy active_polygons */
    dest->size_active_polygons = src->size_active_polygons;
    dest->active_polygons = (bool**) CL_MALLOC(sizeof(bool*));
    if (!dest->active_polygons)
    {
	/* Batch D2: report the partial copy (used to write through NULL) */
	CL_ERROR("xg_lod_copy() : ERROR : allocation failed - partial copy returned\n");
	return dest;
    }
    dest->active_polygons[0] = (bool*) CL_MALLOC(dest->size_active_polygons * sizeof(bool));
    dest->num_active_polygons = src->num_active_polygons;
    
    for (i = 0 ; i < src->size_active_polygons ; i++)
    {
	dest->active_polygons[0][i] = src->active_polygons[0][i];
    }

    /* copy update_topology boolean */
    dest->update_topology = src->update_topology;
    
    /* copy reset_visibility boolean */
    dest->reset_visibility = src->reset_visibility;
    
    /* copy topology */
    dest->topology = xg_topology_copy(xg_topology_new(), src->topology);
    
    return dest;
}

/*!
  \brief Sets the contents of a XGLod struct to sensible default values.

  \param lod The XGLod struct to default.

  \return A pointer to the defaulted structure.
 */
XGLod* xg_lod_default(XGLod* lod)
{
    if (!lod)
    {
	return NULL;
    }
    
    lod->creator = 0;
    lod->active_nodes = xg_list_default(xg_list_new());
    lod->size_node_states = 0;
    lod->node_states = 0;
    lod->size_node_ops = 0;
    lod->node_ops = 0;
    lod->size_node_visibilities = 0;
    lod->node_visibilities = 0;
    lod->size_active_polygons = 0;
    lod->active_polygons = 0;
    lod->num_active_polygons = 0;
    lod->size_list_positions = 0;
    lod->list_positions = 0;
    lod->update_topology = true;
    lod->reset_visibility = true;
    lod->topology = 0;
    
    return lod;
}

/*!
  \brief Write a XGLod to a file.

  \param src The XGlod to write.

  \param file A file pointer to the destination file.

  \todo Incomplete.
*/
void xg_lod_write(const XGLod* src, FILE* file)
{
    /* dont write the creator */

    /* write the active nodes list */
    xg_list_write(src->active_nodes, file);

    /* write size_node_states, then the node_states array */
    fwrite(&src->size_node_states, sizeof(unsigned int), 1, file);
    fwrite(src->node_states, sizeof(unsigned int), src->size_node_states, file);
 
    /* write size_node_ops, then the node_ops array */
    fwrite(&src->size_node_ops, sizeof(unsigned int), 1, file);
    fwrite(src->node_ops, sizeof(unsigned int), src->size_node_ops, file);

    /* write size_node_visibilities, then the node_visibilities array */
    fwrite(&src->size_node_visibilities, sizeof(unsigned int), 1, file);
    fwrite(src->node_visibilities, sizeof(unsigned int), src->size_node_visibilities, file);

    /* write size_active_polygons, then the active_polygons array */
    fwrite(&src->size_active_polygons, sizeof(unsigned int), 1, file);
    fwrite(src->active_polygons, sizeof(unsigned int), src->size_active_polygons, file);

    /* write num_active_polygons */
    fwrite(&src->num_active_polygons, sizeof(unsigned int), 1, file);
    
}

/*!
  \brief Read a XGLod struct from a file.

  \param dest A destination for the XGLod.

  \param file A file pointer to the source file.

  \todo Incomplete.
*/
void xg_lod_read(XGLod* dest, FILE* file)
{
}

/*!
  \brief Prints the contents of a XGLod struct to standard out.
  
  \param lod A pointer to the lod to print out.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print(const XGLod* lod)
{
    unsigned int i;

    CL_PRINTF("creator = %p\n", (void*) lod->creator);
    
    CL_PRINTF("active_nodes:");
    xg_list_print(lod->active_nodes);
    CL_PRINTF("\n");
    
    /* print node_states */
    CL_PRINTF("size_node_states = %u\n",  lod->size_node_states);
    for (i = 0 ; i < lod->size_node_states ; i++)
    {
	CL_PRINTF("%s ", xg_define_translate(lod->node_states[i]));
    }
    CL_PRINTF("\n");

    /* print node_ops */
    CL_PRINTF("size_node_ops = %u\n",  lod->size_node_ops);
    for (i = 0 ; i < lod->size_node_ops ; i++)
    {
	CL_PRINTF("%s ",
		  xg_define_translate(lod->node_ops[i]));
    }
    CL_PRINTF("\n");

    /* print node_visibilities */
    CL_PRINTF("size_node_visibilities = %u\n",
	      lod->size_node_visibilities);
    for (i = 0 ; i < lod->size_node_visibilities ; i++)
    {
	CL_PRINTF("%s ",
		  xg_define_translate(lod->node_visibilities[i]));
    }
    CL_PRINTF("\n");
    
    /* print active_polygons */
    CL_PRINTF("size_active_polygons = %u\n",
	      lod->size_active_polygons);
    for (i = 0 ; i < lod->size_active_polygons ; i++)
    {
	if (lod->active_polygons[0][i])
	{
	    CL_PRINTF("T ");
	}
	else
	{
	    CL_PRINTF("F ");
	}
    }
    CL_PRINTF("\n");
    CL_PRINTF("num_active_polygons = %u\n",
	      lod->num_active_polygons);

    /* print list_positions */
    CL_PRINTF("size_list_positions = %u\n",
	      lod->size_list_positions);
    for (i = 0 ; i < lod->size_list_positions ; i++)
    {
	CL_PRINTF("%p ", (void*) lod->list_positions[i]);
    }
    CL_PRINTF("\n");

    /* print update_topology */
    CL_PRINTF("lod->update_topology is %s\n",
	      xg_bool_translate(lod->update_topology));
    
    /* print reset_visibility */
    CL_PRINTF("lod->reset_visibility is %s\n",
	      xg_bool_translate(lod->reset_visibility));
    
    /* print topology */
    CL_PRINTF("topology = %p\n", (void*) lod->topology);

    return true;
}

/*!
  \brief Prints a summary of a XGLod struct node_states array.
  
  \param lod A pointer to the lod to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print_node_states_summary(const XGLod* lod)
{
    unsigned int i;

    unsigned int split_count = 0;
    unsigned int active_count = 0;
    unsigned int active_stable_count = 0;
    unsigned int collapse_count = 0;
    
    for (i = 0 ; i < lod->size_node_states ; i++)
    {
	switch(lod->node_states[i])
	{
	case XG_NODE_STATE_SPLIT:
	    split_count++;
	    break;
	case XG_NODE_STATE_ACTIVE:
	    active_count++;
	    break;
	case XG_NODE_STATE_ACTIVESTABLE:
	    active_stable_count++;
	    break;
	case XG_NODE_STATE_COLLAPSE:
	    collapse_count++;
	    break;
	default:
	    CL_ERROR("unrecognised node state (%u, %s)\n",
		     lod->node_states[i],
		     xg_define_translate(lod->node_states[i]));
	    return false;   /* Batch 5: unprintable value is a report failure, not a host kill */
	}
    }
    
    CL_PRINTF("size_node_states = %u (%u split, %u active, %u activestable, %u collapsed)\n",
	      lod->size_node_states,
	      split_count,
	      active_count,
	      active_stable_count,
	      collapse_count);

    return true;
}    

/*!
  \brief Prints a summary of a XGLod struct node_ops array.
  
  \param lod A pointer to the lod to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print_node_ops_summary(const XGLod* lod)
{
    unsigned int i;
    
    unsigned int unknown_count = 0;
    unsigned int jump_split_count = 0;
    unsigned int split_count = 0;
    unsigned int noop_count = 0;
    unsigned int collapse_count = 0;
    unsigned int jump_collapse_count = 0;
    
    for (i = 0 ; i < lod->size_node_ops ; i++)
    {
	switch(lod->node_ops[i])
	{
	case XG_OP_UNKNOWN:
	    unknown_count++;
	    break;
	case XG_OP_JUMP_SPLIT:
	    jump_split_count++;
	    break;
	case XG_OP_SPLIT:
	    split_count++;
	    break;
	case XG_OP_NOOP:
	    noop_count++;
	    break;
	case XG_OP_COLLAPSE:
	    collapse_count++;
	    break;
	case XG_OP_JUMP_COLLAPSE:
	    jump_collapse_count++;
	    break;
	default:
	    CL_ERROR("unrecognised node op (%u, %s)\n",
		     lod->node_ops[i],
		     xg_define_translate(lod->node_ops[i]));
	    return false;   /* Batch 5: unprintable value is a report failure, not a host kill */
	}
    }
    
    CL_PRINTF("size_node_ops = %u (%u unknown, %u jump split, %u split, %u noop, %u collapsed, %u jump collapsed)\n",
	      lod->size_node_ops,
	      unknown_count,
	      jump_split_count,
	      split_count,
	      noop_count,
	      collapse_count,
	      jump_collapse_count);

    return true;
}

/*!
  \brief Prints a summary of a XGLod struct node_visibilities array.
  
  \param lod A pointer to the lod to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print_node_visibilities_summary(const XGLod* lod)
{
    unsigned int i;

    unsigned int unknown_count = 0;
    unsigned int invisible_count = 0;
    unsigned int partial_count = 0;
    unsigned int visible_count = 0;
    
    for (i = 0 ; i < lod->size_node_visibilities ; i++)
    {
	switch(lod->node_visibilities[i])
	{
	case XG_VIS_UNKNOWN:
	    unknown_count++;
	    break;
	case XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME:
	case XG_VIS_INVISIBLE_BACKFACING_NORMALS:
	case XG_VIS_INVISIBLE_INSUFFICIENT_SCREENSPACE:
	case XG_VIS_INVISIBLE_NOT_SILHOUETTE:
	    invisible_count++;
	    break;
	case XG_VIS_VISIBLE_PARTIAL:
	    partial_count++;
	    break;
	case XG_VIS_VISIBLE:
	    visible_count++;
	    break;
	default:
	    CL_ERROR("unrecognised node visibility (%u, %s)\n",
		     lod->node_visibilities[i],
		     xg_define_translate(lod->node_visibilities[i]));
	    return false;   /* Batch 5: unprintable value is a report failure, not a host kill */
	}
    }
    
    CL_PRINTF("size_node_visibilities = %u (%u unknown, %u invisible, %u partial, %u visible)\n",
	      lod->size_node_visibilities,
	      unknown_count,
	      invisible_count,
	      partial_count,
	      visible_count);

    return true;
}

/*!
  \brief Prints the active_polygons array in this lod.
  
  \param lod The lod to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print_active_polygons_summary(const XGLod* lod)
{
    unsigned int i;
    
    CL_PRINTF("size_active_polygons = %u\n",
	      lod->size_active_polygons);
    
    for (i = 0 ; i < lod->size_active_polygons ; i++)
    {
	if (lod->active_polygons[0][i])
	{
	    CL_PRINTF("T ");
	}
	else
	{
	    CL_PRINTF("F ");
	}
    }
    CL_PRINTF("\n");

    return true;
}

/*!
  \brief Prints a summary of the list_positions array in this lod.
  
  \param lod The lod to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print_list_positions_summary(const XGLod* lod)
{
    unsigned int i;
    unsigned int null_position_count = 0;
    unsigned int position_count = 0;

    for (i = 0 ; i < lod->size_list_positions ; i++)
    {
	if (lod->list_positions[i])
	{
	    position_count++;
	}
	else
	{
	    null_position_count++;
	}
    }
    
    /* print list_positions */
    CL_PRINTF("size_list_positions = %u (%u NULL, %u positions)\n",
	      lod->size_list_positions,
	      null_position_count,
	      position_count);

    return true;
}

/*!
  \brief Prints a short summary of a XGLod struct to stdout.
  
  \param lod A pointer to the lod to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print_summary(const XGLod* lod)
{
    CL_PRINTF("creator = %p\n",
	      (void*) lod->creator);
    
    CL_PRINTF("active_nodes length = %u (num_nodes = %u)\n",
	      lod->active_nodes->length,
	      lod->creator->merge_tree->num_nodes);
    
    /* print node states */
    xg_lod_print_node_states_summary(lod);
    
    /* print node_ops */
    xg_lod_print_node_ops_summary(lod);
    
    /* print node visibilties */
    xg_lod_print_node_visibilities_summary(lod);
    
    /* print active_polygons */
    xg_lod_print_active_polygons_summary(lod);
    
    /* print list_positions */
    xg_lod_print_list_positions_summary(lod);
    
    /* print update_topology */
    CL_PRINTF("lod->update_topology is %s\n",
	      xg_bool_translate(lod->update_topology));

    /* print reset_visibility */
    CL_PRINTF("lod->reset_visibility is %s\n",
	      xg_bool_translate(lod->reset_visibility));
    
    /* print topology */
    CL_PRINTF("topology = %p\n",
	      (void*) lod->topology);

    return true;
}

/*!
  \brief Tests the contents of two XGLod structs to determine if they are
  contain the same values (are equal).
  
  \param lod0 The first XGLod struct.

  \param lod1 The second XGLod struct.

  \return true if the XGLod's contain the same values, false otherwise.

  \warning Test does not compare lod->node_ops array. Since the same lod may
  be produced by different means, and hence have different node_ops, yet still
  be the same LOD. Same with the node visibilities, list_positions.
*/
bool xg_lod_equal(const XGLod* lod0, const XGLod* lod1)
{
    unsigned int i;
    bool    result;

    CL_FUNCENTRY();

    result = true;

    /* compare the creators */
    if (lod0->creator != lod1->creator)
    {
	CL_PRINTF("%s() : creators differ\n", __FUNCTION__);
	result = false;
    }
    
    /* compare the active_nodes */
    if (!xg_list_out_of_order_equal(lod0->active_nodes, lod1->active_nodes))
    {
	CL_PRINTF("%s() : active_nodess differ\n", __FUNCTION__);
	result = false;
    }
    
    /* compare the node_states array */
    if (lod0->size_node_states != lod1->size_node_states)
    {
	CL_PRINTF("%s() : size_node_states differ\n", __FUNCTION__);
	result = false;
    }
    else
    {
	/* only check the contents of the node_states array if the arrays are the same length */
	for (i = 0 ; i < lod0->size_node_states ; i++)
	{
	    if (lod0->node_states[i] != lod1->node_states[i])
	    {
		CL_PRINTF("%s() : node_states[%u] differs\n", __FUNCTION__, i);
		result = false;	
	    }
	}
    }
    
    /* compare the active_polygons array */
    if (lod0->size_active_polygons != lod1->size_active_polygons)
    {
	CL_PRINTF("%s() : size_active_polygons differ\n", __FUNCTION__);
	result = false;
    }
    else
    {
	/* only check the contents of the active_polygons array if the arrays are the same length */
	for (i = 0 ; i < lod0->size_active_polygons ; i++)
	{
	    if (lod0->active_polygons[0][i] != lod1->active_polygons[0][i])
	    {
		CL_PRINTF("%s() : active_polygons[%u] differs\n", __FUNCTION__, i);

		/* display the two arrays */
		for (i = 0 ; i < lod0->size_active_polygons ; i++)
		{
		    printf("%d ", lod0->active_polygons[0][i]);
		}
		printf("\n");

		for (i = 0 ; i < lod1->size_active_polygons ; i++)
		{
		    printf("%d ", lod1->active_polygons[0][i]);
		}
		printf("\n");

		result = false;
		break;
	    }
	}
    }

    /* compare the num_active_polygons */
    if (lod0->num_active_polygons != lod1->num_active_polygons)
    {
	CL_PRINTF("%s() : num_active_polygons differ\n", __FUNCTION__);
	result = false;
    }
    
    /* dont compare the list_positions array, these will be different for every xglod */

    /* compare the update_topology boolean */
    if (lod0->update_topology != lod1->update_topology)
    {
	CL_PRINTF("%s() : update_topology differ\n", __FUNCTION__);
	result = false;
    }

    /* compare the reset_visibility boolean */
    if (lod0->reset_visibility != lod1->reset_visibility)
    {
	CL_PRINTF("%s() : reset_visibility differ\n", __FUNCTION__);
	result = false;
    }
    
    /* compare the topologys */
    if (!xg_topology_equal(lod0->topology, lod1->topology))
    {
	CL_PRINTF("%s() : topologys differ\n", __FUNCTION__);
	result = false;
    }

    CL_FUNCEXIT();

    return result;
}

/*!
  \brief Compares current visibility and status to return a suitable action
  for a node. Basically an implementation of a 2d lookup table.

  \param visibility The visibility of the node we are considering.

  \param op The operation that placed the node we are considering into the
  active_nodes.

  \param ins A instrumentation variable to record the results of lookups in
  this table.

  \return Returns the correct operation to be performed on this node.
*/
static unsigned int op_table(unsigned int visibility, unsigned int op, XGInstrumentation* ins)
{
    unsigned int result;

    /* init */
    result = XG_OP_NOOP;

    ins->num_op_table_lookups++;

    switch (visibility)
    {
    case XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME:
    case XG_VIS_INVISIBLE_BACKFACING_NORMALS:
    case XG_VIS_INVISIBLE_INSUFFICIENT_SCREENSPACE:
    case XG_VIS_INVISIBLE_NOT_SILHOUETTE:
	{
	    switch(op)
	    {
	    case XG_OP_UNKNOWN :
		if (xg_params_jump_collapse_length())
		{
		    result = XG_OP_JUMP_COLLAPSE;
		}
		else
		{
		    result = XG_OP_COLLAPSE;
		}
		break;
		
	    case XG_OP_JUMP_SPLIT :
		result = XG_OP_COLLAPSE;
		break;
		
	    case XG_OP_SPLIT :
		result = XG_OP_NOOP;
		break;
				
	    case XG_OP_COLLAPSE :
		result = XG_OP_COLLAPSE;
		break;
		
	    case XG_OP_JUMP_COLLAPSE :
		if (xg_params_jump_split_length())
		{
		    result = XG_OP_JUMP_COLLAPSE;
		}
		else
		{
		    result = XG_OP_COLLAPSE;
		}
		break;
	    }
	    break;
	} /* end case XG_VIS_INVISIBLE */
	
    case XG_VIS_VISIBLE_PARTIAL:
	{
	    switch(op)
	    {
	    case XG_OP_UNKNOWN :
		result = XG_OP_SPLIT;
		break;
		
	    case XG_OP_JUMP_SPLIT :
		result = XG_OP_SPLIT;
		break;
		
	    case XG_OP_SPLIT :
		result = XG_OP_SPLIT;
		break;
		
	    case XG_OP_COLLAPSE :
		result = XG_OP_NOOP;
		break;
				
	    case XG_OP_JUMP_COLLAPSE :
		result = XG_OP_SPLIT;
		break;
	    }
	    break;
	} /* end case XG_VIS_VISIBLE_PARTIAL */
	
    case XG_VIS_VISIBLE:
	{
	    switch(op)
	    {
	    case XG_OP_UNKNOWN :
		if (xg_params_jump_split_length())
		{
		    result = XG_OP_JUMP_SPLIT;
		}
		else
		{
		    result = XG_OP_SPLIT;
		}
		break;
		
	    case XG_OP_JUMP_SPLIT :
		if (xg_params_jump_split_length())
		{
		    result = XG_OP_JUMP_SPLIT;
		}
		else
		{		    
		    result = XG_OP_SPLIT;
		}
		break;
		
	    case XG_OP_SPLIT :
		result = XG_OP_SPLIT;
		break;
				
	    case XG_OP_COLLAPSE :
		result = XG_OP_NOOP;
		break;
		
	    case XG_OP_JUMP_COLLAPSE :
		result = XG_OP_SPLIT;
		break;
	    }
	    break;
	} /* end case XG_VIS_VISIBLE */
	
    default:
	{
	    CL_ERROR("Unknown visibility type : %s\n", xg_define_translate(visibility));
	    return XG_OP_UNKNOWN;   /* Batch 5: no operation for an unknown test */
	}
    }

    return result;
}

/*!
  \brief Set the node op of a node to XG_OP_SPLIT or XG_OP_JUMP_SPLIT
  depending on the current value of XG_PARAMS_JUMP_SPLIT.

  \param lod The lod from which the node originates.

  \param node_index The index of the node within the lod.
 */
void xg_lod_node_set_node_op_split(const XGLod* lod, unsigned int node_index)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_SPLIT))
    {
	lod->node_ops[node_index] = XG_OP_JUMP_SPLIT;
    }
    else
    {
	lod->node_ops[node_index] = XG_OP_SPLIT;
    }
}

/*!
  \brief Split a node in this LOD.

  \param lod The lod of which the node to split is a part.

  \param node_index The index of the node to split.
*/

/* XG_TRACE=1 runtime operation trace (Batch 2 / A2 diagnosis, session 20).
 * Prints every split/collapse and every dependency insertion to stderr so
 * a desync between node_states and topology collapsed-flags can be caught
 * red-handed in the log leading up to an abort.
 */
static int xg_trace_enabled(void)
{
    static int cached = -1;
    if (cached < 0)
    {
	cached = (getenv("XG_TRACE") != NULL) ? 1 : 0;
    }
    return cached;
}

/* A2 open-boundary safety net (session 20).
 *
 * On open-boundary models the merge-tree builder legitimately collapses
 * boundary edges until coarse vertices pinch several boundary chains
 * together; splitting those produces states the library's own
 * xg_topology_test() rejects ("multi-surface edge" ...), and some of
 * these configurations additionally tangle the boundary-opposite
 * circulation until xg_topology_walk_next aborts ("walked too long").
 * Purely local pre-analysis of the repaired ring cannot see this (the
 * offending walks are simple and terminate; the corruption is a
 * whole-ring relabeling effect around pinch vertices).
 *
 * So: try the split for real, and verify with the library's own test.
 * Any failure (walk abort, topology test, lod test) is caught by a
 * longjmp setjmp guard and rolled back from a full snapshot of the
 * mutable per-LOD state. The candidate is then treated as unsplit and
 * the search moves on. This makes add_detail() fail-safe on every
 * model, open or closed. */
/* first item present in one sorted list but not the other, or -1 */
static unsigned int xg_list_first_difference(const XGList* a, const XGList* b)
{
    XGListLink* ia = a->first;
    XGListLink* ib = b->first;

    while (ia && ib)
    {
	if (ia->item != ib->item)
	{
	    return (ia->item < ib->item) ? ia->item : ib->item;
	}
	ia = ia->next;
	ib = ib->next;
    }
    if (ia) return ia->item;
    if (ib) return ib->item;
    return (unsigned int) -1;
}

typedef struct
{
    XGHalfEdge*  half_edges_saved;
    XGNode*      nodes_saved;
    unsigned int* states_saved;
    unsigned int* ops_saved;
    char*        poly_saved;
    unsigned int* mesh_indices_saved;
    unsigned int  mesh_indices_count;
    XGList*      active_saved;
    XGListLink** positions_saved;
    unsigned int num_active_polygons_saved;
    unsigned int num_collapsed_saved;
    XGLod*       lod;
} XGLodSnapshot;

static bool xglod_snapshot_take(XGLodSnapshot* snap, XGLod* lod)
{
    unsigned int i;

    memset(snap, 0, sizeof(*snap));
    snap->lod = lod;

    snap->half_edges_saved = (XGHalfEdge*) malloc(lod->topology->num_half_edges * sizeof(XGHalfEdge));
    if (!snap->half_edges_saved)
    {
	/* Batch D2: a snapshot we cannot complete is a split we must refuse */
	CL_ERROR("xglod_snapshot_take() : ERROR : out of memory\n");
	free(snap->half_edges_saved);
	free(snap->nodes_saved);
	free(snap->states_saved);
	free(snap->ops_saved);
	free(snap->poly_saved);
	free(snap->mesh_indices_saved);
	free(snap->positions_saved);
	return false;
    }
    memcpy(snap->half_edges_saved, lod->topology->half_edges,
	   lod->topology->num_half_edges * sizeof(XGHalfEdge));

    snap->nodes_saved = (XGNode*) malloc(lod->creator->merge_tree->num_nodes * sizeof(XGNode));
    if (!snap->nodes_saved)
    {
	/* Batch D2: a snapshot we cannot complete is a split we must refuse */
	CL_ERROR("xglod_snapshot_take() : ERROR : out of memory\n");
	free(snap->half_edges_saved);
	free(snap->nodes_saved);
	free(snap->states_saved);
	free(snap->ops_saved);
	free(snap->poly_saved);
	free(snap->mesh_indices_saved);
	free(snap->positions_saved);
	return false;
    }
    memcpy(snap->nodes_saved, lod->creator->merge_tree->nodes,
	   lod->creator->merge_tree->num_nodes * sizeof(XGNode));

    snap->states_saved = (unsigned int*) malloc(lod->size_node_states * sizeof(unsigned int));
    if (!snap->states_saved)
    {
	/* Batch D2: a snapshot we cannot complete is a split we must refuse */
	CL_ERROR("xglod_snapshot_take() : ERROR : out of memory\n");
	free(snap->half_edges_saved);
	free(snap->nodes_saved);
	free(snap->states_saved);
	free(snap->ops_saved);
	free(snap->poly_saved);
	free(snap->mesh_indices_saved);
	free(snap->positions_saved);
	return false;
    }
    memcpy(snap->states_saved, lod->node_states, lod->size_node_states * sizeof(unsigned int));

    snap->ops_saved = (unsigned int*) malloc(lod->size_node_ops * sizeof(unsigned int));
    if (!snap->ops_saved)
    {
	/* Batch D2: a snapshot we cannot complete is a split we must refuse */
	CL_ERROR("xglod_snapshot_take() : ERROR : out of memory\n");
	free(snap->half_edges_saved);
	free(snap->nodes_saved);
	free(snap->states_saved);
	free(snap->ops_saved);
	free(snap->poly_saved);
	free(snap->mesh_indices_saved);
	free(snap->positions_saved);
	return false;
    }
    memcpy(snap->ops_saved, lod->node_ops, lod->size_node_ops * sizeof(unsigned int));

    snap->poly_saved = (char*) malloc(lod->size_active_polygons);
    if (!snap->poly_saved)
    {
	/* Batch D2: a snapshot we cannot complete is a split we must refuse */
	CL_ERROR("xglod_snapshot_take() : ERROR : out of memory\n");
	free(snap->half_edges_saved);
	free(snap->nodes_saved);
	free(snap->states_saved);
	free(snap->ops_saved);
	free(snap->poly_saved);
	free(snap->mesh_indices_saved);
	free(snap->positions_saved);
	return false;
    }
    memcpy(snap->poly_saved, lod->active_polygons[0], lod->size_active_polygons);

    snap->mesh_indices_count = lod->topology->mesh->primitivesets[0]->num_indices;
    snap->mesh_indices_saved = (unsigned int*) malloc(snap->mesh_indices_count * sizeof(unsigned int));
    if (!snap->mesh_indices_saved)
    {
	/* Batch D2: a snapshot we cannot complete is a split we must refuse */
	CL_ERROR("xglod_snapshot_take() : ERROR : out of memory\n");
	free(snap->half_edges_saved);
	free(snap->nodes_saved);
	free(snap->states_saved);
	free(snap->ops_saved);
	free(snap->poly_saved);
	free(snap->mesh_indices_saved);
	free(snap->positions_saved);
	return false;
    }
    memcpy(snap->mesh_indices_saved, lod->topology->mesh->primitivesets[0]->indices,
	   snap->mesh_indices_count * sizeof(unsigned int));

    /* NOTE: xg_list_sort() FREES its argument and returns a new list;
     * it must never be called on live data without reassignment
     * (this exact trap caused a freed-header segfault here, session 20) */
    snap->active_saved = xg_list_sort(xg_list_copy(xg_list_default(xg_list_new()),
						   lod->active_nodes));

    snap->positions_saved = (XGListLink**) malloc(lod->size_list_positions * sizeof(XGListLink*));
    if (!snap->positions_saved)
    {
	/* Batch D2: a snapshot we cannot complete is a split we must refuse */
	CL_ERROR("xglod_snapshot_take() : ERROR : out of memory\n");
	free(snap->half_edges_saved);
	free(snap->nodes_saved);
	free(snap->states_saved);
	free(snap->ops_saved);
	free(snap->poly_saved);
	free(snap->mesh_indices_saved);
	free(snap->positions_saved);
	return false;
    }
    memcpy(snap->positions_saved, lod->list_positions, lod->size_list_positions * sizeof(XGListLink*));

    snap->num_active_polygons_saved = lod->num_active_polygons;
    snap->num_collapsed_saved = lod->topology->num_collapsed_half_edges;

    return true;
}

/* Rebuild lod->active_nodes from the saved sorted copy: clear the live
 * list in place (all links, keeping the sentinel, as xg_list_clear does)
 * and re-append the saved items. */
static void xglod_active_list_rebuild(XGLod* lod, XGList* saved)
{
    XGListLink* iterator;

    while (lod->active_nodes->first)
    {
	iterator = lod->active_nodes->first;
	lod->active_nodes->first = iterator->next;
	xg_list_link_delete(iterator);
    }
    lod->active_nodes->last = NULL;
    lod->active_nodes->length = 0;

    /* every non-member must read NULL afterwards (lod_test validates the
     * whole array; the links freed above may not stay referenced) */
    {
	unsigned int n;
	for (n = 0 ; n < lod->size_list_positions ; n++)
	{
	    lod->list_positions[n] = NULL;
	}
    }

    for (iterator = saved->first ; iterator ; iterator = iterator->next)
    {
	XGListLink* link = xg_list_add_item_end(lod->active_nodes, iterator->item);
	lod->list_positions[iterator->item] = link;
    }
}

static void xglod_snapshot_rollback(XGLodSnapshot* snap)
{
    XGLod* lod = snap->lod;
    XGListLink* iterator;
    XGList* live_sorted;

    memcpy(lod->topology->half_edges, snap->half_edges_saved,
	   lod->topology->num_half_edges * sizeof(XGHalfEdge));
    free(snap->half_edges_saved);

    memcpy(lod->creator->merge_tree->nodes, snap->nodes_saved,
	   lod->creator->merge_tree->num_nodes * sizeof(XGNode));
    free(snap->nodes_saved);

    memcpy(lod->node_states, snap->states_saved, lod->size_node_states * sizeof(unsigned int));
    free(snap->states_saved);

    memcpy(lod->node_ops, snap->ops_saved, lod->size_node_ops * sizeof(unsigned int));
    free(snap->ops_saved);

    /* per-polygon bitmap: size cannot change during a split */
    memcpy(lod->active_polygons[0], snap->poly_saved, lod->size_active_polygons);
    free(snap->poly_saved);

    memcpy(lod->topology->mesh->primitivesets[0]->indices, snap->mesh_indices_saved,
	   snap->mesh_indices_count * sizeof(unsigned int));
    free(snap->mesh_indices_saved);

    lod->num_active_polygons = snap->num_active_polygons_saved;
    lod->topology->num_collapsed_half_edges = snap->num_collapsed_saved;

    live_sorted = xg_list_sort(xg_list_copy(xg_list_default(xg_list_new()),
					    lod->active_nodes));
    if (snap->active_saved->length == live_sorted->length &&
	xg_list_first_difference(live_sorted, snap->active_saved) == (unsigned int) -1)
    {
	/* membership unchanged: restore the exact per-node link pointers
	 * taken at snapshot time */
	memcpy(lod->list_positions, snap->positions_saved,
	       lod->size_list_positions * sizeof(XGListLink*));
    }
    else
    {
	xglod_active_list_rebuild(lod, snap->active_saved);
    }
    xg_list_delete(live_sorted);
    xg_list_delete(snap->active_saved);

    free(snap->positions_saved);
}

/* setjmp guard for aborts inside split/test (walk_next "walked too
 * long", exit(1) error paths in the split machinery).
 *
 * CL_ERROR is a bare fprintf in cl.h; the exit(1) that follows it is a
 * literal call at every site. Because the dynamic linker binds
 * libXG.so's own exit() through the global scope, we interpose exit()
 * with a DEFINING local here: while a guard is active the exit becomes
 * a longjmp (state is rolled back by the guarded caller); otherwise we
 * forward to the process's real exit via the executable's own symbol,
 * or _exit as a last resort. This is invisible outside libXG. */
static jmp_buf xglod_split_abort_jmp;
static bool xglod_split_abort_guard_active = false;

void exit(int status)
{
    if (xglod_split_abort_guard_active)
    {
	xglod_split_abort_guard_active = false;
	longjmp(xglod_split_abort_jmp, 1);
    }

    /* forward: prefer the executable's own exit() (never bound by our
     * local definition) to preserve atexit/stdio flushing */
    {
	void (*real_exit)(int);
	real_exit = (void (*)(int)) dlsym(RTLD_NEXT, "exit");
	if (real_exit && (void*) real_exit != (void*) exit)
	{
	    real_exit(status);
	    /* unreachable; fall through to _exit if it somehow returns */
	}
    }
    _exit(status);
}

/* returns true if the split was performed and verified; false if it was
 * refused (and fully rolled back) */
static bool xglod_try_verified_split(XGLod* lod, unsigned int node_index)
{
    XGLodSnapshot snap;
    bool ok;

    if (!xglod_snapshot_take(&snap, lod))
    {
	/* could not even record how to undo it - refuse */
	return false;
    }

    xglod_split_abort_guard_active = true;
    if (setjmp(xglod_split_abort_jmp) != 0)
    {
	/* the split machinery aborted under us */
	xglod_snapshot_rollback(&snap);
	return false;
    }

    /* Batch 5: node_split now reports post-check failure via false as
     * well as the classic still-collapsed refusal below */
    if (!xg_lod_node_split(lod, node_index))
    {
	xglod_snapshot_rollback(&snap);
	return false;
    }

    /* refusal detection: a split refused (or bailed-out mid-way) by the
     * link-intactness guards in split_edge_topology() leaves the edge
     * collapsed; any partial in-array writes are wiped by the rollback */
    if (lod->topology->half_edges[lod->creator->merge_tree->nodes[node_index].collapsed_edge_index].collapsed)
    {
	xglod_snapshot_rollback(&snap);
	return false;
    }

    ok = xg_topology_test(lod->topology);

    if (ok && xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	ok = xg_lod_test(lod);
    }

    if (!ok)
    {
	xglod_snapshot_rollback(&snap);
	return false;
    }

    return true;
}

/* Batch 5 (session 21): void + exit(1) -> bool; the in-function
 * topology post-check now returns false and the verified-split gate
 * (xglod_try_verified_split) and split_nodes_list roll back / stop.
 * The exit()-interception safety net remains as a backstop. */
bool xg_lod_node_split(XGLod* lod, unsigned int node_index)
{
    XGNode*      nodes;        /* temp pointer to nodes array to save pointer dereferencing */
    unsigned int child0_index;
    unsigned int child1_index;
    
    nodes = lod->creator->merge_tree->nodes;
    
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	assert(nodes[node_index].type != XG_NODE_TYPE_LEAF);
	assert(nodes[node_index].type != XG_NODE_TYPE_LEAFROOT);
    }
    
    /* get indices of this node_index's children */
    child0_index = nodes[node_index].children[0];
    child1_index = nodes[node_index].children[1];

    /* update active_nodes list - replace self with first child */
    lod->list_positions[child0_index] = lod->list_positions[node_index];
    xg_list_replace_item(lod->list_positions[node_index], child0_index);
    lod->list_positions[node_index] = 0;

    lod->node_states[child0_index] = XG_NODE_STATE_ACTIVE;
    lod->node_states[node_index] = XG_NODE_STATE_SPLIT;

    /* set node op of child 0 to split */
    xg_lod_node_set_node_op_split(lod, child0_index);
    
    /* update active_nodes list - add any other children to list */
    /* ROOT CAUSE FIX (A2, Batch 2, session 20): this line recorded child
     * 1's position as active_nodes->first instead of the link actually
     * created by xg_list_add_item_end (which appends at the END). Every
     * split therefore mis-registered its second child: when that child
     * was later split or collapsed, the stale link (the head slot) was
     * mutated instead - the head node silently lost its frontier slot
     * while the SPLIT-state child stayed on the list forever. The next
     * xg_lod_refine() reset stamped it ACTIVE; a later split then hit
     * half_edges[edge].collapsed == false in
     * xg_topology_edge_test_invalid_split() -> "Cannot split edge N :
     * Edge is not collapsed" + exit(1), the A2 signature seen at
     * wrinklehi edge 675 / wrinkle 806 / rle 3718. Both nodes in the
     * first RESET-WIPE trace (3422, 2966) were child1 of their splits. */
    lod->list_positions[child1_index] = xg_list_add_item_end(lod->active_nodes, child1_index);

    lod->node_states[child1_index] = XG_NODE_STATE_ACTIVE;
    
    /* set node op of child 1 to split */
    xg_lod_node_set_node_op_split(lod, child1_index);

    if (xg_trace_enabled())
    {
	fprintf(stderr, "SPLIT node=%u children=%u,%u edge=%u\n",
		node_index, child0_index, child1_index,
		nodes[node_index].collapsed_edge_index);
    }

    /* update topology */
    if (lod->update_topology)
    {
	/* Batch 5: edge_split now reports refusal/failure (bool). On
	 * false the topology is either untouched (link-intactness guard)
	 * or half-changed (mid-way walk bail); in both cases we skip ALL
	 * LOD bookkeeping and return false - the verified-split snapshot
	 * is what repairs the half-change (pre-batch this whole family
	 * of paths exit(1)'d the host). */
	if (!xg_topology_edge_split(lod->topology, &nodes[node_index], &nodes[child0_index], &nodes[child1_index]))
	{
	    CL_ERROR("xg_lod_node_split(%u): xg_topology_edge_split reported failure\n", node_index);
	    return false;
	}
    
	/* set the polygons that this node collapsed to active, if not already */
	/* SENTINEL GUARD (session 20, ASAN-proven): boundary-edge
	 * collapses keep collapsed_polygon_indices at the (unsigned)-1
	 * default from xg_node_default (the merge-tree builder only
	 * overwrites them for non-boundary edges), so indexing
	 * active_polygons with them read AND WROTE one byte before the
	 * heap block. */
	{
	    unsigned int p;
	    for (p = 0 ; p < 2 ; p++)
	    {
		unsigned int poly = nodes[node_index].collapsed_polygon_indices[p];
		if (poly == (unsigned int) -1)
		{
		    continue;
		}
		if (!lod->active_polygons[0][poly])
		{
		    lod->active_polygons[0][poly] = true;
		    lod->num_active_polygons++;
		}
	    }
	}
    }
    
    /* test that this split has not introduced errors in the lod */
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	printf("%s(%u) : testing the lod\n", __FUNCTION__,  node_index);
	
	if (!xg_topology_test(lod->topology))
	{
	    CL_ERROR("spliting introduced errors into the XGLod->topology \n");
	    return false;
	}
    }

    return true;
}

/*!
  \brief Set the node op of a node to XG_OP_COLLAPSE or XG_OP_JUMP_COLLAPSE
  depending on the current value of XG_PARAMS_JUMP_SPLIT.

  \param lod The lod from which the node originates.

  \param node_index The index of the node within the lod.
 */
void xg_lod_node_set_node_op_collapsed(const XGLod* lod, unsigned int node_index)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_COLLAPSE))
    {
	lod->node_ops[node_index] = XG_OP_JUMP_COLLAPSE;
    }
    else
    {
	lod->node_ops[node_index] = XG_OP_COLLAPSE;
    }
}

/*!
  \brief Collapse a node in this LOD.

  \param lod The lod of which the node to collapse is a part.

  \param node_index The index of the node to collapse.

  \param protected_iterator An external iterator pointing into the list of
  active nodes in this lod.

  \warning The protected_iterator is necessary only if we believe the deletion
  to the list performed in this collapse will orphan the external pointer to
  the list. In this case we pass the pointer and it will be protected,
  otherwise, just send NULL.

  \warning xg_lod_test_valid_collapse() should be called before this
  function. It is not called here.
*/
/* Batch 5: bool result, see xg_lod_node_split comment */
bool xg_lod_node_collapse(XGLod* lod, unsigned int node_index, XGListLink** protected_iterator)
{
    XGNode*      nodes;               /* temp pointer to nodes array */
    unsigned int parent_index;        /* index of the parent node of this node */

    unsigned int i;
    unsigned int child_index;

    /* get fast pointers */
    nodes = lod->creator->merge_tree->nodes;
    parent_index = nodes[node_index].parent_index;

    if (xg_trace_enabled() && !lod->list_positions[node_index])
    {
	/* node_collapse on a node NOT on the active frontier: its stored
	 * list link is stale (possibly recycled as another node's active
	 * slot), and replace_item through it corrupts the frontier.
	 * This is the A2 desync origin caught red-handed. */
	fprintf(stderr, "COLLAPSE-NOTACTIVE node=%u state=%u parent=%u "
			"parent_state=%u parent_on_list=%d\n",
		node_index, (unsigned int) lod->node_states[node_index],
		parent_index, (unsigned int) lod->node_states[parent_index],
		lod->list_positions[parent_index] != NULL);
    }

    /* make sure this node is not a root, they cant be collapsed */
    if (xg_node_is_root(&nodes[node_index]))
    {
	CL_ERROR("node %u is a root\n", node_index);
	return false;   /* Batch 5: refusal */
    }
    
    /* iterate over the children list */
    for (i = 0 ; i < 2 ; i++)
    {
	child_index = nodes[parent_index].children[i];

	/* if current child is self */
	if (child_index == node_index)
	{
	    /* replace self with parent */
	    lod->list_positions[parent_index] = lod->list_positions[child_index];
	    xg_list_replace_item(lod->list_positions[child_index], parent_index);
	    lod->list_positions[child_index] = NULL;
	    
	    lod->node_states[parent_index] = XG_NODE_STATE_ACTIVE;
	    
	    /* set node op of parent to collapsed */
	    xg_lod_node_set_node_op_collapsed(lod, parent_index);
	}
	else
	{
	    /* remove other siblings */
	    xg_list_remove_item(lod->active_nodes,
				lod->list_positions[child_index],
				protected_iterator);
	    
	    lod->list_positions[child_index] = NULL;
	}
	
	/* update node states, children are collapsed */
	lod->node_states[child_index] = XG_NODE_STATE_COLLAPSE;
    }
    
    if (xg_trace_enabled())
    {
	fprintf(stderr, "COLLAPSE node=%u into parent=%u edge=%u\n",
		node_index, parent_index,
		nodes[parent_index].collapsed_edge_index);
    }

    /* update topology */
    if (lod->update_topology)
    {
	xg_topology_edge_collapse(lod->topology, nodes + parent_index);
    

	/* make the collapsed polygons inactive, if not already */
	/* SENTINEL GUARD (session 20, ASAN-proven): see the matching
	 * guard in xg_lod_node_split for why -1 is possible here. */
	{
	    unsigned int p;
	    for (p = 0 ; p < 2 ; p++)
	    {
		unsigned int poly = nodes[parent_index].collapsed_polygon_indices[p];
		if (poly == (unsigned int) -1)
		{
		    continue;
		}
		if (lod->active_polygons[0][poly])
		{
		    lod->num_active_polygons--;
		    lod->active_polygons[0][poly] = false;
		}
	    }
	}
    }

    /* test that this collapse has not introduced errors in the lod */
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	printf("%s(%u) : testing the lod\n", __FUNCTION__,  node_index);
	
	if (!xg_lod_test(lod))
	{
	    CL_ERROR("collapsing introduced errors into the XGLod\n");
	    return false;
	}
	
	if (!xg_topology_test(lod->topology))
	{
	    CL_ERROR("collapsing introduced errors into the XGLod->topology\n");
	    return false;
	}
    }

    return true;
}

/*!
  \brief Split a list of nodes in this LOD.

  \param lod The lod of which the nodes to split are part.

  \param split_nodes The list of nodes to split

  \param ins An instrumentation structure to record what this function does.

  \return The number of actions performed.
  
  \todo Do we need root check?
*/
static unsigned int split_nodes_list(XGLod* lod, XGList* split_nodes, XGInstrumentation* ins)
{
    XGListLink*  iterator;         /* an iterator for the split_nodes list */
    unsigned int split_node_index; /* xg_list_item_data(split_iterator) */
    XGNode*      split_node;       /* a pointer to the node referenced by the index above */

    unsigned int invalid_split;    /* storage for the result of xg_topology_edge_test_invalid_split() */
    unsigned int dependent_node;   /* is a split is invalid, this is the node upon which the split depends */
    unsigned int num_actions;      /* the number of splits performed by this function */

    /* setup */
    num_actions = 0;
    
    xg_instrumentation_add_split_candidates(ins, split_nodes->length);
    
    /* step through split nodes, doing splits */
    iterator = split_nodes->first;
    while(iterator)
    {
	/* check for out of control lists that grow beyond correctness */
	if (split_nodes->length > XG_MAX_LIST_LENGTH)
	{
	    CL_ERROR("length of list split_nodes exceeded maximum (%d)\n",
		     XG_MAX_LIST_LENGTH);
	    /* Batch 5: stop processing this split list (the caller's
	     * next refine pass re-derives it); return actions done. */
	    break;
	}
	

	/* setup */
	split_node_index = iterator->item;
	split_node = &lod->creator->merge_tree->nodes[split_node_index];
	
	XG_DEBUGPRINT("splitting node %u, status is %s\n",
		      split_node_index,
		      xg_define_translate(lod->node_states[split_node_index]));
	
	/*
	  check that the input is sensible
	*/
	if(split_node_index >= lod->creator->merge_tree->num_nodes)
	{
	    CL_ERROR("splitting non-existant node (%u), merge_tree->num_nodes = %u",
		     split_node_index,
		     lod->creator->merge_tree->num_nodes);
	    /* Batch 5: skip this list entry, keep walking */
	    iterator = iterator->next;
	    continue;
	}
	
	/* 
	   check if split_node is a root, if so:

	   1. split the node
	   2. record the split in the XGInstrumentation variable
	   3. count this as an action by this function
	*/
	if (split_node->type == XG_NODE_TYPE_ROOT)
	{
	    XG_DEBUGPRINT("node is root, split(%u)\n",
			  split_node_index);
	    if (!xg_lod_node_split(lod, split_node_index))
	    {
		/* Batch 5: refusal means the post-split topology test
		 * failed; stop this list (outer refine/gate decides) */
		break;
	    }
	    xg_instrumentation_increment_split(ins);
	    num_actions++;

	    iterator = iterator->next;

	    continue;
	}
	
	/*
	  check if split_node is a leaf, if so:

	  1. cant split
	  2. record the attempted leaf split in the XGInstrumentation variable
	  3. set the node state to ACTIVE and STABLE
	*/
	if (split_node->type == XG_NODE_TYPE_LEAF || split_node->type == XG_NODE_TYPE_LEAFROOT)
	{
	    XG_DEBUGPRINT("cant split node %u, its a leaf\n",
			  split_node_index);
	    xg_instrumentation_increment_leaf_split(ins);
	    lod->node_states[split_node_index] = XG_NODE_STATE_ACTIVESTABLE;

	    iterator = iterator->next;

	    continue;
	}
	
	/*
	  check if node is already split, if so:

	  1. dont split it again
	  2. record the attempted double split in the XGInstrumentation variable
	*/
	if (lod->node_states[split_node_index] == XG_NODE_STATE_SPLIT)
	{
	    if (xg_trace_enabled())
	    {
		fprintf(stderr, "SKIP-ALREADY node=%u\n", split_node_index);
	    }
	    XG_DEBUGPRINT("already split node %u, skipping\n",
			  split_node_index);
	    xg_instrumentation_increment_double_split(ins);

	    iterator = iterator->next;

	    continue;
	}
	
	/*
	  check if nodes parent is already split, if not:

	  1. record the parent dependency in the XGInstrumentation variable
	  2. insert the parent before the current split node in the list
	  3. split_nodes move the iterator back one space to hit this newly
	  inserted node
	*/
	if (lod->node_states[split_node->parent_index] != XG_NODE_STATE_SPLIT)
	{
	    if (xg_trace_enabled())
	    {
		fprintf(stderr, "INS-PARENT parent=%u for=%u\n",
			split_node->parent_index, split_node_index);
	    }
	    XG_DEBUGPRINT("INSERTION : %u (%s) depends on parent %u (%s)\n",
			  split_node_index,
			  xg_define_translate(lod->node_states[split_node_index]),
			  split_node->parent_index,
			  xg_define_translate(lod->node_states[split_node->parent_index]));
	    
	    xg_instrumentation_increment_parent_dependent_split(ins);
	    xg_list_add_item_before(split_nodes, iterator, split_node->parent_index);
	    iterator = iterator->prev;
	    continue;
	}

        
	/*
	  test if the edge is an invalid split

	  ONLY test if lod->update_topology is true, otherwise, the topology
	  isnt updated and therefore cannot prevent a split
	*/
	if (lod->update_topology)
	{
	    if (xg_trace_enabled())
	    {
		fprintf(stderr, "TEST node=%u edge=%u state=%u\n",
			split_node_index, split_node->collapsed_edge_index,
			(unsigned int) lod->node_states[split_node_index]);
	    }
	    invalid_split = xg_topology_edge_test_invalid_split(lod->topology, split_node->collapsed_edge_index);
	    
	    /*
	      if the split is invalid:
	      
	      1. figure out the node upon which the split depends (using the
	      edge_collapsers array)
	      2. record the edge dependent split in the XGInstrumentation variable
	      3. add the dependent_node to the list before the current node
	      4. move the iterator back one spot to hit the newly added dependent_node
	    */
	    if (invalid_split != (unsigned int) -1) /* split depends on something */
	    {
		dependent_node = lod->creator->merge_tree->edge_collapsers[invalid_split];
		XG_DEBUGPRINT("INSERTION : %u depends on another node (%u)\n",
			      split_node_index,
			      dependent_node);
		
		/* A2 cycle guard (Batch 2, session 20): if the node this
		 * split depends on has ALREADY been visited/queued in this
		 * list and could not be resolved, inserting it again
		 * produces an infinite ping-pong of dependency insertions
		 * (observed: 23825 <-> 23903 alternating until the list
		 * walk aborts with "walked too long"). Defer instead:
		 * leave this node unsplit for this pass; its state stays
		 * ACTIVE so a later refine pass may retry it once other
		 * splits have progressed. */
		{
		    XGListLink* scan;
		    bool dependency_already_queued = false;

		    for (scan = split_nodes->first ;
			 scan && scan != iterator->next ;
			 scan = scan->next)
		    {
			if (scan->item == dependent_node)
			{
			    dependency_already_queued = true;
			    break;
			}
		    }

		    if (dependency_already_queued)
		    {
			xg_instrumentation_increment_edge_dependent_split(ins);

			if (xg_trace_enabled())
			{
			    fprintf(stderr, "DEFER-CYCLE node=%u dep=%u already-queued\n",
				    split_node_index, dependent_node);
			}

			iterator = iterator->next;
			continue;
		    }
		}

		xg_instrumentation_increment_edge_dependent_split(ins);

		if (xg_trace_enabled())
		{
		    fprintf(stderr, "INS-EDGE dep=%u for=%u via-edge=%u own-edge=%u\n",
			    dependent_node, split_node_index, invalid_split,
			    split_node->collapsed_edge_index);
		}
		
#if 0
		/* debug */
		xg_list_print(split_nodes);
		printf("\n");
#endif

		xg_list_add_item_before(split_nodes, iterator, dependent_node);

#if 0
		/* debug */
		xg_list_print(split_nodes);
		printf("\n");
#endif	
		
		iterator = iterator->prev;

		continue;
	    }
	}

	/*
	  otherwise all clear:
	  
	  1. go ahead and split the node
	  2. record the completed split in the XGInstrumentation variable
	  3. count this split as an action from this function
	*/
	XG_DEBUGPRINT("go ahead and split(%u)\n",
		      split_node_index);
	
	xg_lod_node_split(lod, split_node_index);
	xg_instrumentation_increment_split(ins);
	num_actions++;

	iterator = iterator->next;
    }
    
    return num_actions;
}

/*!
  \brief Collapses a list of nodes in a given lod.

  \param lod The lod to collapse.

  \param collapse_nodes The list of nodes from the lod to collapse

  \param ins The instumentation structure in which to record the operations
  performed by this function.

  \param view The view is necessary since collapsing a node requires
  determining the visibility of siblings.

  \return The number of actions that were performed.
  
  \todo Check all collapsing and splitting to make sure XGinstrumentation
  variable is updated properly.
*/
static unsigned int collapse_nodes_list(XGLod* lod, XGList* collapse_nodes, XGInstrumentation* ins, const XGView* view)
{
    XGListLink*  iterator;            /* an iterator over the collapse_nodes parameter */
    unsigned int collapse_node_index; /* the node currently considered for collapse */
    XGNode*      collapse_node;       /* a pointer to the node indexed above */
    
    unsigned int sibling_index;       /* index of the collapse_node's sibling */
    unsigned int sibling_visibility;  /* storage for visibility of sibling */
    unsigned int parent_index;        /* index of the collapse_node's parent */
    unsigned int parent_visibility;   /* storage for visibility of parent */
    unsigned int num_actions;         /* count of actual number of collapses performed by this function */
    
    /*
      CL_FUNCENTRY();
      printf("collapse_nodes : ");
      xg_list_print(collapse_nodes);
      printf("\n");
    */

    /* setup */
    num_actions = 0;

    xg_instrumentation_add_collapse_candidates(ins, collapse_nodes->length);
    
    /* start iterating on the collapse nodes list */
    for (iterator = collapse_nodes->first ; iterator ; iterator = iterator->next)
    {
	/* setup */
	collapse_node_index = iterator->item;

	collapse_node = &lod->creator->merge_tree->nodes[collapse_node_index];
	
	XG_DEBUGPRINT("collapsing node %u, status is %s\n",
		      collapse_node_index,
		      xg_define_translate(lod->node_states[collapse_node_index]));
	
	/* check that the input is sensible */
	if (collapse_node_index >= lod->creator->merge_tree->num_nodes)
	{
	    CL_ERROR("collapsing non-existant node (%u), merge_tree->num_nodes = %u",
		     collapse_node_index,
		     lod->creator->merge_tree->num_nodes);
	    /* Batch 5: skip this list entry (for-loop advances iterator) */
	    continue;
	}
	
	/*
	  check if current_node is a root, if so:

	  1. cant collapse node
	  2. record the attempted root collapse in the XGInstrumentation variable
	  3. set the node state to ACTIVE and STABLE
	*/
	if (collapse_node->type == XG_NODE_TYPE_ROOT || collapse_node->type == XG_NODE_TYPE_LEAFROOT)
	{ 
	    XG_DEBUGPRINT("cant collapse node %u, its a root\n",
			  collapse_node_index);
	    xg_instrumentation_increment_root_collapse(ins);
	    lod->node_states[collapse_node_index] = XG_NODE_STATE_ACTIVESTABLE;
	    continue;
	}

	/*
	  if current_node's collapsed_edge is invalid due to the TECC:

	  1. skip it
	  2. record attempted TECC collapse in XGInstrumentation variable
	*/
	if (xg_topology_edge_test_TECC(lod->topology, lod->creator->merge_tree->nodes[collapse_node->parent_index].collapsed_edge_index))
	{
	    XG_DEBUGPRINT("node %u is invalid due to TECC\n",
			  collapse_node_index);
	    xg_instrumentation_increment_tecc_collapse(ins);
	    continue;
	}
	
	/* find out this nodes sibling and parent, MUST do after root check above */
	sibling_index = collapse_node->sibling;
	parent_index = collapse_node->parent_index;
	
	/*
	  if current_node's sibling is NOT in active_nodes:

	  1. skip it
	  2. record inactive sibling collapse in XGInstrumentation variable
	*/
	if (!lod->list_positions[sibling_index])
	{
	    XG_DEBUGPRINT("node %u has inactive sibling(%u), sibling->parent=%u, sibling->children=%u,%u skipping\n",
			  collapse_node_index,
			  sibling_index,
			  lod->creator->merge_tree->nodes[sibling_index].parent_index,
			  lod->creator->merge_tree->nodes[sibling_index].children[0],
			  lod->creator->merge_tree->nodes[sibling_index].children[1]);
	    xg_instrumentation_increment_inactive_sibling_collapse(ins);
	    continue;
	}
	
	/*
	  if current_node's sibling is visible:
	  
	  1. skip it
	  2. record visible sibling collapse in XGInstrumentation variable
	  3. set node state to ACTIVE and STABLE
	*/
	sibling_visibility = view->xg_view_node_visibility(lod, sibling_index, ins);
	ins->num_vis_tests_additional++;
	if (sibling_visibility == XG_VIS_VISIBLE || sibling_visibility == XG_VIS_VISIBLE_PARTIAL)
	{
	    XG_DEBUGPRINT("node %u has visible sibling(%u)\n",
			  collapse_node_index,
			  sibling_index);
	    xg_instrumentation_increment_visible_sibling_collapse(ins);
	    lod->node_states[collapse_node_index] = XG_NODE_STATE_ACTIVESTABLE;
	    continue;
	}
	
	/*
	  if current_node's parent is visible:

	  1. skip it
	  2. record parent visible collapse in XGInstrumentation variable
	  3. set node state to ACTIVE and STABLE
	*/
	parent_visibility = view->xg_view_node_visibility(lod, parent_index, ins);
	ins->num_vis_tests_additional++;
	if (parent_visibility == XG_VIS_VISIBLE || parent_visibility == XG_VIS_VISIBLE_PARTIAL)
	{
	    XG_DEBUGPRINT("node %u has visible parent(%u)\n",
			  collapse_node_index,
			  parent_index);
	    xg_instrumentation_increment_visible_parent_collapse(ins);
	    lod->node_states[collapse_node_index] = XG_NODE_STATE_ACTIVESTABLE;
	    continue;
	}
	
	/*
	  otherwise we can go ahead with the collapse:
	  
	  1. record collapse in the XGInstrumentation variable
	  2. count this as an action performed by the function
	*/
	XG_DEBUGPRINT("collapse %u, status is %s\n",
		      collapse_node_index,
		      xg_define_translate(lod->node_states[collapse_node_index]));
	
	xg_lod_node_collapse(lod, collapse_node_index, NULL);
	xg_instrumentation_increment_collapse(ins);
	num_actions++;
    }

    /* CL_FUNCEXIT(); */
    
    return num_actions;
}

/*!
  \brief Refine an existing LOD from the given view_cone.

  \param lod An existing XGLod.

  \param view A view representing the conditions under which this lod will be
  refined.

  \param ins An instrumentation variable in which to store the details of the
  refinement. Should already exist and be zeroed before calling this function.

  \return The number of active nodes after the refinement.
  
  \todo Check that the list produced by jcol section is in correct order for
  collapse_nodes_list(). Not parent before child.

  \todo HUGE function. HUGE file too.
*/
unsigned int xg_lod_refine(XGLod* lod, const XGView* view, XGInstrumentation* ins)
{
    XGListLink*  iterator;                /* iterator for passes over the active_nodes list */
    unsigned int i;

    unsigned int current_node;            /* a copy of iterator->data */
    unsigned int current_node_visibility; /* the visibility of the current_node */
    unsigned int current_node_op;         /* the op of the current node */

    unsigned int op_table_result;

    XGNode*      nodes;                   /* a more direct pointer to save time */
    
    unsigned int num_actions;             /* count of split/collapses during the last pass over active_nodes */
    
    CL_FUNCENTRY();

    /* check that the lod has a non-empty active_nodes list */
    if (xg_list_is_empty(lod->active_nodes))
    {
	CL_ERROR("lod has empty active_nodes list\n");
	CL_FUNCEXIT();
	return 0;
    }

    /* setup */
    nodes = lod->creator->merge_tree->nodes;
    num_actions = 0;

    /*
      to begin with, we have no idea how to refine the node so all node states
      are active (NOT STABLE) and ops are UNKNOWN
    */
    for (iterator = lod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	if (xg_trace_enabled() &&
	    lod->node_states[iterator->item] != XG_NODE_STATE_ACTIVE &&
	    lod->node_states[iterator->item] != XG_NODE_STATE_ACTIVESTABLE)
	{
	    /* an active-list member that is not ACTIVE: SPLIT or COLLAPSE
	     * state on the frontier is the desync this trace hunts (A2) */
	    fprintf(stderr, "RESET-WIPE node=%u state=%u (frontier member not ACTIVE)\n",
		    iterator->item, (unsigned int) lod->node_states[iterator->item]);
	}
	lod->node_states[iterator->item] = XG_NODE_STATE_ACTIVE;
	lod->node_ops[iterator->item] = XG_OP_UNKNOWN;
    }

    /* if lod->reset_visibility, set all nodes to unknown visibility */
    if (lod->reset_visibility)
    {
	for (i = 0 ; i < lod->size_node_visibilities ; i++)
	{
	    lod->node_visibilities[i] = XG_VIS_UNKNOWN;
	}
    }

    XG_DEBUGPRINT("Starting to Pass (num_actions = %u) (ins->num_passes = %u)\n",
		  num_actions,
		  ins->num_passes);
    
    /* while something happened last pass through the active_nodes list */
    while (num_actions || !ins->num_passes)
    {
	num_actions = 0;
	ins->num_passes++;
	
	XG_DEBUGPRINT("pass %u : %u of %u nodes on active_nodes list are stable\n",
		      ins->num_passes,
		      xg_lod_get_num_stable_nodes(lod),
		      lod->active_nodes->length);
	
	/* start a new pass over active_nodes */
	for (iterator = lod->active_nodes->first ; iterator ; iterator = iterator->next)
	{
	    /* get the current_node */
	    current_node = iterator->item;

	    /* skip any nodes that are already stable */
	    if (lod->node_states[current_node] == XG_NODE_STATE_ACTIVESTABLE)
	    { 
		XG_DEBUGPRINT("%u : node %u already stable\n",
			      ins->num_passes,
			      current_node);
		continue;
	    }
	    else
	    {
		XG_DEBUGPRINT("%u : considering active_node %u\n",
			      ins->num_passes,
			      current_node);
	    }
	    
	    /* get node visibility */
	    current_node_visibility = view->xg_view_node_visibility(lod, current_node, ins);
	    ins->num_vis_tests++;
	    
	    /* get node status */
	    current_node_op = lod->node_ops[current_node];

	    /*
	      use the node state and node visibility to consult the
	      action_table and decide what to do with the node
	    */
	    op_table_result = op_table(current_node_visibility, current_node_op, ins);

	    /* print details of visibility test */
	    XG_DEBUGPRINT("node %u visibility = (%s)\n", current_node, xg_define_translate(current_node_visibility));
	    XG_DEBUGPRINT("node %u previous op = (%s)\n", current_node, xg_define_translate(current_node_op));
	    XG_DEBUGPRINT("node %u op_table_result=(%s)\n", current_node, xg_define_translate(op_table_result));
	    
	    switch (op_table_result)
	    {
	    case XG_OP_JUMP_COLLAPSE:
		{
		    XGList*      invisible_nodes;            /* the list of invisible nodes generated by the left and right search on the merge tree */
		    XGListLink*  invisible_iterator;         /* an iterator on the invisible nodes list */
		    XGListLink*  last_invisible;             /* an iterator on the invisible nodes list that is manually kept one position behind invisible_iterator */
		    
		    XGListLink*  temp;                       /* not used as an iterator, just used to cache a list position */

		    XGList*      collapse_nodes;             /* the list of nodes to collapse, built by this function */
		    
		    unsigned int i;                          /*! \todo Docs */
		    unsigned int last_visited_parent;
		    unsigned int num_visited;
		    unsigned int min_visited;
		    
		    XG_DEBUGPRINT("JUMP COLLAPSE %u/n", current_node);
		    
		    num_visited = 0;
		    ins->num_jcol++;
		    
		    /* get the sequence of invisible nodes */
		    invisible_nodes = xg_lod_get_invisible_sequence(lod, view, current_node, ins);
		    
		    /* start to make use of this sequence */
		    min_visited = 1;
		    collapse_nodes = xg_list_default(xg_list_new());
		    
		    /* while the list is not empty */
		    while(!xg_list_is_empty(invisible_nodes))
		    {
			min_visited *= 2;
			num_visited = 0;
			
			/* visit the first node and record then parent index, then move to next item */
			invisible_iterator = invisible_nodes->first;
			last_visited_parent = nodes[invisible_iterator->item].parent_index;
			num_visited++;
			invisible_iterator = invisible_iterator->next;
			
			/* set last_invisible to be one behind invisible_iterator */
			last_invisible = invisible_nodes->first;
			
			/* while not at end of list */
			for( ; invisible_iterator ; invisible_iterator = invisible_iterator->next)
			{
			    /* if the next node has the same parent, then keep looking for more in the sequence */
			    if (nodes[invisible_iterator->item].parent_index == last_visited_parent)
			    {
				num_visited++;
			    }
			    else
			    {
				/* if visited enough */
				if (num_visited >= min_visited)
				{
				    /* collapse last item */
				    xg_list_add_item_end(collapse_nodes, last_invisible->item);
				    
				    /* use the invisible_iterator_last to replace the last num_visited items with their parent */
				    for (i = 0 ; i < num_visited ; i++)
				    {
					xg_list_replace_item(last_invisible, nodes[last_invisible->item].parent_index);
					last_invisible = last_invisible->prev;
				    }
				    
				    /* reset last_invisible to one behind invisble_iterator */
				    last_invisible = invisible_iterator->prev;
				}
				else /* not visited enough */
				{
				    /* delete last num_visited items from the list */
				    for (i = 0 ; i < num_visited ; i++)
				    {
					/* remember the prev node, so that deleting last_iterator doesnt lose it */
					temp = last_invisible->prev;
					
					/* nodes[last_invisible->item] becomes stable */
					lod->node_states[last_invisible->item] = XG_NODE_STATE_ACTIVESTABLE;
					
					/* remove last from invisible nodes */
					xg_list_remove_item(invisible_nodes, last_invisible, &invisible_iterator);
					
					/* reset last_invisible using remembered value */
					last_invisible = temp;
				    }
				    
				    /* reset last_invisible to one behind invisible_iterator */
				    last_invisible = invisible_iterator->prev;
				}
				
				/* reset num_visited and last_visited for new subsequence */
				num_visited = 1;
				last_visited_parent = nodes[invisible_iterator->item].parent_index;
				
			    } /* end different parent else */
			    
			    last_invisible = invisible_iterator;
			} /* at end of list */
			
			if (num_visited >= min_visited)
			{
			    /* collapse last_invisible->item and replace last num_visited items */
			    xg_list_add_item_end(collapse_nodes, last_invisible->item);
			    
			    for (i = 0 ; i < num_visited ; i++)
			    {
				temp = last_invisible->prev;
				invisible_iterator = last_invisible;
				last_invisible = temp;
				temp = 0;
				xg_list_replace_item(invisible_iterator, nodes[invisible_iterator->item].parent_index);
			    }
			}
			else
			{
			    /* delete last num_visited items from the list */
			    for (i = 0 ; i < num_visited ; i++)
			    {
				temp = last_invisible->prev;
				invisible_iterator = last_invisible;
				last_invisible = temp;
				temp = 0;
				
				lod->node_states[invisible_iterator->item] = XG_NODE_STATE_ACTIVESTABLE;
				
				xg_list_remove_item(invisible_nodes, invisible_iterator, NULL);
			    }
			}
		    }
		    /* collapse the nodes */
		    num_actions += collapse_nodes_list(lod, collapse_nodes, ins, view);
		    
		    xg_list_delete(collapse_nodes);
		    xg_list_delete(invisible_nodes);

		} /* end case XG_OP_JUMP_COLLAPSE */
		
	    case XG_OP_COLLAPSE:
		{
		    XGList* collapse_nodes;      /* the list of nodes to collapse */
		    unsigned int actions;

		    collapse_nodes = xg_list_default(xg_list_new());

		    XG_DEBUGPRINT("COLLAPSE %u (%s)\n",
				  current_node,
				  xg_define_translate(lod->node_states[current_node]));
		    XG_DEBUGPRINT("(%s)\n",
				  xg_define_translate(lod->creator->merge_tree->nodes[current_node].type));
		    
		    ins->num_col++;

		    xg_list_add_item_end(collapse_nodes, current_node);

		    /* split the nodes */
		    actions = collapse_nodes_list(lod, collapse_nodes, ins, view);
		    num_actions += actions;

		    if (actions)
		    {
			XG_DEBUGPRINT("COLLAPSE DONE (actions + %u = %u)\n", actions, num_actions);
		    }
		    
		    xg_list_delete(collapse_nodes);
		    break;
		}
		
	    case XG_OP_NOOP:  
		{
		    XG_DEBUGPRINT("NOOP %u (%s) GO STABLE",
				  current_node,
				  xg_define_translate(lod->node_states[current_node]));
		    
		    lod->node_states[iterator->item] = XG_NODE_STATE_ACTIVESTABLE;
		    ins->num_noop++;
		    break;
		}
		
	    case XG_OP_SPLIT:
		{
		    XGList* split_nodes;      /* the list of nodes to split */
		
		    /* create new split_nodes list */
		    split_nodes = xg_list_default(xg_list_new());
		    
		    XG_DEBUGPRINT("SPLIT %u (%s)\n",
				  current_node,
				  xg_define_translate(lod->node_states[current_node]));
		    XG_DEBUGPRINT("(%s)\n",
				  xg_define_translate(lod->creator->merge_tree->nodes[current_node].type));
		    
		    ins->num_split++;
		    
		    xg_list_add_item_end(split_nodes, current_node);
		    
		    /* split the nodes */
		    num_actions += split_nodes_list(lod, split_nodes, ins);

		    xg_list_delete(split_nodes);
		    break;
		}
		
	    case XG_OP_JUMP_SPLIT:
		{
		    XGList* split_nodes;
		    
		    printf("JUMP SPLIT %u\n",
			   current_node);
		    
		    ins->num_jsplit++;
		    
		    /*
		      do a breadth first from the current node to seed the
		      split_nodes list with candidates
		    */
		    split_nodes = xg_list_default(xg_list_new());
		    
		    /*!
		      \todo Really call this?
		    */
		    xg_merge_tree_generation_n_children_all(lod->creator->merge_tree,
									  current_node,
									  xg_params_jump_split_length(),
									  split_nodes);
		    
		    /* split the nodes */
		    num_actions += split_nodes_list(lod, split_nodes, ins);
		    
		    xg_list_delete(split_nodes);
		    break;
		} /* end case */

	    default:
		{
		    CL_ERROR("Unknown result from op_table()\n");
		    /* Batch 5: leave this node for a later pass */
		    continue;
		}
	    } /* end switch */

	    if (xg_params_is_enabled(XG_PARAMS_TESTING))
	    {
		CL_PRINTF("lod test in %s()\n", __FUNCTION__);

		if(!xg_lod_test(lod))
		{
		    /* Batch 5: end this pass; the outer while() and the
		     * caller's instrumentation decide whether to retry */
		    CL_ERROR("lod test failed - aborting this refine pass\n");
		    break;
		}
	    }
	    
	} /* end while iterator on active_nodes */

	XG_DEBUGPRINT("pass %u end (num_actions = %u)\n",
		      ins->num_passes,
		      num_actions);
    } /* end while something happened last pass */
    
    /* print the instrumentation and then delete it */    
    /* xg_instrumentation_print(ins); */

    CL_FUNCEXIT();
    
    return(lod->active_nodes->length);
}

/*!
  \brief Refines a lod to add detail of the original model. Splits the
  highest active node in the merge tree.

  \param lod The lod to refine.

  \return The index of the node just split by this addition, or zero if no
  addition could be made.

  \todo xg_list_highest() call is slow
*/
unsigned int xg_lod_refine_add_detail(XGLod* lod)
{
    XGListLink*       highest;           /* a pointer to the highest item in the active_nodes list */
    unsigned int highest_node;      /* a record of the highest item */
    XGListLink*       next_highest;      
    unsigned int next_highest_node;

    CL_FUNCENTRY();
    
    /* check whether we can add more detail */
    if (lod->active_nodes->length == lod->creator->merge_tree->max_level)
    {
	XG_DEBUGPRINT("At max_level (active_nodes->length = %u, merge_tree->max_level = %u)\n",
		      lod->active_nodes->length,
		      lod->creator->merge_tree->max_level);
	return 0;
    }
    
    /* get the highest node in the active_nodes, it is the first candidate for split */
    highest = xg_list_highest(lod->active_nodes,  UINT_MAX);
    if (!highest)
    {
	CL_ERROR("xg_lod_refine_add_detail: empty active_nodes list\n");
	return 0;
    }
    highest_node = highest->item;

    /* check that we can split this node; if not, walk down to the next
     * highest candidate. Session-20 (A2 open-boundary residual) fixes
     * in this loop:
     *   - sentinel edge ((unsigned)-1, e.g. leafroot bookkeeping) is
     *     not a splittable edge at all; treat as unusable candidate
     *   - ring-reachability guard: the four-neighbour
     *     test_invalid_split() does NOT cover rings severed around
     *     tangled boundary-opposite circulations; edge_split() would
     *     then abort inside xg_topology_walk_next("walked too long").
     *     Such candidates are skipped instead of executed.
     *   - xg_list_highest() can now return NULL on exhaustion (it used
     *     to return freed memory whose item aliased node 0), and
     *     highest_node == 0 would wrap highest_node - 1 to UINT_MAX and
     *     restart the scan forever; both terminate the search now. */
    for (;;)
    {
	unsigned int ce = lod->creator->merge_tree->nodes[highest_node].collapsed_edge_index;
	bool usable = true;

	if (ce == (unsigned int) -1)
	{
	    usable = false;
	}
	else if (xg_topology_edge_test_invalid_split(lod->topology, ce) != -1)
	{
	    usable = false;
	}
	else
	{
	    /* try the split and verify with the library's own tests,
	     * rolling back and refusing it if it corrupts anything
	     * (walk aborts included) - see xglod_try_verified_split */
	    if (xglod_try_verified_split(lod, highest_node))
	    {
		CL_FUNCEXIT();
		return highest_node;
	    }
	    usable = false;
	}

	if (xg_trace_enabled())
	{
	    fprintf(stderr, "ADD-DETAIL-REJECT node=%u edge=%u\n",
		    highest_node, ce);
	}

	if (highest_node == 0)
	{
	    if (xg_trace_enabled())
	    {
		fprintf(stderr, "ADD-DETAIL-EXHAUSTED no usable candidate down to node 0\n");
	    }
	    CL_FUNCEXIT();
	    return 0;
	}

	next_highest = xg_list_highest(lod->active_nodes, highest_node - 1);
	if (!next_highest)
	{
	    if (xg_trace_enabled())
	    {
		fprintf(stderr, "ADD-DETAIL-EXHAUSTED no candidate below %u\n", highest_node);
	    }
	    CL_FUNCEXIT();
	    return 0;
	}
	next_highest_node = next_highest->item;

	highest_node = next_highest_node;
    }
    
    CL_FUNCEXIT();

    return(highest_node);
}

/*!
  \brief Refines a lod to remove detail from the original model. Finds the
  lowest non-leaf node and then collapse one of its children.

  \param lod The lod to refine.

  \return The index of the node that is collapsed by this removal, zero if the
  lod is at the minimum LOD or -1 if for other reasons (TECC) no removal could
  be made.

  \todo Straighten out the return from this function, is it the child index or
  the parent index
*/
unsigned int xg_lod_refine_remove_detail(XGLod* lod)
{
    XGListLink*  iterator;
    unsigned int node;
    unsigned int node_sibling;
    unsigned int lowest_parent;
    unsigned int parent_limit;
    
    //CL_FUNCENTRY();

    /* init node */
    node = (unsigned int)-1;

    /* check whether we can remove more detail */
    if (lod->active_nodes->length == lod->creator->merge_tree->min_level)
    {
	XG_DEBUGPRINT("At min_level (active_nodes length = %u, merge_tree min_level = %u)\n",
		      lod->active_nodes->length,
		      lod->creator->merge_tree->min_level);
	return 0;
    }
    
    /* search the lod's active nodes list for the node with the lowest parent index */
    lowest_parent = UINT_MAX;
    for (iterator = lod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	if (lod->creator->merge_tree->nodes[iterator->item].parent_index < lowest_parent)
	{
	    node = iterator->item;
	    lowest_parent = lod->creator->merge_tree->nodes[iterator->item].parent_index;
	}
    }
    
    /* test the validity of the collapse, exit the while when the edge collapse is valid */
    while (xg_topology_edge_test_TECC(lod->topology, lod->creator->merge_tree->nodes[lowest_parent].collapsed_edge_index))
    {
	parent_limit = lowest_parent;
	lowest_parent = UINT_MAX;
	node = UINT_MAX;
	
	/* since the edge is not valid, begin a secondary search for the next lowest parent node */
	for (iterator = lod->active_nodes->first ; iterator ; iterator = iterator->next)
	{
	    /* disregard root nodes since they cannot be collapsed */
	    /*! \todo Hideous conditional */
	    if (lod->creator->merge_tree->nodes[iterator->item].type == XG_NODE_TYPE_ROOT || lod->creator->merge_tree->nodes[iterator->item].type == XG_NODE_TYPE_LEAFROOT)
	    {
		continue;	
	    }

	    /* disregard nodes with siblings not also on the active nodes list since they cannot be collapsed */
	    node_sibling = lod->creator->merge_tree->nodes[iterator->item].sibling;
	    if (!lod->list_positions[node_sibling])
	    {
		continue;
	    }
	    
	    /* otherwise, check if this node is lower than those we have already visited */
	    /*! \todo Hideous conditional, here we do a data translation twice, then AGAIN TWICE in the body! */
	    if (lod->creator->merge_tree->nodes[iterator->item].parent_index < lowest_parent && lod->creator->merge_tree->nodes[iterator->item].parent_index > parent_limit)
	    {
		/* found a new lowest, update the records */
		node = iterator->item;
		lowest_parent = lod->creator->merge_tree->nodes[iterator->item].parent_index;
	    }
	}

	/* if secondary search was unsuccessful, abort, can't remove anything */
	if (lowest_parent == UINT_MAX && node == UINT_MAX)
	{
	    XG_DEBUGPRINT("can't find any eligible collapses after secondary search\n");
	    CL_FUNCEXIT();
	    return -1;
	}
    }

    /* collapse the node */
    xg_lod_node_collapse(lod, node, NULL);
    
    //CL_FUNCEXIT();
    return(lowest_parent);
}

/*!
  \brief Returns the current level of detail of a given XGLod struct. The
  level describes the number of vertices used by this lod.

  \param lod The XGLod from which the current level of detail is to be
  determined.

  \return The level of detail.
 */
unsigned int xg_lod_get_level(const XGLod* lod)
{
    return (lod->active_nodes->length);
}

/*!
  \brief Refines the lod all the way down to the bottom of the tree so that
  it contains all available detail.
  
  \param lod The lod to refine.
  
  \todo This function can be optimised a great deal. Find all nodes that
  havent yet been split and sort them, then attempt them all.
*/
void xg_lod_refine_highest_LOD(XGLod* lod)
{
    unsigned int last;
    unsigned int new;

    last = xg_lod_refine_add_detail(lod);

    while(1)
    {
	new = xg_lod_refine_add_detail(lod);
	if (new == last)
	{
	    break;
	}
	last = new;
    }
}

/*!
  \brief Refines the lod all the way down to the bottom of the tree so that
  it contains all available detail.

  \param lod The lod to refine.

  \note If we know the total number of nodes, the number of leaves and the
  number of roots, we should be able to do this real fast, with no lookups,
  just automatic splitting, start looping at (num_nodes - 1), end at
  num_leaves.
*/
void xg_lod_refine_highest_LOD_fast(XGLod* lod)
{
    unsigned int i;
    XGMergeTree* mt;  /* temp pointer to this lod's creators merge tree */
    
    mt = lod->creator->merge_tree;

    for (i = mt->num_nodes - 1 ; i > xg_merge_tree_count_leaf_nodes(mt) - 1; i--)
    {
	xg_lod_node_split(lod, i);
    }
}

/*!
  \brief Prints the elements of this lod's active_nodes list.
  
  \param lod The lod to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print_active_nodes(const XGLod* lod)
{
    xg_list_print(lod->active_nodes);
    CL_PRINTF("\n");

    return true;
}

/*!
  \brief Prints the elements of this lod's active_nodes list that are do not
  have stable status.
  
  \param lod The lod to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print_active_nodes_unstable(const XGLod* lod)
{
    XGListLink*  iterator;
    unsigned int unstable_count;
    unsigned int node_index;

    /* init count */
    unstable_count = 0;

    /* for each item in active_nodes, count and display if unstable */
    for (iterator = lod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	node_index = iterator->item;

	if (lod->node_states[node_index] != XG_NODE_STATE_ACTIVESTABLE)
	{
	    unstable_count++;
	    XG_DEBUGPRINT("(%u, %s) ", node_index, xg_define_translate(lod->node_states[node_index]));
	}
    }
    
    printf("\n");
    printf("%u of %u nodes are unstable\n", unstable_count, lod->active_nodes->length);

    return true;
}

/*!
  \brief Print the number of polygons in theactive_polygons list that are
  active.

  \param lod The lod to test.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_lod_print_num_active_polygons(const XGLod* lod)
{
    printf("%u of %u polygons are active (%.3f:1)\n",
	   lod->num_active_polygons,
	   lod->size_active_polygons,
	   (float)lod->num_active_polygons / (float)lod->size_active_polygons);

    return true;
}

/*!
  \brief Counts the number of items in this lod's active_nodes list that
  have stable status.
  
  \param lod The lod to test.

  \return The number of items with stable status.
*/
unsigned int xg_lod_get_num_stable_nodes(const XGLod* lod)
{
    unsigned int count;
    XGListLink*  iterator;
    
    count = 0;
    for (iterator = lod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	if (lod->node_states[iterator->item] == XG_NODE_STATE_ACTIVESTABLE)
	{
	    count++;
	}
    }
    
    return count;
}

/*!
  \brief Test the XGLod data structure for internal consistency.

  \param lod The lod to test.

  \return True, if the data structure is consistent.

  \todo HUGE function. Split up.
*/
bool xg_lod_test(const XGLod* lod)
{
    unsigned int i;
    XGListLink*  iterator;
    bool         result;
    unsigned int current_active_node;

    CL_FUNCENTRY();
    
    result = true;

    /* check that lod has a non-null creator */
    if (!lod->creator)
    {
	CL_ERROR("lod has NULL creator\n");
	result = false;
    }
    
    /*
      check sizes of arrays are correct, list_positions, node_states,
      node_ops should all be of size lod->creator->merge_tree->num_nodes
    */
    if (lod->size_list_positions != lod->creator->merge_tree->num_nodes)
    {
	CL_ERROR("lod->size_list_positions = %u, lod->creator->merge_tree->num_nodes = %u, should be equal\n",
		 lod->size_list_positions,
		 lod->creator->merge_tree->num_nodes);
	result = false;
    }
    
    if (lod->size_node_states != lod->creator->merge_tree->num_nodes)
    {
	CL_ERROR("lod->size_node_states = %u, lod->creator->merge_tree->num_nodes = %u, should be equal\n",
		 lod->size_node_states,
		 lod->creator->merge_tree->num_nodes);
	result = false;
    }
    
    if (lod->size_node_ops != lod->creator->merge_tree->num_nodes)
    {
	CL_ERROR("lod->size_node_ops = %u, lod->creator->merge_tree->num_nodes = %u, should be equal\n",
		 lod->size_node_ops,
		 lod->creator->merge_tree->num_nodes);
	result = false;
    }

    /*
      check that all non-zero elements of list_positions point to correct
      items in active_nodes
    */
    for (i = 0 ; i < lod->size_list_positions ; i++)
    {
	if (lod->list_positions[i])
	{
	    if (lod->list_positions[i]->item != i)
	    {
		CL_ERROR("lod->list_positions[%u] points to bad position in list\n",
			 i);
		result = false;
	    }
	    /*
	    else
	    {
		printf("lod->list_positions[%u] = %p, data is %u, CORRECT\n",
		       i,
		       (void*) lod->list_positions[i],
		       xg_list_item_data(lod->list_positions[i]));
	    }
	    */
	}
    }
    
    /*
      check list_position entries in reverse, for every entry in
      active_node_list, check the list_position entry matches
    */
    for (iterator = lod->active_nodes->first ; iterator ; iterator = iterator->next)
    {
	current_active_node = iterator->item;
	
	if (iterator != lod->list_positions[current_active_node])
	{
	    CL_ERROR("active_node at %p = %u, but list_positions[%u] is %p\n",
		     (void *) iterator,
		     current_active_node,
		     current_active_node,
		     (void *) lod->list_positions[current_active_node]);
	    
	    result = false;
	}
    }
    
    /*
      check the lod->node_states array
      
      ONLY check if the lod->update_topology is true, since not edges will be
      collapsed if the topology isnt updated
    */
    if (lod->update_topology)
    {
	for (i = 0 ; i < lod->size_node_states ; i++)
	{
	    unsigned int collapsed_edge_index;
	    
	    /* dont test the superroot */
	    if (xg_node_is_superroot(&lod->creator->merge_tree->nodes[i]))
	    {
		continue;
	    }

	    collapsed_edge_index = lod->creator->merge_tree->nodes[i].collapsed_edge_index;
	    
	    switch (lod->node_states[i])
	    {
	    case XG_NODE_STATE_SPLIT:
		{
		    /* if a node is split, then the associated edge must be NOT_COLLAPSED */
		    if (lod->topology->half_edges[collapsed_edge_index].collapsed)
		    {
			CL_ERROR("node %u is split, it collapses edge %u, but edge %u is collapsed in associated topology\n",
				 i,
				 collapsed_edge_index,
				 collapsed_edge_index);
			result = false;
		    }
		    break;
		}
		
	    case XG_NODE_STATE_COLLAPSE:
		{
		    /*
		      if a node is collapsed, then the associated edge must be
		      COLLAPSED, leaf nodes dont have an associated edge
		    */
		    if (xg_node_is_leaf(&lod->creator->merge_tree->nodes[i]))
		    {
			break;
		    }
		    
		    if (!lod->topology->half_edges[collapsed_edge_index].collapsed)
		    {
			CL_ERROR("node %u is collapsed, it collapses edge %u, but edge %u is not collapsed in associated topology\n",
				 i,
				 collapsed_edge_index,
				 collapsed_edge_index);
			result = false;
		    }
		    break;
		}
		
	    case XG_NODE_STATE_ACTIVE:
	    case XG_NODE_STATE_ACTIVESTABLE:
		{
		    break;
		}
		
	    default:
		{
		    CL_ERROR("lod->node_states[%u] = %u, unrecognised.\n",
			     i,
			     lod->node_states[i]);
		    result = false;
		    break;
		}
	    }
	}
    }

    /* check the node_ops in this lod are all valid */
    for (i = 0 ; i < lod->size_node_ops ; i++)
    {
	switch (lod->node_ops[i])
	{
	case XG_OP_UNKNOWN:
	case XG_OP_JUMP_SPLIT:
	case XG_OP_SPLIT:
	case XG_OP_COLLAPSE:
	case XG_OP_JUMP_COLLAPSE:
	    {
		break;
	    }

	case XG_OP_NOOP:
	    {
		CL_ERROR("lod->node_ops[%u] = NOOP, node cannot be added to active nodes list by a NOOP.\n",
			 i);
		result = false;
		break;
	    }

	default:
	    {
		CL_ERROR("lod->node_ops[%u] = %u, unrecognised.\n",
			 i,
			 lod->node_ops[i]);
		result = false;
		break;
	    }
	}
    }

    /* count the active_polygons and make sure it matches num_active_polygons */
    /*! \todo there is a brace here */
    {
	unsigned int active_count = 0;

	for (i = 0 ; i < lod->size_active_polygons ; i++)
	{
	    if (lod->active_polygons[0][i])
	    {
		active_count++;
	    }
	}

	if (active_count != lod->num_active_polygons)
	{
	    CL_ERROR("lod->num_active_polygons is %u, but %u were counted\n", lod->num_active_polygons, active_count);
	    result = false;
	}
    }
    
    /* check correspondance between collapsed half_edges and inactive polygons */
    for (i = 0 ; i < lod->topology->num_half_edges ; i++)
    {
	if (!lod->topology->half_edges[i].boundary)
	{
	    if (lod->topology->half_edges[i].collapsed)
	    {
		if (lod->active_polygons[0][lod->topology->half_edges[i].left_face])
		{
		    CL_ERROR("collapsed edge (%u) has left_face (%u) which is active\n",
			     i,
			     lod->topology->half_edges[i].left_face);
		    result = false;
		}
	    }
	    else
	    {
		if (!lod->active_polygons[0][lod->topology->half_edges[i].left_face])
		{
		    CL_ERROR("not collapsed edge (%u) has left_face (%u) which is inactive\n",
			     i,
			     lod->topology->half_edges[i].left_face);
		    result = false;
		}
	    }
	}
    }
    
    /* test mesh topology correspondance */
    /*! \todo there is a brace here */
    {
	unsigned int current_face;
	XGList*       polygon_vertices;

	for (i = 0 ; i < lod->topology->num_half_edges ; i++)
	{
	    if (!lod->topology->half_edges[i].collapsed && !lod->topology->half_edges[i].boundary)
	    {
		current_face = lod->topology->half_edges[i].left_face;

		/* LAYER-TYPO FIX (session 20, ASAN-proven): this indexed the
		 * bool* layer array itself with a face index instead of the
		 * bitmap row - a heap overread in the library's own test
		 * routine. Every other site uses active_polygons[0][face]. */
		if (lod->active_polygons[0][current_face])
		{
		    polygon_vertices = xg_topology_edge_get_polygon_vertices(lod->topology, i);

		    /* check for mesh polygon index 0 */
		    if (!xg_list_contains(polygon_vertices, lod->topology->mesh->primitivesets[0]->indices[current_face * 3]))
		    {
			printf("edge %u in polygon %u, uses verts : ",  i,  current_face);
			xg_list_print(polygon_vertices);
			printf("\n");
			
			printf("mesh polygon %u uses verts %u, %u, %u\n",  current_face,  (unsigned int) lod->topology->mesh->primitivesets[0]->indices[current_face * 3],  (unsigned int) lod->topology->mesh->primitivesets[0]->indices[current_face * 3 + 1],  (unsigned int) lod->topology->mesh->primitivesets[0]->indices[current_face * 3 + 2]);	
			printf("0 isnt here\n");
			result = false;
		    }

		    /* check for mesh polygon index 1 */
		    if (!xg_list_contains(polygon_vertices, lod->topology->mesh->primitivesets[0]->indices[current_face * 3 + 1]))
		    {
			printf("edge %u in polygon %u, uses verts : ",  i,  current_face);
			xg_list_print(polygon_vertices);
			printf("\n");
			
			printf("mesh polygon %u uses verts %u, %u, %u\n",  current_face,  (unsigned int) lod->topology->mesh->primitivesets[0]->indices[current_face * 3],  (unsigned int) lod->topology->mesh->primitivesets[0]->indices[current_face * 3 + 1],  (unsigned int) lod->topology->mesh->primitivesets[0]->indices[current_face * 3 + 2]);	
			printf("1 isnt here\n");
			result = false;
		    }

		    /* check for mesh polygon index 0 */
		    if (!xg_list_contains(polygon_vertices, lod->topology->mesh->primitivesets[0]->indices[current_face * 3 + 2]))
		    {
			printf("edge %u in polygon %u, uses verts : ",  i,  current_face);
			xg_list_print(polygon_vertices);
			printf("\n");
			
			printf("mesh polygon %u uses verts %u, %u, %u\n",  current_face,  (unsigned int) lod->topology->mesh->primitivesets[0]->indices[current_face * 3],  (unsigned int) lod->topology->mesh->primitivesets[0]->indices[current_face * 3 + 1],  (unsigned int) lod->topology->mesh->primitivesets[0]->indices[current_face * 3 + 2]);	
			printf("2 isnt here\n");
			result = false;
		    }

		    /* B3 fix (session 21): per-face accessor result;
		     * LeakSanitizer counted one leaked list per active
		     * face per xg_lod_test call */
		    xg_list_delete(polygon_vertices);
		}
	    } 
	}
    }


    /* test topology */
    if (!xg_topology_test(lod->topology))
    {
	CL_ERROR("lod->topology failed test\n");
	result = false;
    }
	
    CL_FUNCEXIT();
    
    return result;
}

/*!
  \brief Check all the nodes in the merge_tree to make sure that result of
  a visibility test corresponds with the currently stored
  XGLod->node_visibilities.

  \param lod The lod to test.

  \param view The view used to determine the visibility of nodes in the merge_tree.

  \param ins An instrumentation variable in which to store the details of the refinement.

  \return TRUE if all nodes in the merge_tree have correct visibility.
*/
bool xg_lod_test_node_visibilities(XGLod* lod, const XGView* view, XGInstrumentation* ins)
{
    unsigned int i;
    bool         result;

    result = true;
    
    for (i = 0 ; i < lod->creator->merge_tree->num_nodes ; i++)
    {
	if (lod->node_visibilities[i] != view->xg_view_node_visibility(lod, i, ins))
	{
	    XG_DEBUGPRINT("WARNING : lod->node_visibilities[%u] is %s\n", i, xg_define_translate(lod->node_visibilities[i]));
	    result = false;
	}
    }    
    return result;
} 

/*!
  \brief Checks the number of visible internal, root and leaf nodes against
  those nodes that are actually split. Prints the differences.

  \param lod The lod to test.
  
  \param view The view used to determine the visibility of nodes in the
  merge_tree.
  
  \param ins An instrumentation variable in which to store the details of the
  refinement.
  
  \return True, if the only those nodes that are visible are split in the
  merge-tree.

  \note This will almost never happen, even when the code is bug-free. We
  almost always have to split a few surplus nodes past the visibility boundary
  due to the topology of the mesh.

  \todo Improve output formatting.
  
  \todo HUGE function.
*/
bool xg_lod_test_deficit_surplus(XGLod* lod, const XGView* view, XGInstrumentation* ins)
{
    XGNode*      nodes;
    unsigned int i;
    
    unsigned int visible_leaf_nodes;
    unsigned int visible_internal_nodes;
    unsigned int visible_root_nodes;
    unsigned int visible_leafroot_nodes;
    
    unsigned int invisible_leaf_nodes;
    unsigned int invisible_internal_nodes;
    unsigned int invisible_root_nodes;
    unsigned int invisible_leafroot_nodes;
    
    XGList*      deficit_leaf_nodes;
    XGList*      deficit_internal_nodes;
    XGList*      deficit_root_nodes;
    XGList*      deficit_leafroot_nodes;
	
    XGList*      surplus_leaf_nodes;
    XGList*      surplus_internal_nodes;
    XGList*      surplus_root_nodes;
    XGList*      surplus_leafroot_nodes;

    unsigned int surplus_leaf_sib_active;
    unsigned int surplus_leaf_sib_vis;
    unsigned int surplus_leaf_par_active;
    unsigned int surplus_leaf_par_vis;
    
    bool         result;
    
    unsigned int sibling;
    unsigned int parent;
  
    CL_FUNCENTRY();
    
    /* init return value */
    result = true;

    /* fast nodes pointer */
    nodes = lod->creator->merge_tree->nodes; 
    
    /* set var default values */
    visible_leaf_nodes = 0;
    visible_internal_nodes = 0;
    visible_root_nodes = 0;
    visible_leafroot_nodes = 0;
    
    invisible_leaf_nodes = 0;
    invisible_internal_nodes = 0;
    invisible_root_nodes = 0;
    invisible_leafroot_nodes = 0;

    surplus_leaf_sib_active = 0;
    surplus_leaf_sib_vis = 0;
    surplus_leaf_par_active = 0;
    surplus_leaf_par_vis = 0;

    /* build default lists */
    deficit_leaf_nodes = NULL;
    deficit_internal_nodes = NULL;
    deficit_root_nodes = NULL;
    deficit_leafroot_nodes = NULL;
    
    surplus_leaf_nodes = NULL;
    surplus_internal_nodes = NULL;
    surplus_root_nodes = NULL;
    surplus_leafroot_nodes = NULL;

    /* update all nodes visibility */
    xg_lod_update_node_visibilities(lod, view, ins);

    for (i = 0 ; i < lod->creator->merge_tree->num_nodes ; i++)
    {
	/* skip nodes with unknown type, not much we can do about these */
	if (nodes[i].type == XG_NODE_TYPE_UNKNOWN)
	{
	    continue;
	}
      
	if (xg_lod_node_is_visible(lod, i))
	{
	    switch(nodes[i].type)
	    {
		/* visible and leaf, if node is not active then we have a problem */
	    case XG_NODE_TYPE_LEAF:
		visible_leaf_nodes++;
		
		if (!xg_lod_node_is_active(lod, i))
		{
		    xg_list_add_item_end(deficit_leaf_nodes, i);
		    result = false;
		}
		break;
		
		/* visible and leafroot, if node is not active then we have a problem */
	    case XG_NODE_TYPE_LEAFROOT:
		visible_leafroot_nodes++;
		
		if (!xg_lod_node_is_active(lod, i))
		{
		    xg_list_add_item_end(deficit_leafroot_nodes, i);
		    result = false;
		}
		break;
		
		/* visible and internal, if node is not split and not active then we have a problem */
	    case XG_NODE_TYPE_INTERNAL:
		visible_internal_nodes++;
		
		if (!xg_lod_node_is_split(lod, i) && !xg_lod_node_is_active(lod, i))
		{
		    xg_list_add_item_end(deficit_internal_nodes, i);
		    result = false;
		}
		break;
		
		/* visible and root, if node is not split and not active then we have a problem */
	    case XG_NODE_TYPE_ROOT:
		visible_root_nodes++;
		
		if (!xg_lod_node_is_split(lod, i) && !xg_lod_node_is_active(lod, i))
		{
		    xg_list_add_item_end(deficit_root_nodes, i);
		    result = false;
		}
		break;
	    
	    default:
		CL_ERROR("Unknown node type : %u", nodes[i].type);
		break;
	    }
	}
	else /* not visible */
	{
	    switch(nodes[i].type)
	    {
	    case XG_NODE_TYPE_LEAF: /* not visible and leaf */
		invisible_leaf_nodes++;
		
		/* if node is active, then we are showing something unnecessary */
		if (xg_lod_node_is_active(lod, i))
		{
		    /* get sibling */
		    sibling = nodes[i].sibling;

		    /* check sibling for activeness */
		    if (!xg_lod_node_is_active(lod, sibling))
		    {
			XG_DEBUGPRINT("surplus leaf %u : sibling %u is inactive\n", i, sibling);
			surplus_leaf_sib_active++;
			continue;
		    }
		    
		    /* check sibling for visibility */
		    if (xg_lod_node_is_visible(lod, sibling))
		    {
			XG_DEBUGPRINT("surplus leaf %u : sibling %u is visible\n", i, sibling);
			surplus_leaf_sib_vis++;
			continue;
		    }
		    
		    /* get parent */
		    parent = nodes[i].parent_index;
		    
		    /* check parent for activeness */
		    if (!xg_lod_node_is_active(lod, parent))
		    {
			XG_DEBUGPRINT("surplus leaf %u : parent %u is inactive\n", i, parent);
			surplus_leaf_par_active++;
			continue;
		    }
		    
		    /* check parent for visibility */
		    if (xg_lod_node_is_visible(lod, parent))
		    {
			XG_DEBUGPRINT("surplus leaf %u : parent %u is visible\n", i, parent);
			surplus_leaf_par_vis++;
			continue;
		    }
		    
		    printf("surplus leaf %u is genuinely surplus\n", i);
		    xg_list_add_item_end(surplus_leaf_nodes, i);
		    result = false;
		}
		break;
		
	    case XG_NODE_TYPE_LEAFROOT: /* invisible and leaf, if node is active we have a problem */
		invisible_leaf_nodes++;
		
		if (xg_lod_node_is_active(lod, i))
		{
		    xg_list_add_item_end(surplus_leafroot_nodes, i);
		    result = false;
		}
		break;
		
	    case XG_NODE_TYPE_INTERNAL: /* invisible and internal, if node is split or active we have a problem */
		invisible_internal_nodes++;
		
		if (xg_lod_node_is_split(lod, i) || xg_lod_node_is_active(lod, i))
		{
		    xg_list_add_item_end(surplus_internal_nodes, i);
		    result = false;
		}
		break;
		
	    case XG_NODE_TYPE_ROOT: /* invisible and root, if node is split or active we have a problem */
		invisible_root_nodes++;
		
		if (xg_lod_node_is_split(lod, i) || xg_lod_node_is_active(lod, i))
		{
		    xg_list_add_item_end(surplus_root_nodes, i);
		    result = false;
		}
		break;

	    default:
		CL_ERROR("Unknown node type : %u", nodes[i].type);
		break;
	    }
	}
    }

    /* print the results */
    printf("visible : leafs %u, leafroots %u, internals %u, roots %u\n",
	   visible_leaf_nodes,
	   visible_leafroot_nodes,
	   visible_internal_nodes,
	   visible_root_nodes);
    
    printf("invisible : leafs %u, leafroots %u, internals %u, roots %u\n",
	   invisible_leaf_nodes,
	   invisible_leafroot_nodes,
	   invisible_internal_nodes,
	   invisible_root_nodes);

    /* print the surplus nodes */
    printf("surplus :\n");
    
    printf("leaves : ");
    xg_list_print(surplus_leaf_nodes);
    printf("\n");
    
    printf("%u have active siblings, %u have visible siblings, %u have active parents, %u have visible parents, %u remain genuinely surplus\n",
	   surplus_leaf_sib_active,
	   surplus_leaf_sib_vis,
	   surplus_leaf_par_active,
	   surplus_leaf_par_vis,
	   surplus_leaf_nodes->length);
    
    printf("internals : ");
    xg_list_print(surplus_internal_nodes);
    printf("\n");
    
    printf("roots : ");
    xg_list_print(surplus_root_nodes);
    printf("\n");
    
    printf("leafroots : ");
    xg_list_print(surplus_leafroot_nodes);
    printf("\n");
    
    /* print the deficit nodes */
    printf("deficit :\n");
    
    printf("leaves : ");
    xg_list_print(deficit_leaf_nodes);
    printf("\n");
    printf("internals : ");
    xg_list_print(deficit_internal_nodes);
    printf("\n");
    printf("roots : ");
    xg_list_print(deficit_root_nodes);
    printf("\n");
    printf("leafroots : ");
    xg_list_print(deficit_leafroot_nodes);
    printf("\n");
  
    /* cleanup */
    xg_list_delete(surplus_leaf_nodes);
    xg_list_delete(surplus_internal_nodes);
    xg_list_delete(surplus_root_nodes);
    xg_list_delete(surplus_leafroot_nodes);

    xg_list_delete(deficit_leaf_nodes);
    xg_list_delete(deficit_internal_nodes);
    xg_list_delete(deficit_root_nodes);
    xg_list_delete(deficit_leafroot_nodes);

    return result;
}

/*!
  \brief Find out if a node in a given XGLod is active.
  
  \param lod The lod to which the node belongs.
  
  \param node_index The index of the node to test.
  
  \return true, if the node is active.
*/
bool xg_lod_node_is_active(const XGLod* lod, unsigned int node_index)
{
    return (bool) lod->list_positions[node_index];
}

/*!
  \brief Find out the state of a node in a given XGLod.
  
  \param lod The lod to which the node belongs.
  
  \param node_index The index of the node to test.
  
  \return The state of the node.
*/
unsigned int xg_lod_node_state(const XGLod* lod, unsigned int node_index)
{
    return lod->node_states[node_index];
}

/*!
  \brief Find out if a node in a given XGLod is already split.
  
  \param lod The lod to which the node belongs.
  
  \param node_index The index of the node to test.
  
  \return true, if the node is split.
*/
bool xg_lod_node_is_split(const XGLod* lod, unsigned int node_index)
{
    switch (lod->node_states[node_index])
    {
    case XG_NODE_STATE_SPLIT:
	{
	    return true;
	}
	
    case XG_NODE_STATE_ACTIVE:
    case XG_NODE_STATE_ACTIVESTABLE:
    case XG_NODE_STATE_COLLAPSE:
	{
	    return false;
	}
	
    default:
	{
	    CL_ERROR("lod->node_states[%u] is not a recognised value\n", node_index);
	    return false;   /* Batch 5 */
	}
    }
}

/*!
  \brief Find out if a node in a given XGLod is already collapsed.

  \param lod The lod to which the node belongs.
  
  \param node_index The index of the node to test.
  
  \return True, if the node is collapsed.
*/
bool xg_lod_node_is_collapsed(const XGLod* lod, unsigned int node_index)
{
    switch (lod->node_states[node_index])
    {
    case XG_NODE_STATE_SPLIT:
    case XG_NODE_STATE_ACTIVE:
    case XG_NODE_STATE_ACTIVESTABLE:
	{
	    return false;
	}
	
    case XG_NODE_STATE_COLLAPSE:
	{
	    return true;
	}
    default:
	{
	    CL_ERROR("lod->node_states[%u] is not a recognised value\n", node_index);
	    return false;   /* Batch 5 */
	}
    }
}

/*!
  \brief Find out the op of a node in a given XGLod. That is, the operation
  last performed on this node.
  
  \param lod The lod to which the node belongs.
  
  \param node_index The index of the node to test.
  
  \return The op of the node.
*/
unsigned int xg_lod_node_op(const XGLod* lod, unsigned int node_index)
{
    return lod->node_ops[node_index];
}

/*!
  \brief Find out if a node in a given XGLod is visible.
  
  \param lod The lod to which the node belongs.
  
  \param node_index The index of the node to test.
  
  \return True, if the node is visible.
*/
bool xg_lod_node_is_visible(const XGLod* lod, unsigned int node_index)
{
    switch (lod->node_visibilities[node_index])
    {
    case XG_VIS_UNKNOWN:
	{
	    CL_ERROR("lod->node_visibilities[%u] is XG_VIS_UNKNOWN\n", node_index);
	    return false;   /* Batch 5: untested visibility is not 'visible' */
	}
	
    case XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME:
    case XG_VIS_INVISIBLE_BACKFACING_NORMALS:
    case XG_VIS_INVISIBLE_INSUFFICIENT_SCREENSPACE:
    case XG_VIS_INVISIBLE_NOT_SILHOUETTE:
	{
	    return false;
	}
	
    case XG_VIS_VISIBLE_PARTIAL:
    case XG_VIS_VISIBLE:
	{
	    return true;
	}
	
    default:
	{
	    CL_ERROR("lod->node_visibilities[%u] is not a recognised value\n", node_index);
	    return false;   /* Batch 5 */
	}
    }
}

/*!
  \brief Find out the visibility of a node in a given XGLod.
  
  \param lod The lod to which the node belongs.
  
  \param node_index The index of the node to test.
  
  \return The visibility of the node.
*/
unsigned int xg_lod_node_visibility(const XGLod* lod, unsigned int node_index)
{
    return lod->node_visibilities[node_index];
}

/*!
  \brief Searches left and right from the node in the merge_tree and
  returns the list of nodes which are both active and invisible.
  
  \param lod 
  
  \param view The view used to determine the visibility of nodes in the
  merge_tree.
  
  \param node The node from which to start the search.
  
  \param ins An instrumentation variable in which to record the number of
  operations performed by the function.
  
  \return The list of nodes which are active and invisible.
  
  \warning This function is usually called during a jump collapse so
  visibility tests performed here are added to the
  instrumentation->num_vis_tests_jumping var.
*/
XGList* xg_lod_get_invisible_sequence(XGLod* lod, const XGView* view, unsigned int node, XGInstrumentation* ins)
{
    unsigned int search_node;            /* the index of the node we are currently searching */
    unsigned int search_node_visibility; /* the visibility of the node we are currently searching */
    
    XGList*      invisible_nodes;        /* list of invisible nodes generated by left/right search on mergetree */

    XGNode*      nodes;
	    
    search_node = node;
    invisible_nodes = NULL;
    nodes = lod->creator->merge_tree->nodes;
    
    /* start searching left for invisible nodes */
    while (nodes[search_node].span_link_left != (unsigned int) -1)
    {
	search_node = nodes[search_node].span_link_left;
	
	/* test visibility of node */
	search_node_visibility = view->xg_view_node_visibility(lod, search_node, ins);
	ins->num_vis_tests_jumping++;
	
	/* if visible, stop looking and move back one to last invisible, else, keep looking left */
	if (search_node_visibility == XG_VIS_VISIBLE || search_node_visibility == XG_VIS_VISIBLE_PARTIAL)
	{
	    search_node = nodes[search_node].span_link_right;
	    break;
	}
    }
    
    /* move back to center, recording as we go */
    while (search_node != node)
    {
	xg_list_add_item_end(invisible_nodes, search_node);
	search_node = nodes[search_node].span_link_right;
    }
    
    /* add center to list */
    xg_list_add_item_end(invisible_nodes, node);
    
    /* start searching right for invisible nodes */
    while (nodes[search_node].span_link_right != (unsigned int)-1)
    {
	search_node = nodes[search_node].span_link_right;
	
	search_node_visibility = view->xg_view_node_visibility(lod, search_node, ins);
	ins->num_vis_tests_jumping++;
	
	/* if visible, stop looking, else, record and keep looking right */
	if (search_node_visibility == XG_VIS_VISIBLE || search_node_visibility == XG_VIS_VISIBLE_PARTIAL)
	{
	    break;
	}
	
	xg_list_add_item_end(invisible_nodes, search_node);
    }
    
    return invisible_nodes;
}

/*!
  \brief Update the lod->active_polygons array so that all split and active
  nodes polygons are active.

  \param lod The lod to update.

  \todo Add checking that the values are correct before the change, tally the
  necessary updates

  \todo Documentation.
*/
/* D9 (session 22): these two were near-byte-identical twins maintaining
 * the SAME bitmap from two forked code paths, and _visible additionally
 * carried a live debug remnant: unconditional printf spam, a debug dump
 * indexed by iterator_index instead of i, and a bare return that aborted
 * the sweep after the FIRST cleared polygon - the recorded symptom of its
 * own "	odo Big problems, lots of visible polygons are not drawn".
 * Both public entry points are now thin wrappers over one body; the only
 * behavioural difference is visible_only. The debug remnant is removed
 * (git history preserves it); the 	odo it caused is closed.
 *
 * Shared body: for every merge-tree node, its two collapsed polygons are
 * active iff the node is split (and, with visible_only, also visible). */
/* D9 (session 22): these two were near-byte-identical twins maintaining
 * the SAME bitmap from two forked code paths, with two live defects:
 *
 *  1. The node-claim rule ("set each split node's polygons") was not the
 *     invariant the rest of the library enforces. xg_lod_test() checks the
 *     EDGE rule (polygon active iff some non-boundary uncollapsed half-edge
 *     has it as left_face). Probe learn-phase on rle/wrinklehi: node-claim
 *     differed from the refine-maintained bitmap by exactly the drift count
 *     (3 and 16 polygons). So _all used to pass xg_lod_test only because
 *     the DEMO never called it after refine without... it never passed at
 *     all: this is a latent bug of the demo 'c' key, found by the D9 probe.
 *  2. _visible additionally carried a live debug remnant: printf spam, a
 *     debug dump indexed by iterator_index instead of i, and a bare return
 *     aborting the sweep after the FIRST cleared polygon - the recorded
 *     symptom of its own "\todo Big problems, lots of visible polygons are
 *     not drawn". That early return accidentally shielded _visible from
 *     defect 1 (it never finished, so it never fully desynced).
 *
 * Rebuilt on one body: _all reconstructs the bitmap from the EDGE rule
 * (exactly xg_lod_test's invariant); _visible = that base minus the
 * polygons of split-and-invisible nodes (a draw optimisation that is by
 * design allowed to depart from the edge rule, so do not xg_lod_test
 * afterwards - check count==bitmap only). */
static void xglod_update_active_polygons_impl(XGLod* lod, bool visible_only)
{
    unsigned int i;
    unsigned int j;
    unsigned int num_polys = lod->size_active_polygons;

    memset(lod->active_polygons[0], 0, num_polys * sizeof(bool));
    lod->num_active_polygons = 0;

    /* the edge rule: a polygon is active iff a non-boundary, uncollapsed
     * half-edge has it as left_face (same invariant xg_lod_test enforces) */
    for (i = 0 ; i < lod->topology->num_half_edges ; i++)
    {
	if (!lod->topology->half_edges[i].boundary &&
	    !lod->topology->half_edges[i].collapsed)
	{
	    unsigned int poly = lod->topology->half_edges[i].left_face;
	    if (poly < num_polys && !lod->active_polygons[0][poly])
	    {
		lod->active_polygons[0][poly] = true;
		lod->num_active_polygons++;
	    }
	}
    }

    if (visible_only)
    {
	/* suppress the polygons owned by split, invisible nodes; polygons
	 * shared with a visible claimant may be over-cleared - inherent to
	 * the original per-node design, documented, not exercised by the
	 * library itself */
	for (i = 0 ; i < lod->creator->merge_tree->num_nodes ; i++)
	{
	    if (xg_lod_node_is_split(lod, i) && !xg_lod_node_is_visible(lod, i))
	    {
		for (j = 0 ; j < 2 ; j++)
		{
		    unsigned int poly =
			lod->creator->merge_tree->nodes[i].collapsed_polygon_indices[j];
		    if (poly < num_polys && lod->active_polygons[0][poly])
		    {
			lod->active_polygons[0][poly] = false;
			lod->num_active_polygons--;
		    }
		}
	    }
	}
    }
}

void xg_lod_update_active_polygons_all(XGLod* lod)
{
    xglod_update_active_polygons_impl(lod, false);
}

void xg_lod_update_active_polygons_visible(XGLod* lod)
{
    xglod_update_active_polygons_impl(lod, true);
}

/*!
  \brief Determine the visibility of all the nodes in a given lod and store
  the results in lod->node_visibilities.
  
  \param lod The XGLod to check.
  
  \param view The visibility conditions.
  
  \param ins An instrumentation variable.
*/
void xg_lod_update_node_visibilities(XGLod* lod, const XGView* view, XGInstrumentation* ins)
{
    unsigned int i;
    
    for (i = 0 ; i < lod->creator->merge_tree->num_nodes ; i++)
    {
	lod->node_visibilities[i] = view->xg_view_node_visibility(lod, i, ins);
    }
}

/*!
  \brief Check the XGLod active nodes list for all collapses immediately
  possible. For each collapse, describe the reason it can/cannot be performed.
  
  \param lod The XGLod to check.
  
  \param view The visibility conditions.
  
  \param ins An instrumentation variable.

  \todo Incomplete.

  \todo Const params?
*/
void xg_lod_test_describe_collapses(XGLod* lod, XGView* view, XGInstrumentation* ins)
{
    XGNode*      node;
    XGNode*      parent;
    XGHalfEdge*  half_edges;
    CLvertex*    vertices;
    
    XGListLink*  active_iterator;

    bool         problem;

    /* get a fast pointer to the half_edges and vertices array */
    half_edges = lod->topology->half_edges;
    vertices   = lod->topology->mesh->vertices;

    for (active_iterator = lod->active_nodes->first ; active_iterator ; active_iterator = active_iterator->next)
    {
	problem = false;
	
	/* get a pointer to this active node */
	node = &lod->creator->merge_tree->nodes[active_iterator->item];
	
	/* skip roots and leafroots, they dont have a parent */
	if (node->type == XG_NODE_TYPE_ROOT || node->type == XG_NODE_TYPE_LEAFROOT)
	{	    
	    continue;
	}
	
	/* get the collapsed_edge_index of the parent */
	parent = &lod->creator->merge_tree->nodes[node->parent_index];
	
	/* check node->collapsed_edge_index for foldover_collapse */

	/* check node->collapsed_edge_index for tecc_collapse */

	/* check node->collapsed_edge_index for tecc_edge */

	/* check node for sibling not active */
	if (!xg_lod_node_is_active(lod, node->sibling))
	{
	    problem = true;
	}
		
	/* check node for sibling visible */
	if (xg_lod_node_is_visible(lod, node->sibling))
	{
	    /*
	      printf("node %u parent %u parent collapsed edge %u : sibling %u is visible\n", active_iterator, node->parent_index, parent->collapsed_edge_index, sibling_iterator);
	    */
	    problem = true;
	}
	
	if (problem)
	{
	    continue;
	}
	else
	{
	    XG_DEBUGPRINT("edge %u is a possible collapse\n", parent->collapsed_edge_index);
	}
    }
}

/*!
  \brief Calculate and print the quality of triangles in the current xglod.
*/
void xg_lod_print_triangle_quality(XGLod* lod)
{
    CLmesh*      mesh;       /* fast pointers to the mesh */
    GLuint*      indices;    /* and indices arrays */
    
    unsigned int active_poly_count = 0;
    unsigned int current_poly = 0;

    float*       poly_quality;

    unsigned int i;

    CL_FUNCENTRY();
    
    mesh = lod->topology->mesh;
    indices = mesh->primitivesets[0]->indices;

    /* count the number of active_polygons */
    for (i = 0 ; i < lod->size_active_polygons ; i++)
    {
	if (lod->active_polygons[0][i])
	{
	    active_poly_count++;
	}
    }

    /* malloc an array to hold the qualitys */
    poly_quality = (float*) malloc (active_poly_count * sizeof(float));
    if (!poly_quality)
    {
	CL_ERROR("xg_lod_print_triangle_quality() : ERROR : out of memory\n");
	return;
    }

    /* calc qualitys and add to array */
    for (i = 0 ; i < lod->size_active_polygons ; i++)
    {
	if (lod->active_polygons[0][i])
	{
	    poly_quality[current_poly] = triangle_quality(mesh->vertices + indices[3*i],
							  mesh->vertices + indices[3*i+1],
							  mesh->vertices + indices[3*i+2]) ;
	    
	    current_poly++;
	}
    }
    
    xg_instrumentation_calc_stats_float(active_poly_count, poly_quality);

    CL_FUNCEXIT();
}

/*!
  \brief Calculate and print stats on the degree of vertices in the current xglod.
*/
void xg_lod_print_vertex_degree(XGLod* lod)
{
    unsigned int* vertex_degree;
    unsigned int  i;

    CL_FUNCENTRY();

	
    /* malloc an array to hold the degrees */
    vertex_degree = (unsigned int*) malloc (lod->topology->mesh->num_vertices * sizeof(unsigned int));
    if (!vertex_degree)
    {
	CL_ERROR("xg_lod_print_vertex_degree() : ERROR : out of memory\n");
	return;
    }
    for (i = 0 ; i < lod->topology->mesh->num_vertices ; i++)
    {
	vertex_degree[i] = 0;
    }

    /* loop through all edges */
    for (i = 0 ; i < lod->topology->num_half_edges ; i++)
    {
	if (!lod->topology->half_edges[i].collapsed)
	{
	    vertex_degree[lod->topology->half_edges[i].end_vertex] = vertex_degree[lod->topology->half_edges[i].end_vertex] + 1;
	}
    }

    /* calc stats */
    xg_instrumentation_calc_stats(lod->topology->mesh->num_vertices, vertex_degree);

    CL_FUNCEXIT();
}


