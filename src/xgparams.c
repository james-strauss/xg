/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions for dealing with the command line arguments common to
  many XG programs.
*/

#include <xg.h>

static CLenum       xg_params = XG_PARAMS_NONE;

static float        xg_screen_space_threshold = 0.0f;
static unsigned int xg_verbose_start = (unsigned int) -1;
static unsigned int xg_testing_start = (unsigned int) -1;

static unsigned int xg_min_roots = 3;

static unsigned int xg_jump_split_length = 0;
static unsigned int xg_jump_collapse_length = 0;
static float        xg_mesh_foldover_threshold = 90.0f;
static bool         xg_allow_partial_visibility = GL_FALSE;
static unsigned int xg_initial_node = (unsigned int)-1;
static char*        xg_input_filename = 0;
static char*        xg_output_filename = 0;

/*!
  \brief Enables a given parameter within the eXperimental Geometry Library

  \param e The parameter to enable.
*/
void xg_params_enable(CLenum e)
{
    xg_params |= e;
}

/*!
  \brief Disables a given parameter within the eXperimental Geometry Library

  \param e The parameter to disable.
*/
void xg_params_disable(CLenum e)
{
    xg_params &= ~e; 
}

/*!
  \brief Checks id a given parameter within the eXperimental Geometry Library is enabled.
  
  \param e The parameter to check.

  \returns True, if the parameter is enabled, false otherwise.
*/
bool xg_params_is_enabled(CLenum e)
{
    return CL_BOOLEAN(xg_params & e);
}

float xg_params_screen_space_threshold(void)
{
    return xg_screen_space_threshold;
}

unsigned int xg_params_verbose_start(void)
{
    return xg_verbose_start;
}

unsigned int xg_params_testing_start(void)
{
    return xg_testing_start;
}

unsigned int xg_params_min_roots(void)
{
    return xg_min_roots;
}

unsigned int xg_params_jump_split_length(void)
{
    return xg_jump_split_length;
}

unsigned int xg_params_jump_collapse_length(void)
{
    return xg_jump_collapse_length;
}

float xg_params_mesh_foldover_threshold(void)
{
    return xg_mesh_foldover_threshold;
}

bool xg_params_allow_partial_visibility(void)
{
    return xg_allow_partial_visibility;
}

unsigned int xg_params_initial_node(void)
{
    return xg_initial_node;
}

char* xg_params_input_filename(void)
{
    return xg_input_filename;
}

char* xg_params_output_filename(void)
{
    return xg_output_filename;
}

static void print_usage(char* program_name, bool input, bool output)
{
    printf("usage: %s ", program_name);
    
    if (input)
    {
	printf(" <input_filename>");
    }
    
    if (output)
    {
	printf(" <output_filename>");
    }
    
    printf("\n");
    printf("arguments:\n");
    printf("-v\t\tVerbose messages (or -v# to begin verbose messages at node #)\n");
    printf("-d\t\tDisplay data structure internals\n");
    printf("-t\t\tTest data structures and operations (or -t# to begin testing at node #)\n");
    printf("-f\t\tPrint messages on entry and exit from all functions (can be very verbose)\n");
    printf("-r#\t\tMinimum number of roots in the merge tree (# >= 2)\n");
    printf("-js#\t\tJump Split length (# generations)\n");
    printf("-jc#\t\tJump Collapse length (# generations)\n");
    printf("-m#\t\tMesh foldover threshold (# degrees)\n");
    printf("-s#\t\tScreen space threshold (# units)\n"); 
    printf("-p\t\tAllow partial visibility\n");
    printf("-n\t\tInitial Node in xgtreeviewer\n");
}

/*!
  \brief Prints the state of all internal parameters of the eXperimental
  Geometry library.

  \return True, if the print preforms correctly, false otherwise.
*/
bool xg_params_print(void)
{
    printf("xg_params:\n");
    clPrintEnum(&xg_params);
    
    XG_DEBUGPRINT("xg_verbose_flag = true\n");
        
    printf("xg_verbose_start = %u\n", (unsigned int) xg_verbose_start);  

    if (xg_params_is_enabled(XG_PARAMS_DISPLAY))
    {
	printf("xg_display_params = true\n");
    }
    else
    {
	printf("xg_display_params = false\n");
    }
    
    if (xg_params_is_enabled(XG_PARAMS_TESTING))
    {
	printf("xg_testing_params = true\n");
    }
    else
    {
	printf("xg_testing_params = false\n");
    }

    printf("xg_testing_start = %u\n", (unsigned int) xg_testing_start);
    
    if (xg_params_is_enabled(XG_PARAMS_PRINTFUNC))
    {
	printf("xg_printfunc_params = true\n");
    }
    else
    {
	printf("xg_printfunc_params = false\n");
    }

    printf("xg_min_roots = %u\n", (unsigned int) xg_min_roots);

    if (xg_params_is_enabled(XG_PARAMS_JUMP_SPLIT))
    {
	printf("xg_jump_split_length = %u\n", (unsigned int) xg_jump_split_length);
    }
    else
    {
	printf("jump_split disabled\n");
    }
    
    if (xg_params_is_enabled(XG_PARAMS_JUMP_COLLAPSE))
    {
	printf("xg_jump_collapse_length = %u\n", (unsigned int) xg_jump_collapse_length);
    }
    else
    {
	printf("jump_collapse disabled\n");
    }

    printf("xg_mesh_foldover_threshold = %f\n", xg_mesh_foldover_threshold);
    printf("xg_screen_space_threshold = %f\n", xg_screen_space_threshold);
    
    if (xg_allow_partial_visibility)
    {
	printf("xg_allow_partial_visibility = true\n");
    }
    else
    {
	printf("xg_allow_partial_visibility = false\n");
    }

    printf("xg_input_filename:%s\n", xg_input_filename);
    printf("xg_output_filename:%s\n", xg_output_filename);

    return true;
}

/*!
  \brief Function that reads the command line used to execute any program
  from the XG library. Used to recognise command line arguments relating to
  the library.

  \todo Use getopt_long(), also check linux programming guide for the chapter on this

  \todo Added XG_PARAMS_INSTRUMENTATION but not implemented.
*/
void xg_params_handler(int argc, char **argv, char* program_name, bool input, bool output)
{
    argv++; argc--;
    
    while((argc > 0 ) && (argv[0][0] == '-'))
    {
	if (argv[0][1] == 'v')
	{
	    if (argv[0][2] != '\0')
	    {
		xg_verbose_start = atoi(&argv[0][2]);
	    }
	    else
	    {
		xg_params_enable(XG_PARAMS_VERBOSE);
	    }
	}
	
	if (argv[0][1] == 'd')
	{
	    xg_params_enable(XG_PARAMS_DISPLAY);
	}
	
	if (argv[0][1] == 't')
	{
	    if (argv[0][2] != '\0')
	    {
		xg_testing_start = atoi(&argv[0][2]);
	    }
	    else
	    {
		xg_params_enable(XG_PARAMS_TESTING);
	    }
	}

	if (argv[0][1] == 'f')
	{
	    xg_params_enable(XG_PARAMS_PRINTFUNC);
	}

	if (argv[0][1] == 'r')
	{
	    xg_min_roots = atoi(&argv[0][2]);
	}
	
	if (argv[0][1] == 'j')
	{
	    if (argv[0][2] == 's')
	    {
		xg_params_enable(XG_PARAMS_JUMP_SPLIT);
		xg_jump_split_length = atoi(&argv[0][3]);
	    }
	    
	    if (argv[0][2] == 'c')
	    {
		xg_params_enable(XG_PARAMS_JUMP_COLLAPSE);
		xg_jump_collapse_length = atoi(&argv[0][3]);
	    }
	}
	
	if (argv[0][1] == 'm')
	{
	    xg_mesh_foldover_threshold = atof(&argv[0][2]);
	}

	if (argv[0][1] == 's')
	{
	    xg_screen_space_threshold = atof(&argv[0][2]);
	}
	
	if (argv[0][1] == 'p')
	{
	    xg_allow_partial_visibility = true;
	}

	if (argv[0][1] == 'n')
	{
	    xg_initial_node = atoi(&argv[0][2]);
	}
	
	argv++; argc--;  
    }
    
    if (input)
    {
	if (argc > 0)
	{
	    xg_input_filename = argv[0];
	    argv++; argc--; 
	}
	else
	{
	    print_usage(program_name, input, output);
	    exit(1);
	}
    }
    
    if (output)
    {
	if (argc > 0)
	{
	    xg_output_filename = argv[0];
	    argv++; argc--; 
	} 
	else
	{
	    print_usage(program_name, input, output);
	    exit(1); 
	}
    }

    if (xg_params_is_enabled(XG_PARAMS_VERBOSE))
    {
	xg_params_print();
    }
}    

