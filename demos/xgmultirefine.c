/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : 
*/

#include <xg.h>

#define NUM_REFINEMENTS 5
#define ANGLE_INCREMENT 10

/* \todo xglodtest.c doesnt yet make a XGView */
int main(int argc, char **argv)
{
    FILE*              in_file;
    
    XGModel*           model;
    XGLod*             max_lod;
    XGInstrumentation* ins;
    XGView*            view;

    unsigned int       i;

    float              angle;
    CLvertex           camera_position;

    /* init glut to use glut timing */
    glutInit(&argc, argv);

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

    /* print ins operations summary */
    xg_instrumentation_print_operations(ins);

    /* get lod view */
    view = xg_view_default(xg_view_new());
    view = xg_view_LOD_setup(view);

    angle = 0;
    for (i = 0 ; i < NUM_REFINEMENTS ; i++)
    {
	angle = i * ANGLE_INCREMENT;

	printf("refinement %u : angle = %f\n",
	       i,
	       angle);
	
	/* create a camera position */
	cluSetVertex(&camera_position,
		     sin(CL_DEG2RAD(angle)),
		     0.0f,
		     cos(CL_DEG2RAD(angle)));

	/* update view position */
	view->xg_view_set_position(&camera_position);

	/* refine */
	xg_lod_refine(max_lod, view, ins);
	
#if 0
	/* print ins */
	xg_instrumentation_print(ins);
#endif

#if 1
	/* print ins operations summary and reset it */
	xg_instrumentation_print_operations(ins);
	xg_instrumentation_default(ins);
#endif

#if 1
	/* print lod details */
	printf("%u/%uv, %u/%ue, %u/%up\n",
	       xg_lod_get_level(max_lod),
	       xg_model_max_level(model),
	       xg_topology_get_num_uncollapsed_edges(max_lod->topology),
	       xg_topology_get_num_uncollapsed_edges(model->fine_topology),
	       max_lod->num_active_polygons,
	       max_lod->size_active_polygons);
#endif
	
#if 0
	printf("%u & %u & %u & %f \n",
	       xg_lod_get_level(max_lod),
	       xg_topology_get_num_uncollapsed_edges(max_lod->topology),
	       max_lod->num_active_polygons,
	       (float) max_lod->num_active_polygons / (float) max_lod->size_active_polygons * 100.0f);
#endif
	
#if 0
	/* print triangle quality */
	xg_lod_print_triangle_quality(max_lod);
#endif
	
#if 0
	/* print vertex degree */
	xg_lod_print_vertex_degree(max_lod);
#endif

    }


    /* cleanup */
    //xg_instrumentation_delete(ins);
    xg_view_delete(view);
    xg_model_delete(model);
    xg_lod_delete(max_lod);
    
    return 0;
}
