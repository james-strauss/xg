#include <cl.h>
#include <clu.h>
#include <clio.h>
#include <xg.h>

int main(int argc, char **argv)
{
    FILE*           in_file;
    
    XGModel*        model;
    
    unsigned int    tecc_edges;

    struct timeval*    model_load_start_time;
    struct timeval*    model_load_end_time;
    unsigned int       model_load_total_time = 0;

    struct timeval*    test_tecc_start_time = 0;
    struct timeval*    test_tecc_end_time = 0;
    unsigned int       test_tecc_total_time = 0;

    xg_params_handler(argc, argv, "findteccedges", GL_TRUE, GL_FALSE);
    
    model = xg_model_default(xg_model_new());
    
    /* start time for model load */
    model_load_start_time = xg_instrumentation_get_time();

    /* read model */
    in_file = fopen(xg_params_input_filename(), "r");
    xg_model_read(model, in_file);
    fclose(in_file);
    
    /* end time for model load */
    model_load_end_time = xg_instrumentation_get_time();

    /* report time for model load */
    model_load_total_time = xg_instrumentation_calc_time(model_load_end_time, model_load_start_time);
    printf( "Load XGM in %fs\n",
	    (float) model_load_total_time / 1000000.0f);

#if 0
    /* test topology */
    if (!xg_topology_test(model->fine_topology))
    {
	CL_ERROR("initial fine topology test error\n");
	exit(1);
    }
#endif

    /* start time for tecc edge test */
    test_tecc_start_time = xg_instrumentation_get_time();

    /* test for tecc edges */
    tecc_edges = xg_topology_count_TECC_edges(model->fine_topology);

    /* end time for tecc edge test */
    test_tecc_end_time = xg_instrumentation_get_time();

    /* report time for test tecc */
    test_tecc_total_time = xg_instrumentation_calc_time(test_tecc_end_time, test_tecc_start_time);
    printf( "Found TECC edges in %fs\n",
	    (float) test_tecc_total_time / 1000000.0f);

    /* report stats on tecc edges */
    printf("no of tecc edges = %u\n",
	   tecc_edges);
    printf("total half edges = %u\n",
	   model->fine_topology->num_half_edges);
    printf("tecc percentage = %f%%\n",
	   (float) tecc_edges / (float) model->fine_topology->num_half_edges * 100.0f);

    /* cleanup */
    xg_model_delete(model);
    return 0;
}
