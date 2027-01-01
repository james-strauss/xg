/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Import a heightmap image and output a XGModel of the heightmap.
*/

#include <xg.h>

CLcontext*     clcontext;
CLmodel*       clmodel;

XGModel*       xgmodel;

char*          input_heightmap_filename;
char*          output_xgm_filename;

unsigned int   i,j;

int main(int argc, char** argv)
{
    CLmodel* heightmap_clmodel;
    FILE*    out_file;
    
    clioEnable(CLIO_VERBOSE);
    
    printf("%s\n", argv[0]);
    argv++; argc--;

    /* deal with the input */
    if (argc == 0)
    {
	printf("usage: xgheightmap <input_heightmap_filename> <output_xgm_filename>\n");
	exit(1);
    }
    
    while(argc > 0)
    {
	input_heightmap_filename = argv[0];
	printf("input_heightmap_filename:%s\n", input_heightmap_filename);
	argv++; argc--;
	output_xgm_filename = argv[0];
	printf("output_xgm_filename:%s\n", output_xgm_filename);
	argv++; argc--;
    }
    
    /* create a context */
    printf("Creating context\n");
    clcontext = clDefaultContext(clNewContext());

    /* create heightmap geometry from the heightmap image */
    printf("create heightmap geometry\n");
    heightmap_clmodel = clioLoadHeightmap(clcontext, input_heightmap_filename);
    
    /* copy the model */
    clmodel = clDefaultModel(clNewModel());
    clmodel = clCopyModel(clmodel, heightmap_clmodel);
    
    /* delete the clcontext */
    clDeleteContext(clcontext);
    
    /* correct the model */
    cluModelMergeMeshes(clmodel);
    cluMeshMergePrimitiveSets(clmodel->meshes[0]);    
    clmodel->meshes[0]->material_index = -1;

    /* centre the heightmap */
    /* 
       cluModelCentre(clmodel);
       cluModelScaleUnitCube(clmodel);
    */

    /* build the xgmodel */
    xgmodel = xg_model_default(xg_model_new());
    xg_model_build(xgmodel, clmodel, XG_COST_METRIC_TRIANGLE_QUALITY);

    /* save the xgm to a file */
    printf("Save the model to file : %s\n", output_xgm_filename);
    out_file = fopen(output_xgm_filename, "w");
    xg_model_write(xgmodel, out_file);
    fclose(out_file);
    
    
    return 0;
}
