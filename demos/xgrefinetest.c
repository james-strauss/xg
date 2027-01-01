/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : Load a XGModel from disk. Refine it using a LOD
  view. Print details of the refinement and the resulting mesh
  geometry.
*/

#include <xg.h>

int main(int argc, char **argv)
{
    FILE*              in_file;
    
    XGModel*           model;
    XGLod*             max_lod;
    XGInstrumentation* ins;
    XGView*            view;

    /* handle command line params */
    xg_params_handler(argc, argv, "xgrefinetest", GL_TRUE, GL_FALSE);

    model = xg_model_default(xg_model_new());
    in_file = fopen(xg_params_input_filename(), "r");

    /* read xgmodel from disk */
    xg_model_read(model, in_file);

    /* close file */
    fclose(in_file);
    
    /* get maximal LOD */
    max_lod = xg_model_get_highest_LOD(model);

#if 0
    /* print triangle quality */
    xg_lod_print_triangle_quality(max_lod);

    /* print vertex degree */
    xg_lod_print_vertex_degree(max_lod);
#endif

    /* get ins */
    ins = xg_instrumentation_default(xg_instrumentation_new());

    /* get lod view */
    view = xg_view_default(xg_view_new());
    view = xg_view_LOD_setup(view);

    /* refine */
    xg_lod_refine(max_lod, view, ins);

    /* print ins */
    printf("-------------------\n");
    xg_instrumentation_print(ins);

    /* print lod details */
    printf("%u/%uv, %u/%ue, %u/%up\n",
	   xg_lod_get_level(max_lod),
	   xg_model_max_level(model),
	   xg_topology_get_num_uncollapsed_edges(max_lod->topology),
	   xg_topology_get_num_uncollapsed_edges(model->fine_topology),
	   max_lod->num_active_polygons,
	   max_lod->size_active_polygons);
    
    printf("%u & %u & %u & %f \n",
	   xg_lod_get_level(max_lod),
	   xg_topology_get_num_uncollapsed_edges(max_lod->topology),
	   max_lod->num_active_polygons,
	   (float) max_lod->num_active_polygons / (float) max_lod->size_active_polygons * 100.0f);

    /* print triangle quality */
    xg_lod_print_triangle_quality(max_lod);

    /* print vertex degree */
    xg_lod_print_vertex_degree(max_lod);

    /* cleanup */
    //xg_instrumentation_delete(ins);
    xg_view_delete(view);
    xg_model_delete(model);
    xg_lod_delete(max_lod);
    
    return 0;
}
