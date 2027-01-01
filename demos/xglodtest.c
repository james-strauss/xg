/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : Load a XGModel from disk and attempt to refine the minimal
  and maximal LODs.
*/

#include <xg.h>

/* \todo xglodtest.c doesnt yet make a XGView */
/* \todo Timing is incomplete */
int main(int argc, char **argv)
{
    FILE*        in_file;
    
    XGModel*     model;
    XGLod*       min_lod;
    XGLod*       max_lod;

    unsigned int old_time;
    unsigned int new_time;
    unsigned int load_time;
    unsigned int min_time;
    unsigned int max_time;

    /* handle command line params */
    xg_params_handler(argc, argv, "xglodtest", GL_TRUE, GL_FALSE);

    model = xg_model_default(xg_model_new());
    in_file = fopen(xg_params_input_filename(), "r");

    /* read xgmodel from disk */
    printf("Read .xgm from disk\n");
    old_time = 0;
    xg_model_read(model, in_file);
    new_time = 0;
    load_time = new_time - old_time;
    printf("done\n");

    /* close file */
    fclose(in_file);
    
    /* get minimal LOD */
    printf("Construct minimal LOD\n");
    old_time = 0;
    min_lod = xg_model_get_lowest_LOD(model);
    new_time = 0;
    min_time = new_time - old_time;
    printf("done\n");
    printf("min active nodes = %u\n", min_lod->active_nodes->length);
    

    /* get maximal LOD */
    printf("Construct maximum LOD\n");
    old_time = 0;
    max_lod = xg_model_get_highest_LOD(model);
    new_time = 0;
    max_time = new_time - old_time;
    printf("done\n");
    printf("max active nodes = %u\n", max_lod->active_nodes->length);

    /* print times */
    printf("load_time = %u\n", load_time);
    printf("min_time = %u\n", min_time);
    printf("max_time = %u\n", max_time);

    /* cleanup */
    xg_model_delete(model);
    xg_lod_delete(min_lod);
    xg_lod_delete(max_lod);
    
    return 0;
}
