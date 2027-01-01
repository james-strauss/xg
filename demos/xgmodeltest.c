/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Load a XGModel twice. Collapse one of them all the way to
  the minimal LOD, then split all the way back to the maximal LOD and
  make sure it is still identical to the original XGModel.
*/

#include <cl.h>
#include <clu.h>
#include <clio.h>

#include <xg.h>

XGModel*     xgmodel;
XGLod*       xglod;                  /* the lod to be split and collapsed */
XGLod*       xglod_control;          /* the lod kept at the original state, to be compared against */
XGList*      collapse_order;
XGListLink*  order_iterator;

FILE*        in_file;

unsigned int current_test;        /* no. of collapses to attempt on XGModel before splitting back to start */
unsigned int current_node;
unsigned int model_max_level;
unsigned int model_min_level;
unsigned int model_num_collapses;

unsigned int i;

/*!
  \todo In xgmodeltest.c, add tests that do more complicated stuff that
  just straight up and down. Not random, randomness is bad in tests
*/
int main(int argc, char** argv)
{
    xg_params_handler(argc, argv, "xgmodeltest", GL_TRUE, GL_FALSE);
    xg_params_enable(XG_PARAMS_VERBOSE);
    
    xgmodel = xg_model_default(xg_model_new());
    
    /* get the xgmodel */
    in_file = fopen(xg_params_input_filename(), "r");    
    if (in_file)
    {
	xg_model_read(xgmodel, in_file);
        fclose(in_file);
    }
    else
    {
	printf("Cant open file %s\n", xg_params_input_filename());
	exit(1);
    }

    /* test the xgmodel */
    if (!xg_model_test(xgmodel))
    {
	printf("%s : xgmodel failed initial test\n", __FILE__);
	exit(1);
    }
    else
    {
	printf("%s : xgmodel passed initial test\n", __FILE__);
    }
    
    /* get the xglod */
    xglod = xg_model_get_highest_LOD(xgmodel);
    
    /* test the xglod */
    if (!xg_lod_test(xglod))
    {
	printf("%s : xglod failed test\n", __FILE__);
	exit(1);
    }
    else
    {
	printf("%s : xglod passed test\n", __FILE__);
    }
    
    /* get the control xglod */
    xglod_control = xg_model_get_highest_LOD(xgmodel);
    
    /* test the control xglod */
    if (!xg_lod_test(xglod_control))
    {
	printf("%s : control xglod failed test\n", __FILE__);
	exit(1);
    }
    else
    {
	printf("%s : control xglod passed test\n", __FILE__);
    }
    
    /* compare the two initial xglod's, obviously they should be equal */
    if (!xg_lod_equal(xglod, xglod_control))
    {
	printf("%s : initial xglod and control xglod are different\n", __FILE__);
	exit(1);
    }
    else
    {
	printf("%s : xglod and control xglod are equal\n", __FUNCTION__);
    }
    
    /* print out some values */
    model_max_level = xg_model_max_level(xgmodel);
    model_min_level = xg_model_min_level(xgmodel);
    model_num_collapses = model_max_level - model_min_level;
    printf("model_max_level = %u, model_min_level = %u, model_num_collapses = %d\n", (unsigned int) model_max_level, (unsigned int) model_min_level, (unsigned int) model_num_collapses);
    

    /* starting tests */
    for (current_test = 0 ; current_test <= model_num_collapses ; current_test++)
    {
	printf("%s : collapsing %u edges\n", __FILE__, current_test);
	
	collapse_order = NULL;

	/* do the collapsing */
	for (i = 0 ; i < current_test ; i++)
	{
	    /* get the next edge to collapse */
 	    current_node = xg_lod_refine_remove_detail(xglod);
	    
	    /*
	      printf("! collapsed children ");
	      xg_list_print(xgmodel->merge_tree->nodes[current_node].children);
	      printf(" into parent %u\n", current_node);
	    */
	    
	    /* add the parent of the collapsed node to the list */
	    xg_list_add_item_end(collapse_order, current_node);
	    
	    /* test the lod */
	    /*
	    if (!xgLodTest(xglod))
	    {
		printf("%s : xglod failed test\n", __FILE__);
		exit(1);
	    }
	    else
	    {
		printf("%s : xglod passed test\n", __FILE__);
	    }
	    */
	}
	
	/* print the order */
	/*
	  xgPrintList(collapse_order);
	  printf("\n");
	*/
	
	/* do the spliting */
	for (i = current_test ; i > 0 ; i--)
	{
	    current_node = collapse_order->first->item;
	    
	    /*
	      printf("! splitting %u into children", (unsigned int) current_node);
	      xg_list_print(xgmodel->merge_tree->nodes[current_node].children);
	      printf("\n");
	    */
	    
	    xg_lod_node_split(xglod, current_node);
	    xg_list_remove_item(collapse_order, collapse_order->first, NULL);
	    
	    /* test the lod */
	    /*
	      if (!xgLodTest(xglod))
	    {
		printf("%s : xglod failed test\n", __FILE__);
		exit(1);
	    }
	    else
	    {
		printf("%s : xglod passed test\n", __FILE__);
	    }
	    */
	}
	
	/* test to make sure they are equal */
	if (!xg_lod_equal(xglod, xglod_control))
	{
	    printf("%s : xglod differs from xglod_control\n", __FILE__);
	    exit(1);
	}
	else
	{
	    printf("%s : xglod equals control xglod test passed\n", __FILE__);
	}
	
	/* cleanup */
	xg_list_delete(collapse_order);
    }
    
    printf("end testing\n");
    
    /* cleanup */
    xg_lod_delete(xglod);
    xg_model_delete(xgmodel);

    exit(0);
}
