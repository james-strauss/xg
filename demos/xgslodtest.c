/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org/

  $Revision: 519 $
  $Date: 2009-09-24 17:06:39 +0800 (Thu, 24 Sep 2009) $

  Purpose : A test application that loads a specified XGModel from
  disk and produces one silhouette lod refinement.
*/

#include <xg.h>

/* \todo xglodtest.c doesnt yet make a XGView */
int main(int argc, char **argv)
{
    FILE*              in_file;

    float*             light_position;
    
    XGModel*           model;
    XGLod*             slod;
    XGView*            silhouette_view;
    XGInstrumentation* ins;

    struct timeval*    model_load_start_time;
    struct timeval*    model_load_end_time;
    unsigned int       model_load_total_time = 0;

    struct timeval*    init_slod_start_time = 0;
    struct timeval*    init_slod_end_time = 0;
    unsigned int       init_slod_total_time = 0;

    struct timeval*    refine_slod_start_time = 0;
    struct timeval*    refine_slod_end_time = 0;
    unsigned int       refine_slod_total_time = 0;

    /* handle command line params */
    xg_params_handler(argc, argv, "xglodtest", GL_TRUE, GL_FALSE);

    /* start load timer */
    model_load_start_time = xg_instrumentation_get_time();
    
    /* load model */
    model = xg_model_default(xg_model_new());
    in_file = fopen(xg_params_input_filename(), "r");

    /* read xgmodel from disk */
    xg_model_read(model, in_file);

    /* close file */
    fclose(in_file);

    /* end load timer */
    model_load_end_time = xg_instrumentation_get_time();

    /* calc total load time */
    model_load_total_time = xg_instrumentation_calc_time(model_load_end_time, model_load_start_time);
    printf( "Load XGM in %fs\n",
	    (float) model_load_total_time / 1000000.0f);

    /* ------ now start to refine SLOD ------ */

    /* setup a light */
    light_position = (float*) malloc ( 3 * sizeof(float) );
    light_position[0] = 0.0f;
    light_position[1] = 0.0f;
    light_position[2] = 1.0f;

    /* create the XGView */
    silhouette_view = xg_view_silhouette_setup(xg_view_new());

    /* setup the XGView */
    silhouette_view->xg_view_set_position((CLvertex*) light_position );

    /* create a XGInstrumentation */
    ins = xg_instrumentation_default(xg_instrumentation_new());

    /* start init slod timer */
    init_slod_start_time = xg_instrumentation_get_time();

    /* get highest LOD as starting point for refinement */
    slod = xg_model_get_highest_LOD(model);

    /* end init slod timer */
    init_slod_end_time = xg_instrumentation_get_time();

    /* calc total time for slod init */
    init_slod_total_time = xg_instrumentation_calc_time(init_slod_end_time, init_slod_start_time);
    printf( "Init SLOD in %fs\n",
	    (float) init_slod_total_time / 1000000.0f);

    /* start refine slod timer */
    refine_slod_start_time = xg_instrumentation_get_time();

    /* refine the slod */
    xg_lod_refine(slod, silhouette_view, ins);

    /* end refine slod timer */
    refine_slod_end_time = xg_instrumentation_get_time();

    /* calc total time for slod refine */
    refine_slod_total_time = xg_instrumentation_calc_time(refine_slod_end_time, refine_slod_start_time);
    printf( "Refine SLOD in %fs\n",
	    (float) refine_slod_total_time / 1000000.0f);

    /* cleanup */
    free(light_position);
    xg_lod_delete(slod);
    xg_model_delete(model);
    xg_view_delete(silhouette_view);
    xg_instrumentation_delete(ins);

    return 0;
}
