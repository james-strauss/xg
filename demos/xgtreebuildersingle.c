/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : Build a XGModel file from an input mesh (.ply or
  other). This executable uses an experimental single pass algorithm
  for producing the XGModel. It is slower, produces a deeper merge
  tree but may produce refinements with lower error.
*/

#include <cl.h>
#include <clu.h>
#include <clio.h>
#include <xg.h>

#include <time.h>

/* \todo Timing is incomplete */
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

    /* init random */
    srand(time(NULL));

    /* turn off verbose messages */
    clioDisable(CLIO_VERBOSE);

    /* handle command line arguments */
    xg_params_handler(argc, argv, "xgtreebuildersingle", GL_TRUE, GL_TRUE);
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

    /* build the xgmodel and intralink the merge-tree */
    xgmodel = xg_model_default(xg_model_new());
    old_time = 0;
    xg_model_build_single_pass(xgmodel, clmodel, XG_COST_METRIC_LENGTH);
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
