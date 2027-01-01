/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Build a XGTopology for a given input model (.ply or
  other). Reports number of half-edges produced and the number of TECC
  edges present.
*/

#include <cl.h>
#include <clu.h>
#include <clio.h>
#include <xg.h>

int main(int argc, char **argv)
{
    CLcontext*        clcontext;
    CLmodel*          clmodel;
    
    XGModel*          xgmodel;

    /* turn off verbose messages */
    clioDisable(CLIO_VERBOSE);

    /* handle command line arguments */
    xg_params_handler(argc, argv, "xgtopologytest", true, false);
    if (xg_params_is_enabled(XG_PARAMS_VERBOSE))
    {
	xg_params_print();
    }

    /* loading context */
    clcontext = clDefaultContext(clNewContext());
    clioLoadModel(clcontext, xg_params_input_filename());
    
    /* copy the model */
    clmodel = clDefaultModel(clNewModel());
    clmodel = clCopyModel(clmodel, clcontext->models[0]);

    /* correct the model */
    cluModelMergeMeshes(clmodel);
    cluMeshMergePrimitiveSets(clmodel->meshes[0]);    
    cluMeshCentre(clmodel->meshes[0]);
    cluMeshScaleUnitCube(clmodel->meshes[0]);
    clmodel->meshes[0]->material_index = -1;

    /* build a topology inside the xgmodel */
    xgmodel = xg_model_default(xg_model_new());
    xg_topology_build(xgmodel, clmodel);

    /* test fine_topology */
    if (!xg_topology_test(xgmodel->fine_topology))
    {
	CL_ERROR("build produced an incorrect initial fine_topology\n");
	exit(1);
    }

    /* test coarse_topology */
    if (!xg_topology_test(xgmodel->coarse_topology))
    {
	CL_ERROR("build produced an incorrect initial coarse_topology\n");
	exit(1);
    }

    /* do stuff! */
    printf("topology->num_half_edges = %u\n",
	   xgmodel->fine_topology->num_half_edges);

    {
	unsigned int num_tecc_edges;
	
	num_tecc_edges = xg_topology_count_TECC_edges(xgmodel->fine_topology);
	
	printf("TECC edges in topology = %u (%f percent)\n",
	       num_tecc_edges,
	       (float) num_tecc_edges / (float) xgmodel->fine_topology->num_half_edges * 100.0f);
    }

    /* cleanup */    
    CL_PRINTF("delete context\n");
    clDeleteContext(clcontext);
    
    CL_PRINTF("delete clmodel\n");
    clDeleteModel(clmodel);

    CL_PRINTF("delete xgmodel\n");
    xg_model_delete(xgmodel);

    return 0;
}
