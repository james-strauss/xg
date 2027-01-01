/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 523 $
  $Date: 2009-09-27 17:11:06 +0800 (Sun, 27 Sep 2009) $

  Purpose : Print the contents of a XGModel file.
*/

#include <cl.h>
#include <clu.h>
#include <clio.h>
#include <xg.h>

#include <time.h>

int main(int argc, char **argv)
{
    XGModel*          xgmodel;
    FILE*             in_file;

    /* init random */
    srand(time(NULL));

    /* turn off verbose messages */
    clioDisable(CLIO_VERBOSE);

    /* handle command line arguments */
    xg_params_handler(argc, argv, "xgtreeprint", GL_TRUE, GL_FALSE);
    if (xg_params_is_enabled(XG_PARAMS_VERBOSE))
    {
	xg_params_print();
    }

    /* open the file and read the xgmodel */
    in_file = fopen(xg_params_input_filename(), "r");
    if (in_file)
    {
	xgmodel = xg_model_default(xg_model_new());
	xg_model_read(xgmodel, in_file);
	fclose(in_file);
    }
    else
    {
	CL_ERROR("Cant open file %s\n", xg_params_input_filename());
	exit(1);
    }

    /* print out some other useful data */
    printf("sizeof(unsigned int) = %lu\n", sizeof(unsigned int) );

    /* print the model */
    xg_model_print(xgmodel);

    /* cleanup */    
    CL_PRINTF("delete xgmodel\n");
    xg_model_delete(xgmodel);

    return 0;
}
