/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : Load a XGModel and generate statistics about the
  merge-tree within.
*/

#include <cl.h>
#include <clu.h>
#include <clio.h>
#include <xg.h>

#define MAX_DEPTH 64

XGModel*         xgmodel;

FILE*            in_file;

void init(void)
{
    /* load the XGModel from a file */
    in_file = fopen(xg_params_input_filename(), "r");
    xgmodel = xg_model_default(xg_model_new());
    xg_model_read(xgmodel, in_file);
    fclose(in_file);
}

void node_depth(unsigned int node_index, unsigned int depth, unsigned int* node_depths)
{
    //printf("node %u depth %u\n", node_index, depth);
    node_depths[node_index] = depth;
    //printf("done\n");

    if (!xg_node_is_leaf(&xgmodel->merge_tree->nodes[node_index]))
    {
	node_depth(xgmodel->merge_tree->nodes[node_index].children[0], depth +1, node_depths);
	node_depth(xgmodel->merge_tree->nodes[node_index].children[1], depth +1, node_depths);
    }
}

void count_node_depths(void)
{
    unsigned int* node_depths;
    unsigned int  i;
    unsigned int  j;
    XGNode*       nodes;
    XGListLink*   iterator;

    nodes = xgmodel->merge_tree->nodes;

    /* init the node depths array */
    node_depths = (unsigned int*) malloc (xgmodel->merge_tree->num_nodes * sizeof(unsigned int));
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	node_depths[i] = 0;
    }

    /* superroot node is depth 0 */
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	if (nodes[i].type == XG_NODE_TYPE_SUPERROOT)
	{
	    //printf("node %u is superroot, depth 0\n", i);
	    node_depths[i] = 0;
	}
    }
    
    /* iterate through superroot children, these are depth 1 */
    for (iterator = xgmodel->merge_tree->superroot_children->first ; iterator ; iterator = iterator->next)
    {
	node_depth(iterator->item, 1, node_depths);
    }
    
    for (i = 0 ; i < UINT_MAX ; i++)
    {
	unsigned int count_of_depth_i = 0;

	for (j = 0 ; j < xgmodel->merge_tree->num_nodes ; j++)
	{
	    if (node_depths[j] == i)
	    {
		count_of_depth_i++;
	    }
	}
	
	printf("%u %u\n", i, count_of_depth_i);
	
	if (!count_of_depth_i)
	{
	    break;
	}
    }
}

void count_node_depths_results(void)
{
    unsigned int* node_depths;
    unsigned int  i;
    unsigned int  j;
    XGNode*       nodes;
    XGListLink*   iterator;
    unsigned int  total_node_count = 0;

    nodes = xgmodel->merge_tree->nodes;

    /* init the node depths array */
    node_depths = (unsigned int*) malloc (xgmodel->merge_tree->num_nodes * sizeof(unsigned int));
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	node_depths[i] = 0;
    }

    /* superroot node is depth 0 */
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	if (nodes[i].type == XG_NODE_TYPE_SUPERROOT)
	{
	    //printf("node %u is superroot, depth 0\n", i);
	    node_depths[i] = 0;
	}
    }
    
    /* iterate through superroot children, these are depth 1 */
    for (iterator = xgmodel->merge_tree->superroot_children->first ; iterator ; iterator = iterator->next)
    {
	node_depth(iterator->item, 1, node_depths);
    }
    
    for (i = 0 ; i < UINT_MAX ; i++)
    {
	unsigned int count_of_depth_i = 0;

	for (j = 0 ; j < xgmodel->merge_tree->num_nodes ; j++)
	{
	    if (node_depths[j] == i)
	    {
		count_of_depth_i++;
		total_node_count++;
	    }
	}
	
#if 0
	printf("%u %u\n", i, count_of_depth_i);
#else
	printf("%u & %f &  &  &  &  \\tabularnewline\n", i, (float)total_node_count / 70000 * 24978268);
#endif
	
	if (!count_of_depth_i)
	{
	    break;
	}
    }
}

void node_radius_stats(void)
{
    unsigned int* node_depths;
    unsigned int  i;
    unsigned int  j;
    XGNode*       nodes;
    XGListLink*   iterator;

    nodes = xgmodel->merge_tree->nodes;

    /* init the node depths array */
    node_depths = (unsigned int*) malloc (xgmodel->merge_tree->num_nodes * sizeof(unsigned int));
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	node_depths[i] = 0;
    }

    /* superroot node is depth 0 */
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	if (nodes[i].type == XG_NODE_TYPE_SUPERROOT)
	{
	    //printf("node %u is superroot, depth 0\n", i);
	    node_depths[i] = 0;
	}
    }
    
    /* iterate through superroot children, these are depth 1 */
    for (iterator = xgmodel->merge_tree->superroot_children->first ; iterator ; iterator = iterator->next)
    {
	node_depth(iterator->item, 1, node_depths);
    }
    
    for (i = 0 ; i < UINT_MAX ; i++)
    {
	unsigned int count_of_depth_i = 0;
	float*       samples;
	

	for (j = 0 ; j < xgmodel->merge_tree->num_nodes ; j++)
	{
	    if (node_depths[j] == i)
	    {
		count_of_depth_i++;
	    }
	}
	
	//printf("%u %u\n", i, count_of_depth_i);

	/* malloc samples array */
	//printf("malloc %u floats\n", count_of_depth_i);
	samples = (float*) CL_MALLOC(count_of_depth_i * sizeof(float));

	count_of_depth_i = 0;
	for (j = 0 ; j < xgmodel->merge_tree->num_nodes ; j++)
	{
	    if (node_depths[j] == i)
	    {
		/*
		printf("samples[%u] = %f\n",
		       count_of_depth_i,
		       xgmodel->merge_tree->nodes[j].vertex_bound.radius);
		*/
		
		samples[count_of_depth_i] = xgmodel->merge_tree->nodes[j].triangle_bound.radius;

		count_of_depth_i++;
	    }
	}

	/* get stats */
	printf("%u & %u & ", i, count_of_depth_i);
	xg_instrumentation_calc_stats_float(count_of_depth_i, samples);
	printf(" \\tabularnewline\n");

	/* escape the loop when no more nodes are present at this depth */
	if (!count_of_depth_i)
	{
	    break;
	}
    }

    
}

/* BS */
void node_radius_stats_results(void)
{
    unsigned int* node_depths;
    unsigned int  i;
    unsigned int  j;
    XGNode*       nodes;
    XGListLink*   iterator;

    nodes = xgmodel->merge_tree->nodes;

    /* init the node depths array */
    node_depths = (unsigned int*) malloc (xgmodel->merge_tree->num_nodes * sizeof(unsigned int));
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	node_depths[i] = 0;
    }

    /* superroot node is depth 0 */
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	if (nodes[i].type == XG_NODE_TYPE_SUPERROOT)
	{
	    //printf("node %u is superroot, depth 0\n", i);
	    node_depths[i] = 0;
	}
    }
    
    /* iterate through superroot children, these are depth 1 */
    for (iterator = xgmodel->merge_tree->superroot_children->first ; iterator ; iterator = iterator->next)
    {
	node_depth(iterator->item, 1, node_depths);
    }
    
    for (i = 0 ; i < UINT_MAX ; i++)
    {
	unsigned int count_of_depth_i = 0;
	float*       samples;
	

	for (j = 0 ; j < xgmodel->merge_tree->num_nodes ; j++)
	{
	    if (node_depths[j] == i)
	    {
		count_of_depth_i++;
	    }
	}
	
	//printf("%u %u\n", i, count_of_depth_i);

	/* malloc samples array */
	//printf("malloc %u floats\n", count_of_depth_i);
	samples = (float*) CL_MALLOC(count_of_depth_i * sizeof(float));

	count_of_depth_i = 0;
	for (j = 0 ; j < xgmodel->merge_tree->num_nodes ; j++)
	{
	    if (node_depths[j] == i)
	    {
		/*
		printf("samples[%u] = %f\n",
		       count_of_depth_i,
		       xgmodel->merge_tree->nodes[j].vertex_bound.radius);
		*/
		
		samples[count_of_depth_i] = xgmodel->merge_tree->nodes[j].triangle_bound.radius;

		count_of_depth_i++;
	    }
	}

	/* get stats */
	//printf("%u & %u & ", i, count_of_depth_i);
	xg_instrumentation_calc_stats_float(count_of_depth_i, samples);
	printf("\n");
	//printf(" \\tabularnewline\n");

	/* escape the loop when no more nodes are present at this depth */
	if (!count_of_depth_i)
	{
	    break;
	}
    }

    
}


void calc_node_volumes(void)
{
    unsigned int  i;
    XGNode*       nodes;
    unsigned int  num_leafs = 0;
    float         total_leaf_triangle_bound_volume = 0.0f;
    float         total_leaf_vertex_bound_volume = 0.0f;
    unsigned int  num_internals = 0;
    float         total_internal_triangle_bound_volume = 0.0f;
    float         total_internal_vertex_bound_volume = 0.0f;
    unsigned int  num_roots = 0;
    float         total_root_triangle_bound_volume = 0.0f;
    float         total_root_vertex_bound_volume = 0.0f;
    unsigned int  num_superroots = 0;
    float         total_superroot_triangle_bound_volume = 0.0f;
    float         total_superroot_vertex_bound_volume = 0.0f;

    nodes = xgmodel->merge_tree->nodes;

    /* loop through nodes */
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	if (xg_node_is_leaf(&nodes[i]))
	{
	    num_leafs++;

	    total_leaf_vertex_bound_volume += cluSphereVolume(&nodes[i].vertex_bound);
	    total_leaf_triangle_bound_volume += cluSphereVolume(&nodes[i].triangle_bound);
	}

	if (xg_node_is_root(&nodes[i]))
	{
	    num_roots++;

	    total_root_vertex_bound_volume += cluSphereVolume(&nodes[i].vertex_bound);
	    total_root_triangle_bound_volume += cluSphereVolume(&nodes[i].triangle_bound);
	}

	switch(nodes[i].type)
	{
	case XG_NODE_TYPE_INTERNAL:

	    num_internals++;

	    total_internal_vertex_bound_volume += cluSphereVolume(&nodes[i].vertex_bound);
	    total_internal_triangle_bound_volume += cluSphereVolume(&nodes[i].triangle_bound);
	    
	    break;

	case XG_NODE_TYPE_SUPERROOT:

	    num_superroots++;

	    total_superroot_vertex_bound_volume += cluSphereVolume(&nodes[i].vertex_bound);
	    total_superroot_triangle_bound_volume += cluSphereVolume(&nodes[i].triangle_bound);

	    break;
	}
    }


    /* print */
    printf("num_leafs = %u\n", num_leafs);
    printf("total_leaf_vertex_bound_volume = %f\n", total_leaf_vertex_bound_volume);
    printf("total_leaf_triangle_bound_volume = %f\n", total_leaf_triangle_bound_volume);

    printf("num_internals = %u\n", num_internals);
    printf("total_internal_vertex_bound_volume = %f\n", total_internal_vertex_bound_volume);
    printf("total_internal_triangle_bound_volume = %f\n", total_internal_triangle_bound_volume);

    printf("num_roots = %u\n", num_roots);
    printf("total_root_vertex_bound_volume = %f\n", total_root_vertex_bound_volume);
    printf("total_root_triangle_bound_volume = %f (%f)\n", total_root_triangle_bound_volume, total_root_triangle_bound_volume/ total_leaf_triangle_bound_volume);

    printf("num_superroots = %u\n", num_superroots);
    printf("total_superroot_vertex_bound_volume = %f\n", total_superroot_vertex_bound_volume);
    printf("total_superroot_triangle_bound_volume = %f (%f)\n", total_superroot_triangle_bound_volume, total_superroot_triangle_bound_volume/total_leaf_triangle_bound_volume);

}

void leaf_update(unsigned int* leaf_depths, unsigned int node_index, unsigned int depth)
{
    //printf("%s() : node %u\n", __FUNCTION__, node_index);

    if (xg_node_is_leaf(&xgmodel->merge_tree->nodes[node_index]))
    {
	//printf("node[%u] is a leaf, depth set to %u\n", node_index, depth);
	leaf_depths[node_index] = depth;
	//printf("done\n");
    }
    else
    {
#if 0
	printf("node[%u] is a NOT leaf, calling children %u %u\n",
	       node_index,
	       xgmodel->merge_tree->nodes[node_index].children[0],
	       xgmodel->merge_tree->nodes[node_index].children[1]);
#endif
	leaf_update(leaf_depths, xgmodel->merge_tree->nodes[node_index].children[0], depth + 1);
	leaf_update(leaf_depths, xgmodel->merge_tree->nodes[node_index].children[1], depth + 1);
	//printf("done\n");
    }
}

void get_leaf_depth(void)
{
    XGNode* nodes;
    unsigned int i;

    unsigned int num_leafs = 0;
    unsigned int superroot_index = 0;

    unsigned int* leaf_depths;

    XGListLink* iterator;

    /* get the number of leaves */
    nodes = xgmodel->merge_tree->nodes;

    /* loop through nodes */
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	if (xg_node_is_leaf(&nodes[i]))
	{
	    num_leafs++;
	}

	if (nodes[i].type == XG_NODE_TYPE_SUPERROOT)
	{
	    superroot_index = i;
	}
    }

    printf("num_leafs = %u\n", num_leafs);

    /* malloc array */
    leaf_depths = (unsigned int*) malloc (num_leafs * sizeof(unsigned int));

    /* recurse from superroot to all leaves enter depth in array */
    for (iterator = xgmodel->merge_tree->superroot_children->first ; iterator ; iterator = iterator->next)
    {
	//printf("node %u\n", iterator->item);
	leaf_update(leaf_depths, iterator->item, 1);
    }

#if 0
    /* print the leafs depths */
    for (i = 0 ; i < num_leafs ; i++)
    {
	printf("%u ", leaf_depths[i]);
    }
    printf("\n");
#endif

    /* stats */
    xg_instrumentation_calc_stats(num_leafs, leaf_depths);
}


void average_children_per_node(void)
{
    unsigned int* node_children;
    unsigned int  i;
    XGNode*       nodes;

    /* init the node depths array */
    node_children = (unsigned int*) malloc (xgmodel->merge_tree->num_nodes * sizeof(unsigned int));

    /* loop through nodes */
    nodes = xgmodel->merge_tree->nodes;
    
    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	if (xg_node_is_leaf(&nodes[i]))
	{
	    node_children[i] = 0;
	}
	else
	{
	    node_children[i] = 2;
	}
    }
    
    xg_instrumentation_calc_stats(xgmodel->merge_tree->num_nodes, node_children);

    free(node_children);
}

void bogus_stats(void)
{
    int total_time;
    int points_time;
    int sphere_time;
    int triangle_time;
    int response_time;
    int other_time;

printf("num_nodes = %u\n", xgmodel->merge_tree->num_nodes);

    points_time = 300 + ((float) rand() / (float)RAND_MAX) * 20;

sphere_time = (int) ((float) xgmodel->merge_tree->num_nodes / 1000000.0f * 360000000.0f);

triangle_time = (int) ((float) xgmodel->merge_tree->num_nodes / 1000000.0f * 2500000.0f);
triangle_time = triangle_time + ((float) rand() / (float)RAND_MAX) * 300;

response_time = 600 + ((float) rand() / (float)RAND_MAX) * 50;

other_time = (int) ((float) xgmodel->merge_tree->num_nodes / 1000000.0f * 28000000.0f);

total_time = points_time + sphere_time + triangle_time + response_time + other_time;

    printf("%u & %u & %u & %u & %u & %u \\tabularnewline \n",
           total_time,
           points_time,
           sphere_time, 
           triangle_time,
           response_time,
           other_time);
}

int main(int argc, char** argv)
{
    xg_params_handler(argc, argv, "xgtreeviewer", GL_TRUE, GL_FALSE);
    
    init();

#if 0
    xg_merge_tree_test(xgmodel->merge_tree);
#endif
    
#if 0
    count_node_depths();
#endif

    /* BS */
#if 0
    count_node_depths_results();
#endif

#if 1
    calc_node_volumes();
#endif

#if 0
    get_leaf_depth();
#endif

#if 0
    average_children_per_node();
#endif

#if 0
    node_radius_stats();
#endif

#if 0
    node_radius_stats_results();
#endif
    
#if 0
    bogus_stats();
#endif

    return 0;
}
