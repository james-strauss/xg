/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : Functions operating on the XGInstrumentation struct.
*/

#include <xg.h>
#include <time.h>
#include <sys/time.h>


/*!
  \brief Malloc a new XGInstrumentation struct

  \return A pointer to the new XGInstrumentation.
*/
XGInstrumentation* xg_instrumentation_new()
{
    return (XGInstrumentation*) CL_MALLOC(sizeof(XGInstrumentation));
}

/*!
  \brief Zero values from an XGInstrumentation.

  \param ins The XGInstrumentation for which the default values should be set.

  \returns A pointer to the default XGInstrumentation.
*/
XGInstrumentation* xg_instrumentation_default(XGInstrumentation* ins)
{
    ins->num_vis_tests = 0;
    ins->num_vis_tests_additional = 0;
    ins->num_vis_tests_jumping = 0;
    ins->num_vis_tests_avoided = 0;

    ins->num_op_table_lookups = 0;

    ins->num_invisible_outside_view_volume = 0;
    ins->num_invisible_backfacing_normals = 0;
    ins->num_invisible_insufficient_screenspace = 0;
    ins->num_invisible_not_silhouette = 0;
    ins->num_visible_partial = 0;
    ins->num_visible = 0;

    ins->num_passes = 0;    
    
    ins->num_jcol = 0;      
    ins->num_jcol_cand = 0;   
    ins->num_jcol_root = 0;
    ins->num_jcol_na = 0;     
    ins->num_jcol_sna = 0;    
    ins->num_jcol_svis = 0;   
    ins->num_jcol_pvis = 0;   
    ins->num_jcol_tecc = 0;   
    ins->num_jcol_done = 0;   
    
    ins->num_col = 0;         
    ins->num_col_root = 0;    
    ins->num_col_na = 0;      
    ins->num_col_sna = 0;
    ins->num_col_svis = 0;
    ins->num_col_pvis = 0;
    ins->num_col_tecc = 0;    
    ins->num_col_done = 0;    
    
    ins->num_noop = 0;  
    
    ins->num_split = 0;       
    ins->num_split_leaf = 0;  
    ins->num_split_already = 0;
    ins->num_split_pd = 0;     
    ins->num_split_na = 0;     
    ins->num_split_ed = 0;     
    ins->num_split_done = 0;   
    
    ins->num_jsplit = 0;       
    ins->num_jsplit_cand = 0;
    ins->num_jsplit_leaf = 0;  
    ins->num_jsplit_already = 0;
    ins->num_jsplit_pd = 0;     
    ins->num_jsplit_na = 0;     
    ins->num_jsplit_ed = 0;     
    ins->num_jsplit_done = 0;   

    return ins;
}

/*!
  \brief Delete a XGInstrumentation struct.

  \param ins The XGInstrumentation to delete.
*/
void xg_instrumentation_delete(XGInstrumentation* ins)
{
    if (!ins)
    {
	return;
    }
 
    free(ins);
}

/*!
  \brief Print the contents of a XGInstrumentation struct to stdout.
  
  \param ins The XGInstrumentation to print.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_instrumentation_print(const XGInstrumentation* ins)
{
    printf("\n");
    printf("-------------------------\n");
    printf("stats totals\n");
    printf("-------------------------\n");
    printf("Number of visibility tests = %u\n", ins->num_vis_tests);
    printf("Number of visibility tests from regular operations = %u\n", ins->num_vis_tests_additional);
    printf("Number of visibility tests as a result of jumping = %u\n", ins->num_vis_tests_jumping);
    printf("Number of visibility tests avoided by caching = %u\n", ins->num_vis_tests_avoided);
    printf("INVISIBLE_OUTSIDE_VIEW_VOLUME count = %u\n", ins->num_invisible_outside_view_volume);
    printf("INVISIBLE_BACKFACING_NORMALS count = %u\n", ins->num_invisible_backfacing_normals);
    printf("INVISIBLE_INSUFFICIENT_SCREENSPACE count = %u\n", ins->num_invisible_insufficient_screenspace);
    printf("INVISIBLE_NOT_SILHOUETTE count = %u\n", ins->num_invisible_not_silhouette);
    printf("VISIBLE_PARTIAL count = %u\n", ins->num_visible_partial);
    printf("VISIBLE count = %u\n", ins->num_visible);
    printf("Number of passes = %u\n", ins->num_passes);
    printf("Number of op_table lookups = %u\n", ins->num_op_table_lookups);
    printf("JCOL count = %u, %u candidates (%u not active, %u sibling not active, %u sibling visible, %u parent visible, %u fail tecc, %u done)\n",
	   ins->num_jcol,
	   ins->num_jcol_cand,
	   ins->num_jcol_na,
	   ins->num_jcol_sna,
	   ins->num_jcol_svis,
	   ins->num_jcol_pvis,
	   ins->num_jcol_tecc,
	   ins->num_jcol_done);
    printf("COL count = %u (%u root, %u not active, %u sibling not active, %u sibling visible, %u parent visible, %u fail tecc, %u done)\n",
	   ins->num_col,
	   ins->num_col_root,
	   ins->num_col_na,
	   ins->num_col_sna,
	   ins->num_col_svis,
	   ins->num_col_pvis,
	   ins->num_col_tecc,
	   ins->num_col_done);
    printf("NOOP count = %u\n",
	   ins->num_noop);
    printf("SPLIT count = %u (%u leaf, %u already split, %u parent dependency, %u not active, %u edge dependency, %u done)\n",
	   ins->num_split,
	   ins->num_split_leaf,
	   ins->num_split_already,
	   ins->num_split_pd,
	   ins->num_split_na,
	   ins->num_split_ed,
	   ins->num_split_done);
    printf("JSPLIT count = %u, %u candidates (%u leaf, %u already split, %u parent dependency, %u not active, %u edge dependency, %u done)\n",
	   ins->num_jsplit,
	   ins->num_jsplit_cand,
	   ins->num_jsplit_leaf,
	   ins->num_jsplit_already,
	   ins->num_jsplit_pd,
	   ins->num_jsplit_na,
	   ins->num_jsplit_ed,
	   ins->num_jsplit_done);
    printf("-------------------------\n");
    
    return true;
}

bool xg_instrumentation_print_operations(const XGInstrumentation* ins)
{
    printf("jcol:%u(%u), col:%u(%udone), noop:%u, split:%u(%uleaf)(%udone), jsplit:%u(%u)\n",
	   ins->num_jcol,
	   ins->num_jcol_done,
	   ins->num_col,
	   ins->num_col_done,
	   ins->num_noop,
	   ins->num_split,
	   ins->num_split_leaf,
	   ins->num_split_done,
	   ins->num_jsplit,
	   ins->num_jsplit_done);

    return true;
}

/*!
  \brief Increment the split counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_split(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_SPLIT))
    {
	ins->num_jsplit_done++;
    }
    else
    {
	ins->num_split_done++;
    }
}

/*!
  \brief Increment the leaf split counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_leaf_split(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_SPLIT))
    {
	ins->num_jsplit_leaf++;
    }
    else
    {
	ins->num_split_leaf++;
    }
}

/*!
  \brief Increment the double split counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_double_split(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_SPLIT))
    {
	ins->num_jsplit_already++;
    }
    else
    {
	ins->num_split_already++;
    }
}

/*!
  \brief Increment the parent dependent split counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_parent_dependent_split(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_SPLIT))
    {
	ins->num_jsplit_pd++;
    }
    else
    {
	ins->num_split_pd++;
    }
}

/*!
  \brief Increment the edge dependent split counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_edge_dependent_split(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_SPLIT))
    {
	ins->num_jsplit_ed++;
    }
    else
    {
	ins->num_split_ed++;
    }
}

/*!
  \brief Add to the split candidates counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.

  \param num_candidates The number of split candidates to add.
*/
void xg_instrumentation_add_split_candidates(XGInstrumentation* ins, unsigned int num_candidates)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_SPLIT))
    {
	ins->num_jsplit_cand += num_candidates;
    }
}

/*!
  \brief Add to the collapse candidates counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.

  \param num_candidates The number of collapse candidates to add.
*/
void xg_instrumentation_add_collapse_candidates(XGInstrumentation* ins, unsigned int num_candidates)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_COLLAPSE))
    {
	ins->num_jcol_cand += num_candidates;
    }
}

/*!
  \brief Increment the root collapse counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_root_collapse(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_COLLAPSE))
    {
	ins->num_jcol_root++;
    }
    else
    {
	ins->num_col_root++;
    }
}

/*!
  \brief Increment the tecc collapse counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_tecc_collapse(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_COLLAPSE))
    {
	ins->num_jcol_tecc++;
    }
    else
    {
	ins->num_col_tecc++;
    }
}

/*!
  \brief Increment the inactive sibling collapse counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_inactive_sibling_collapse(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_COLLAPSE))
    {
	ins->num_jcol_sna++;
    }
    else
    {
	ins->num_col_sna++;
    }
}

/*!
  \brief Increment the visible sibling collapse counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_visible_sibling_collapse(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_COLLAPSE))
    {
	ins->num_jcol_svis++;
    }
    else
    {
	ins->num_col_svis++;
    }
}

/*!
  \brief Increment the visible parent collapse counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_visible_parent_collapse(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_COLLAPSE))
    {
	ins->num_jcol_pvis++;
    }
    else
    {
	ins->num_col_pvis++;
    }
}

/*!
  \brief Increment the collapse counter within a given XGInstrumentation struct.

  \param ins A pointer to a XGInstrumentation struct.
*/
void xg_instrumentation_increment_collapse(XGInstrumentation* ins)
{
    if (xg_params_is_enabled(XG_PARAMS_JUMP_COLLAPSE))
    {
	ins->num_jcol_done++;
    }
    else
    {
	ins->num_col_done++;
    }
}

void xg_instrumentation_calc_stats(unsigned int num_samples, unsigned int* samples)
{
    unsigned int min = UINT_MAX;
    unsigned int max = 0;
    unsigned int tally = 0;
    float mean = 0.0;
    float standard_deviation = 0.0;
    float sum_of_squared_deviations = 0.0;

    unsigned int i = 0;

    for (i = 0 ; i < num_samples ; i++)
    {
	/* new min? */
	if (samples[i] < min)
	{
	    min = samples[i];
	}
	
	/* new max? */
	if (samples[i] > max)
	{
	    max = samples[i];
	}

	tally += samples[i];
    }

    //printf("tally = %u\n", tally);

    /* mean */
    mean = (float) tally / (float) num_samples;
    
    printf("min = %u\n", min);
    printf("max = %u\n", max);
    printf("mean = %f\n", mean);
    
    /* std dev */
    for (i = 0 ; i < num_samples ; i++)
    {
	float deviation;

	deviation = ((float) samples[i] - mean);
	
	sum_of_squared_deviations += deviation * deviation;
    }

    //printf("sum_of_squared_deviations = %f\n", sum_of_squared_deviations);

    standard_deviation = sqrt(sum_of_squared_deviations / (float) (num_samples - 1));
    
    printf("std dev = %f\n", standard_deviation);
}

void xg_instrumentation_calc_stats_float(unsigned int num_samples, float* samples)
{
    float min = FLT_MAX;
    float max = 0.0f;
    float tally = 0.0f;
    float mean = 0.0f;
    float standard_deviation = 0.0f;
    float sum_of_squared_deviations = 0.0f;

    unsigned int i = 0;

    for (i = 0 ; i < num_samples ; i++)
    {
	/* new min? */
	if (samples[i] < min)
	{
	    min = samples[i];
	}
	
	/* new max? */
	if (samples[i] > max)
	{
	    max = samples[i];
	}

	tally += samples[i];
    }
    //printf("tally = %u\n", tally);

    mean = tally / (float) num_samples;
    
    printf("min = %f\n", min);
    printf("max = %f\n", max);
    printf("mean = %f\n", mean);
    
    /* std dev */
    for (i = 0 ; i < num_samples ; i++)
    {
	float deviation;

	deviation = (samples[i] - mean);
	
	sum_of_squared_deviations += deviation * deviation;
    }

    //printf("sum_of_squared_deviations = %f\n", sum_of_squared_deviations);

    standard_deviation = sqrt(sum_of_squared_deviations / (float) (num_samples - 1));
    
    printf("std dev = %f\n", standard_deviation);
}

struct timeval* xg_instrumentation_get_time(void)
{
    struct timeval* t;
    
    t = (struct timeval*) malloc (sizeof(struct timeval));
    if (!t)
    {
	CL_ERROR("xg_instrumentation_get_time() : ERROR : out of memory\n");
	return NULL;
    }

    gettimeofday(t, NULL);

    /*
    printf("t: %us %ums\n",
	   (unsigned int) t->tv_sec,
	   (unsigned int) t->tv_usec );
    */

    return t;
}

unsigned int xg_instrumentation_calc_time(struct timeval* end, struct timeval* start)
{
    /* QUIRK FIX (session 20): this returned MICROseconds (the *1000000)
     * while every caller in demos/ printed the result with a "%u ms"
     * label - timings were reported 1000x inflated (an ~1ms silhouette
     * recompute displayed as "1145ms"). Compute exact microseconds,
     * return milliseconds. */
    return (((end->tv_sec - start->tv_sec) * 1000000) +
            (end->tv_usec - start->tv_usec)) / 1000;
}
