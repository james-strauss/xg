/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 523 $
  $Date: 2009-09-27 17:11:06 +0800 (Sun, 27 Sep 2009) $

  Purpose : Build a XGModel file from an input mesh. (.ply or
  other). This executable uses the well-understood multiple pass
  algorithm. It runs faster and produces a merge tree that is
  shallower.
*/

#include <cl.h>
#include <clu.h>
#include <clio.h>
#include <xg.h>

#include <time.h>

int main(int argc, char **argv)
{
    CLcontext*        clcontext;
    CLmodel*          clmodel;
    
    XGModel*          xgmodel;

    unsigned int      old_time;
    unsigned int      new_time;
    unsigned int      load_time;
    unsigned int      build_time;
    unsigned int      save_time;

    unsigned int      metric_choice = (unsigned int) -1;

    /* init random */
    srand(time(NULL));

    /* turn off verbose messages */
    clioDisable(CLIO_VERBOSE);

    /* handle command line arguments */
    xg_params_handler(argc, argv, "xgtreebuilder", GL_TRUE, GL_TRUE);
    if (xg_params_is_enabled(XG_PARAMS_VERBOSE))
    {
	xg_params_print();
    }

    /* loading context */
    clcontext = clDefaultContext(clNewContext());
    old_time = 0;
    clioLoadModel(clcontext, xg_params_input_filename());
    new_time = 0;
    load_time = new_time - old_time;
    
    /* copy the model */
    clmodel = clDefaultModel(clNewModel());
    clmodel = clCopyModel(clmodel, clcontext->models[0]);

    /* correct the model */
    cluModelMergeMeshes(clmodel);
    cluMeshMergePrimitiveSets(clmodel->meshes[0]);    
    cluMeshCentre(clmodel->meshes[0]);
    cluMeshScaleUnitCube(clmodel->meshes[0]);
    clmodel->meshes[0]->material_index = -1;

    /* get the edge cost metric from the user */
    while (metric_choice > 8)
    {
	printf("- EDGE COST METRICS ----\n");
	printf("0 - XG_COST_METRIC_RANDOM\n");
	printf("1 - XG_COST_METRIC_NUMERIC\n");
	printf("2 - XG_COST_METRIC_LENGTH\n");
	printf("3 - XG_COST_METRIC_DEPTH\n");
	printf("4 - XG_COST_METRIC_CONES\n");
	printf("5 - XG_COST_METRIC_VERTEX_BOUNDS\n");
	printf("6 - XG_COST_METRIC_TRIANGLE_BOUNDS\n");
	printf("7 - XG_COST_METRIC_CENTROID\n");
	printf("8 - XG_COST_METRIC_TRIANGLE_QUALITY\n");

	scanf("%u", &metric_choice);

	switch (metric_choice)
	{
	case XG_COST_METRIC_RANDOM:
	    printf("XG_COST_METRIC_RANDOM\n");
	    break;
	case XG_COST_METRIC_NUMERIC:
	    printf("XG_COST_METRIC_NUMERIC\n");
	    break;
	case XG_COST_METRIC_LENGTH:
	    printf("XG_COST_METRIC_LENGTH\n");
	    break;
	case XG_COST_METRIC_DEPTH:
	    printf("XG_COST_METRIC_DEPTH\n");
	    break;
	case XG_COST_METRIC_CONES:
	    printf("XG_COST_METRIC_CONES\n");
	    break;
	case XG_COST_METRIC_VERTEX_BOUNDS:
	    printf("XG_COST_METRIC_VERTEX_BOUNDS\n");
	    break;
	case XG_COST_METRIC_TRIANGLE_BOUNDS:
	    printf("XG_COST_METRIC_TRIANGLE_BOUNDS\n");
	    break;
	case XG_COST_METRIC_CENTROID:
	    printf("XG_COST_METRIC_CENTROID\n");
	    break;
	case XG_COST_METRIC_TRIANGLE_QUALITY:
	    printf("XG_COST_METRIC_TRIANGLE_QUALITY\n");
	    break;
	default:
	    printf("UNKNOWN METRIC %u\n", metric_choice);
	    exit(1);
	    break;
	}
    }

    /* build the xgmodel and intralink the merge-tree */
    xgmodel = xg_model_default(xg_model_new());
    old_time = 0;
    
    xg_model_build(xgmodel, clmodel, metric_choice);
    
    new_time = 0;
    build_time = new_time - old_time;

    /* save model to file */
    if (xg_params_output_filename())
    {
	FILE* out_file;
	
	out_file = fopen(xg_params_output_filename(), "w");
	
	printf("Save the model to file : %s\n", xg_params_output_filename());
	old_time = 0;
	xg_model_write(xgmodel, out_file);
	new_time = 0;
	save_time = new_time - old_time;

	fclose(out_file);
    }

    if (xg_params_is_enabled(XG_PARAMS_DISPLAY))
    {
	xg_model_print(xgmodel);
    }

    /* print times */
    printf("load_time = %u, build_time = %u, save_time = %u\n",
	   load_time,
	   build_time,
	   save_time);

    /* cleanup */    
    CL_PRINTF("delete context\n");
    clDeleteContext(clcontext);
    
    CL_PRINTF("delete clmodel\n");
    clDeleteModel(clmodel);

    CL_PRINTF("delete xgmodel\n");
    xg_model_delete(xgmodel);

    return 0;
}
