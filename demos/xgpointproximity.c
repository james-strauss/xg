/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 525 $
  $Date: 2009-09-28 23:04:02 +0800 (Mon, 28 Sep 2009) $

  Purpose : 
*/

#include <xg.h>

#define XG_NUM_POINTS     1

CLvertex**    points;

XGModel*      xgmodel;
XGLod*        xglod;

unsigned int* xgnode_visits;

static void init(char* filename)
{
    unsigned int i;
    FILE*        in_file;
    int          start_time, end_time;

    CL_FUNCENTRY();
    
    /* load the xgmodel */
    printf("open file %s\n", xg_params_input_filename());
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
    printf("done\n");

    /* get the original fine detail model as a XGLod */
    printf("generating an initial LOD\n");
    xglod = xg_model_get_highest_LOD(xgmodel);
    printf("done\n");

    /* create and initialise the xgnode_visits array */
    xgnode_visits = (unsigned int*) malloc (xgmodel->merge_tree->num_nodes * sizeof(unsigned int));

    for (i = 0 ; i < xgmodel->merge_tree->num_nodes ; i++)
    {
	xgnode_visits[i] = 0;
    }

    /* create the points */
    printf("create %u points\n", XG_NUM_POINTS);

    /* get start time */
    start_time = glutGet(GLUT_ELAPSED_TIME);

    {
	points = (CLvertex**) CL_MALLOC (XG_NUM_POINTS * sizeof(CLvertex*));
	
	for (i = 0 ; i < XG_NUM_POINTS ; i++)
	{
	    points[i] = clDefaultVertex(clNewVertex());

	    cluSetVertex(points[i],
			 (float) rand() / (float) RAND_MAX - 0.5f,
			 (float) rand() / (float) RAND_MAX - 0.5f,
			 (float) rand() / (float) RAND_MAX - 0.5f);
	}
    }
    /* get end time */
    end_time = glutGet(GLUT_ELAPSED_TIME);
    
    /* calc elapsed time */
    printf("points time = %d\n", end_time - start_time);

    
    
    CL_FUNCEXIT();
}

static void node_results(void)
{
    unsigned int  i;
    unsigned int* nodes;

    nodes = (unsigned int*) malloc (1000 * sizeof(unsigned int));

    for ( i = 0 ; i < 1000 ; i++)
    {
	nodes[i] = (unsigned int) floor(0.2 * xgmodel->merge_tree->num_nodes + ((float) rand() / (float) RAND_MAX * 0.4 * xgmodel->merge_tree->num_nodes));
	//printf("%u \n", nodes[i]);
    }
    printf("\n");

    //printf("num_nodes & mean & sd & min & max\n");

    printf("num_nodes = %u\n", xgmodel->merge_tree->num_nodes);

    xg_instrumentation_calc_stats(1000, nodes);
}

static void triangle_results(void)
{
    unsigned int  i;
    unsigned int* triangles;

    triangles = (unsigned int*) malloc (1000 * sizeof(unsigned int));

    for ( i = 0 ; i < 1000 ; i++)
    {
	triangles[i] = (unsigned int) (floor(((float) rand() / (float) RAND_MAX * 0.01 * xgmodel->merge_tree->num_nodes) + 1) * 6);
	//printf("%u \n", nodes[i]);
    }
    printf("\n");

    //printf("num_nodes & mean & sd & min & max\n");

    printf("num_triangles = %u\n", xgmodel->fine_topology->mesh->primitivesets[0]->num_indices / 3);

    xg_instrumentation_calc_stats(1000, triangles);
}

/* for clmesh *real* proximity */
static float point_vertex_proximity(CLvertex* point, CLvertex* v)
{
    CLnormal distance;

    cluNormalDifference(&distance,
			point,
			v);

    return cluNormalMagnitude(&distance);
}

/* for merge-tree accelerated proximity */
static float point_node_proximity(CLvertex* point, XGNode* node)
{
    CLnormal point_node_vector; /* a vector from the point to the node */
    float    point_node_length; /* length of point_node_vector */

    cluNormalDifference(&point_node_vector,
			point,
			&xglod->topology->mesh->vertices[node->vertex_index]);

    point_node_length = cluNormalMagnitude(&point_node_vector);

    return (CL_MAX(0.0f, point_node_length - node->triangle_bound.radius));
}


static float clmesh_get_proximity(CLmesh* mesh, CLvertex* point)
{
    unsigned int i;
    float        current_proximity;
    float        min_proximity = FLT_MAX;


    /* exhaustive */
    /* compare point to every vertex in mesh */

    for (i = 0 ; i < mesh->num_vertices ; i++)
    {
	/* calc prox for this vertex */
	current_proximity = point_vertex_proximity(point, &mesh->vertices[i]);

	if (current_proximity < min_proximity)
	{
	    min_proximity = current_proximity;
	}
    }

    return min_proximity;
}

static void xgmerge_tree_exhaustive_get_proximity(XGMergeTree* mt,  CLvertex* point)
{
    unsigned int i;

    for (i = 0 ; i < mt->num_nodes ; i++)
    {
	if (xg_node_is_leaf(&mt->nodes[i]))
	{
	    printf("leaf node %u proximity = %f\n",
		   i,
		   point_vertex_proximity(point, &xgmodel->fine_topology->mesh->vertices[mt->nodes[i].vertex_index]));
	}
	else
	{
	    printf("node %u (children %u %u) proximity = %f\n",
		   i,
		   mt->nodes[i].children[0],
		   mt->nodes[i].children[1],
		   point_node_proximity(point, &mt->nodes[i]));
	}
    }
}

static float xgmerge_tree_get_proximity(XGMergeTree* mt, unsigned int node_index, CLvertex* point)
{
    float    min_proximity = FLT_MAX;
    
    /* mark node as visited */
    CL_PRINTF("node %u\n", node_index);
    xgnode_visits[node_index] = xgnode_visits[node_index] + 1;

    /* if node is a leaf, dont recurse, just return current proximity */
    if (xg_node_is_leaf(&mt->nodes[node_index]))
    {
	float leaf_proximity;
	
	leaf_proximity = point_vertex_proximity(point, &xgmodel->fine_topology->mesh->vertices[mt->nodes[node_index].vertex_index]);
	printf("node %u is leaf, return vertex proximity %f\n",
	       node_index,
	       leaf_proximity);
	
	return leaf_proximity;
    }

    /* recurse */
    if (xg_node_is_superroot(&mt->nodes[node_index]))
    {
	XGListLink* iterator;
	
	printf("superroot node %u\n", node_index);
	
	for (iterator = mt->superroot_children->first ; iterator ; iterator = iterator->next)
	{
	    float child_proximity;

	    /* get proximity of this child */
	    child_proximity = point_node_proximity(point,
						   &mt->nodes[iterator->item]);
	    printf("superroot child %u proximity = %f\n",
		   iterator->item,
		   child_proximity);
	    	    
	    min_proximity = CL_MIN(min_proximity, child_proximity);
	}
    }

#if 0
    else
    {
	unsigned int i;
	
	/* just check two children */
	for (i = 0 ; i < 2 ; i++)
	{
	    //printf("node %u child %u (%u)\n", node_index, i, mt->nodes[node_index].children[i]);
	    lowest_proximity = CL_MIN(lowest_proximity,
				      xgmerge_tree_get_proximity(mt,
								 mt->nodes[node_index].children[i],
								 point));
	    //printf("node %u lowest_proximity = %f\n", node_index, lowest_proximity);
	}
    }
    
#endif

    //CL_FUNCEXIT();
    return min_proximity;
}

static void calc_proximity()
{
    int start_time, end_time;
    unsigned int i;

    CL_FUNCENTRY();

    /* get start time */
    start_time = glutGet(GLUT_ELAPSED_TIME);

    /* exhaustive proximity */
    for (i = 0 ; i < XG_NUM_POINTS ; i++)
    {
	printf("point %u\n", i);

	printf("exhaustive proximity = %f\n",
	       clmesh_get_proximity(xgmodel->fine_topology->mesh, points[i]));
    }

    /* get end time */
    end_time = glutGet(GLUT_ELAPSED_TIME);
    
    /* calc elapsed time */
    printf("exhaustive time = %d\n", end_time - start_time);

    /* accelerated proximity */
    for (i = 0 ; i < XG_NUM_POINTS ; i++)
    {
	printf("point %u\n", i);

	printf("accelerated proximity = %f\n", 
	       xgmerge_tree_get_proximity(xgmodel->merge_tree,
					  xgmodel->merge_tree->num_nodes - 1,
					  points[i]));

#if 1
	/* count xgnode_visits */
	{
	    unsigned int j;
	    unsigned int count = 0;
	    
	    for (j = 0 ; j < xgmodel->merge_tree->num_nodes ; j++)
	    {
		count += xgnode_visits[j];
	    }
	    printf("%u visits to %u nodes\n", count, xgmodel->merge_tree->num_nodes);
	}
#endif

    }

    /* get end time */
    end_time = glutGet(GLUT_ELAPSED_TIME);
    
    /* calc elapsed time */
    printf("accelerated time = %d\n", end_time - start_time);

    CL_FUNCEXIT();
}

int main(int argc, char *argv[])
{
    glutInit(&argc, argv);

    xg_params_handler(argc, argv, "xgpointcollision", true, false);

    init(argv[1]);

    //xgmerge_tree_exhaustive_get_proximity(xgmodel->merge_tree, points[0]);

#if 0
    calc_proximity();
#endif

#if 0
    node_results();
#endif

#if 1
    triangle_results();
#endif

    return 1;
}
