/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Multiple refinements of a specified XGModel while orbiting
  the y-axis.
*/

#include <sys/time.h>
#include <sys/resource.h>
#include <unistd.h>

#include <string.h>

#include <cl.h>
#include <clu.h>
#include <clio.h>
#include <xg.h>

/*! \todo In xgresults.c, doesnt make a xgview */

int main(int argc, char **argv)
{
    FILE*              in_file;
    
    XGModel*           model = 0;
    XGLod*             master_lod = 0;
    
    XGView             view;
    XGView             master_view;
    XGInstrumentation* ins;
    CLnormal           axis;
    
    struct rusage      r;
    double             usr_time_start = 0.0f;
    double             usr_time_stop = 0.0f;
    double             usr_time_tally = 0.0f;
    double             sys_time_start = 0.0f;
    double             sys_time_stop = 0.0f;
    double             sys_time_tally = 0.0f;
    
    unsigned int       i;

    float              angle_of_rotation = CL_PI / 2.0f;
    float              current_angle = 0.0f;
    
    unsigned int       num_rotations = 50;
    
    xg_params_handler(argc, argv, "xgresults", GL_TRUE, GL_FALSE);
    
    /* read model */ 
    model = xg_model_default(xg_model_new());
    in_file = fopen(xg_params_input_filename(), "r");
    xg_model_read(model, in_file);
    
    /* make XGView */
    
    /* make XGInstrumentation */
    ins = xg_instrumentation_default(xg_instrumentation_new());
    
    /* get original lod */
    master_lod = xg_model_get_lowest_LOD(model);
    xg_lod_refine(master_lod, &master_view, ins);
    
    /* get y axis */
    cluSetNormal(&axis, 0, 1, 0);
    
    for ( i = 0 ; i <= num_rotations ; i++)
    {
	current_angle = current_angle + angle_of_rotation;
	printf("current angle = %f\n", current_angle);
	
	/* rotate frustum */
	view.xg_view_rotate(current_angle, &axis);
	
	/* get start time */
	getrusage(RUSAGE_SELF, &r);
	usr_time_start = (double) r.ru_utime.tv_sec + (((double) r.ru_utime.tv_usec) / 1000000.0f);
	sys_time_start = (double) r.ru_stime.tv_sec + (((double) r.ru_stime.tv_usec) / 1000000.0f);
	
	/* refine LOD */
	xg_lod_refine(master_lod, &view, ins);
	
	/* get stop time */
	getrusage(RUSAGE_SELF, &r);
	usr_time_stop = (double) r.ru_utime.tv_sec + (((double) r.ru_utime.tv_usec) / 1000000.0f);
	sys_time_stop = (double) r.ru_stime.tv_sec + (((double) r.ru_stime.tv_usec) / 1000000.0f);
	
	/* tally times */
	usr_time_tally += usr_time_stop - usr_time_start;
	sys_time_tally += sys_time_stop - sys_time_start;
    }
    
    printf("times, usr = %f, sys = %f, total = %f\n", usr_time_tally, sys_time_tally, usr_time_tally + sys_time_tally);
    
    return 0;
}
