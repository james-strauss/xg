/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : Load a XGModel from disk and then measure the time
  required to create every LOD from scratch.
*/

#include <xg.h>

int main(int argc, char **argv)
{
    FILE*        in_file;
    
    XGModel*     model;
    XGLod*       lod = 0;

    unsigned int max_level;
    unsigned int min_level;
    unsigned int i;

    struct timeval* old_time;
    struct timeval* new_time;
    unsigned int load_time;

    /* handle command line params */
    xg_params_handler(argc, argv, "xglodtest", GL_TRUE, GL_FALSE);

    model = xg_model_default(xg_model_new());
    in_file = fopen(xg_params_input_filename(), "r");

    /* read xgmodel from disk */
    printf("Read .xgm from disk\n");
    old_time = xg_instrumentation_get_time();
    xg_model_read(model, in_file);
    new_time = xg_instrumentation_get_time();
    load_time = xg_instrumentation_calc_time( new_time, old_time );
    printf( "loaded in %u ms\n", load_time );

    /* close file */
    fclose(in_file);

    /* print LOD min and max levels */
    min_level = xg_model_min_level( model );
    max_level = xg_model_max_level( model );
    printf( "XGModel min level %u, max level %u\n", min_level, max_level );


#if 0
    /* get every LOD from scratch */
    for ( i = max_level ; i > min_level ; i-- )
    {
        //printf( "Construct LOD %u\n", i );
	old_time = xg_instrumentation_get_time();
	lod = xg_model_get_LOD( model, i );
	new_time = xg_instrumentation_get_time();
	load_time = xg_instrumentation_calc_time( new_time, old_time );
	printf("%u\t%u\n", i, load_time);

	xg_lod_delete(lod);
    }
#endif

#if 1
    /* get original LOD and then refine all others */
    for ( i = max_level ; i > min_level ; i-- )
    {
      	old_time = xg_instrumentation_get_time();
	if (!lod)
	{
	    lod = xg_model_get_LOD( model, i );
	}
	else
	{
	    /* refine existing LOD */
	    //printf( "refine\n" );
	    xg_lod_refine_remove_detail( lod );
	}    
	new_time = xg_instrumentation_get_time();
	load_time = xg_instrumentation_calc_time( new_time, old_time );
	printf("%u\t%u\n", i, load_time);
    }
#endif

    /* cleanup */
    xg_model_delete(model);
    
    return 0;
}
