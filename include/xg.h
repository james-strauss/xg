/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org/

  $Revision: 528 $
  $Date: 2010-02-04 17:52:32 +0800 (Thu, 04 Feb 2010) $

  Purpose : XG library header file.
*/

#ifndef __XG_H
#define __XG_H

#ifdef __linux__
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>
#endif

#ifdef __APPLE__
#include <OpenGL/gl.h>
#include <OpenGL/glu.h>
#include <GLUT/glut.h>
#endif

#include <cl.h>
#include <clu.h>
#include <clio.h>
#include <clut.h>

#include "red_black_tree.h"
#include "stack.h"

#define XG_EPSILON 1.0e-7
#define flt_equals(a, b) (fabs((a)-(b)) < XG_EPSILON)

#define XG_BOUNDARY_COLLAPSE_PENALTY 100.0          /* used in xgTopologyTestValidCollapse() */
#define XG_FOLDOVER_COLLAPSE_PENALTY 200.0          /* used in xgTopologyTestValidCollapse() */
#define XG_MAX_WALK_LENGTH 1000                     /* used in xgTopologyCalculateEdgeCost*() */
#define XG_MIN_NORMAL_MAGNITUDE 0.9                 /* used in xgMerge_treeTest() */
#define XG_MAX_LIST_LENGTH 15000
#define XG_BASE_EDGE_COST  100.0                    /* */
#define XG_MAX_EDGE_COST 10000.0                     
#define XG_MAX_EDGE_ATTEMPTS 100                    /* maximum number of invalid edges that will be queried from an rb tree before giving up */
#define XG_DEFAULT_STRING_LENGTH 128                /* used in xg.c */

/* defines */
#define XG_COST_METRIC_RANDOM               0
#define XG_COST_METRIC_NUMERIC              1
#define XG_COST_METRIC_LENGTH               2
#define XG_COST_METRIC_DEPTH                3
#define XG_COST_METRIC_CONES                4
#define XG_COST_METRIC_VERTEX_BOUNDS        5
#define XG_COST_METRIC_TRIANGLE_BOUNDS      6
#define XG_COST_METRIC_CENTROID             7
#define XG_COST_METRIC_TRIANGLE_QUALITY     8

#define XG_EDGE_VISIBILITY_UNKNOWN          0
#define XG_EDGE_VISIBILITY_SILHOUETTE       1
#define XG_EDGE_VISIBILITY_NOT_SILHOUETTE   2

#define XG_PRIMITIVE_FACING_UNKNOWN         0
#define XG_PRIMITIVE_FACING_FRONT           1
#define XG_PRIMITIVE_FACING_BACK            2

#define XG_PARAMS_NONE                      0
#define XG_PARAMS_VERBOSE                   (1<<0)
#define XG_PARAMS_DISPLAY                   (1<<1)
#define XG_PARAMS_TESTING                   (1<<2)
#define XG_PARAMS_PRINTFUNC                 (1<<3)
#define XG_PARAMS_PARTIAL_VISIBILITY        (1<<4)
#define XG_PARAMS_JUMP_SPLIT                (1<<5)
#define XG_PARAMS_JUMP_COLLAPSE             (1<<6)
#define XG_PARAMS_INSTRUMENTATION           (1<<7)
#define XG_PARAMS_ALL                       -1

#define XG_VIEW_TYPE_NONE       0
#define XG_VIEW_TYPE_CONE       1
#define XG_VIEW_TYPE_LOD        2
#define XG_VIEW_TYPE_PLANE      3
#define XG_VIEW_TYPE_PROJECTION 4
#define XG_VIEW_TYPE_SILHOUETTE 5
#define XG_VIEW_TYPE_SPHERE     6

#define XG_SHADOW_UNKNOWN 0
#define XG_SHADOW_OUT     1
#define XG_SHADOW_SPAN    2
#define XG_SHADOW_IN      3

/* enumerations */
enum
    {
	XG_NODE_TYPE_SUPERROOT = 0,
	XG_NODE_TYPE_ROOT,
	XG_NODE_TYPE_INTERNAL,
	XG_NODE_TYPE_LEAF,
	XG_NODE_TYPE_LEAFROOT,
	XG_NODE_TYPE_DUMMY,
	XG_NODE_TYPE_UNKNOWN,

	XG_OP_UNKNOWN,
	XG_OP_JUMP_SPLIT,
	XG_OP_SPLIT,
	XG_OP_NOOP,
	XG_OP_COLLAPSE,
	XG_OP_JUMP_COLLAPSE,

	XG_NODE_STATE_SPLIT,
	XG_NODE_STATE_ACTIVE,
	XG_NODE_STATE_ACTIVESTABLE,
	XG_NODE_STATE_COLLAPSE,

	XG_VIS_UNKNOWN,
	XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME,
	XG_VIS_INVISIBLE_BACKFACING_NORMALS,
	XG_VIS_INVISIBLE_INSUFFICIENT_SCREENSPACE,
	XG_VIS_INVISIBLE_NOT_SILHOUETTE,
	XG_VIS_VISIBLE_PARTIAL,
	XG_VIS_VISIBLE,
    };

/* structs */
typedef struct XGListLink           XGListLink;
typedef struct XGList               XGList;
typedef struct XGHalfEdge           XGHalfEdge;
typedef struct XGNode               XGNode;
typedef struct XGMergeTree          XGMergeTree;
typedef struct XGModel              XGModel;
typedef struct XGTopology           XGTopology;
typedef struct XGLod                XGLod;
typedef struct XGInstrumentation    XGInstrumentation;
typedef struct XGView               XGView;
typedef struct XGSilhouette         XGSilhouette;
typedef struct XGShadowVolume       XGShadowVolume;

struct XGListLink
{
    XGListLink* next;
    unsigned int item;
    XGListLink* prev;
};

struct XGList
{
    XGListLink* first;
    unsigned int length;
    XGListLink* last;
};

struct XGHalfEdge
{
    unsigned int        end_vertex;                 /* the index of the vertex at which the edge ends */
    unsigned int        left_face;                  /* the index of the polygon to the left of this edge */
    unsigned int        prev;                       /* the index of the half_edge previous to this edge */
    unsigned int        next;                       /* the index of the half_edge next to this edge */
    unsigned int        opposite;                   /* the index of the half_edge opposite this edge */
    float               cost;                       /* the cost of collapsing this edge */
 
    bool                collapsed;                  /* TRUE, if this edge has been collapsed and is no longer part of topology */
    bool                boundary;                   /* TRUE, if this edge is at the boundary of a triangular mesh */
    rb_red_blk_node*    rb_tree_ptr;                /* a pointer to the location of this edge within a rb-tree */
};

struct XGNode
{
    unsigned int        type;                         /* types include LEAF, ROOT, INTERNAL */

    unsigned int        depth;                        /* the depth of the node in the tree, leaf nodes have depth zero */
    unsigned int        descendants;                  /* the count of all nodes in the this sub-tree (leafs are 1) */
    CLvertex            centroid;                     /* the center of the sub-tree below this node */

    unsigned int        vertex_index;                 /* the index of the vertex representing this node */
    unsigned int        parent_index;                 /* index of parent node in merge tree */
    unsigned int        sibling;                      /* indices of the siblings of this node (all nodes that share same parent) */
    unsigned int        children[2];                  /* indices of children nodes in merge tree */
    unsigned int        span_link_left;               /* index of the node to the left of this node in the tree */
    unsigned int        span_link_right;              /* index of the node to the right of this node in the tree */

    CLnormal            normal;                       /* the correct normal for the vertex when this node is active */
    CLUcone             normal_cone;                  /* bounding cone for subtree normals */
    CLUsphere           vertex_bound;                 /* */
    CLUsphere           triangle_bound;               /* */

    unsigned int        collapsed_edge_index;         /* the index of the edge that was collapsed to make this node */
    unsigned int        collapsed_vertex_index;       /* index of the vertex collapsed by this merge */
    unsigned int        collapsed_polygon_indices[2]; /* indices of polygons collapsed by this merge */
};

struct XGMergeTree
{
    unsigned int        num_nodes;                  /* the total number of nodes in this tree */
    XGNode*             nodes;                      /* an array containing all the nodes */
    XGNode*             superroot;                  /* pointer to one node in the nodes array that is SUPERROOT */
    XGList*             superroot_children;         /* list of roots in the merge tree */

    unsigned int        max_level;                  /* no. of nodes in the maximum resolution active nodes list */
    unsigned int        min_level;                  /* no. of nodes in the minimum resolution active nodes list */

    unsigned int        size_edge_collapsers;       /* length of the edge_collapsers array */
    unsigned int*       edge_collapsers;            /* lookup table. query with a edge index and it returns which node collapsed that edge */

    unsigned int        size_vertex_nodes;          /* length of the vertex_nodes array */
    unsigned int*       vertex_nodes;               /* an array that records which leaf node stores each original vertex of the mesh */
                                                    /* this is important, eg. if verts 0 or 1 are unused by mesh, vert 2 will not be stored in leaf 2 */
};

struct XGTopology
{
    unsigned int        num_half_edges;             /* the number of half_edges in this topology */
    XGHalfEdge*         half_edges;                 /* the half_edges */
    unsigned int        num_collapsed_half_edges;   /* the number of half_edges in this topology that have been collapsed */

    XGList*             unused_vertices;            /* the indices of any vertices used by zero polygons (empty for well-formed meshes) */
    CLmesh*             mesh;                       /* a mesh representing this topology */
};

struct XGModel
{
    XGTopology*         coarse_topology;            /* the topology of the mesh once collapsed as far as possible by xgMerge_treeBuild() */
    XGTopology*         fine_topology;              /* the topology of the original mesh before collapse */
    XGMergeTree*        merge_tree;                 /* order information for collapse/split of topology */
};

struct XGLod
{
    XGModel*            creator;                    /* a pointer to the xgmodel that created this lod */
    XGList*             active_nodes;               /* the list of xgmodel->merge_tree nodes used in this lod */

    unsigned int        size_node_states;           
    unsigned int*       node_states;                /* the state of each node in the lod (XG_NODE_STATE_*) */
    
    unsigned int        size_node_ops;           
    unsigned int*       node_ops;                   /* the op of each node in the lod (XG_NODE_OP_*) */

    unsigned int        size_node_visibilities;           
    unsigned int*       node_visibilities;          /* the visibility of each node in the lod (XG_VIS_*) */

    unsigned int        size_active_polygons;       
    bool**              active_polygons;            /* an array the same size as the number of polygons in the mesh, records whether each polygon will be rendered */
    unsigned int        num_active_polygons;        /* the number of polygons that are active (the number of TRUE entries in the active_polygons array */

    unsigned int        size_list_positions;
    XGListLink**        list_positions;             /* pointers to the positions in the list of every node */

    bool                update_topology;            /* if true, updates to active_nodes update the topology */
    bool                reset_visibility;           /* if true, calls to xg_lod_refine() reset the node vis */

    XGTopology*         topology;                   /* the topology specific to this level of detail */
};

struct XGInstrumentation
{
    unsigned int        num_vis_tests;            /* count of calls to xgNodeVisibility() */
    unsigned int        num_vis_tests_additional; /* count of calls necessary for regular operations */
    unsigned int        num_vis_tests_jumping;    /* count of calls due to overhead of jumping operations */
    unsigned int        num_vis_tests_avoided;    /* count of calls avoided due to result caching */

    unsigned int        num_op_table_lookups;

    unsigned int        num_invisible_outside_view_volume;
    unsigned int        num_invisible_backfacing_normals;
    unsigned int        num_invisible_insufficient_screenspace;
    unsigned int        num_invisible_not_silhouette;
    unsigned int        num_visible_partial;
    unsigned int        num_visible;

    unsigned int        num_passes;           /* count of the number of passes over the active_nodes list */
    
    unsigned int        num_jcol;             /* count of jump_collapses started */
    unsigned int        num_jcol_cand;        /* count of the candidates produced by jump_collapses */
    unsigned int        num_jcol_root;        /* count of jump_collapses aborted because the node is a root and cannot be collapsed */
    unsigned int        num_jcol_na;          /* count of jump_collapses aborted because the node is not active (sub-tree must be active) */
    unsigned int        num_jcol_sna;         /* count of jump_collapses aborted because the node's sibling is not active */
    unsigned int        num_jcol_svis;        /* count of jump_collapses aborted because the node's sibling is visible */
    unsigned int        num_jcol_pvis;        /* count of jump_collapses aborted because the node's parent is visible */
    unsigned int        num_jcol_tecc;        /* count of jump_collapses aborted because the node's edge fails tecc */
    unsigned int        num_jcol_done;        /* count of jump_collapses actually done */

    unsigned int        num_col;              /* count of collapses started */
    unsigned int        num_col_root;         /* count of collapses aborted becuase the node is a root */
    unsigned int        num_col_na;           /* count of collapses aborted because the node is not active */
    unsigned int        num_col_sna;          /* count of collapses aborted because the node's sibling is not active */
    unsigned int        num_col_svis;         /* count of collapses aborted because the node's sibling is visible */
    unsigned int        num_col_pvis;         /* count of collapses aborted because the node's parent is visible */
    unsigned int        num_col_tecc;         /* count of collapses aborted because the node's edge fails the tecc */ 
    unsigned int        num_col_done;         /* count of collapses actually done */

    unsigned int        num_noop;             /* count of nodes for which no split/collapse is necessary */

    unsigned int        num_split;            /* count of splits started */
    unsigned int        num_split_leaf;       /* count of splits aborted because the node is a leaf */
    unsigned int        num_split_already;    /* count of splits aborted because the node is already split */
    unsigned int        num_split_pd;         /* count of splits aborted because the node's parent is not split */
    unsigned int        num_split_na;         /* count of splits aborted because the node is not active */
    unsigned int        num_split_ed;         /* count of splits aborted because the node's edge depends on another edge being split first */
    unsigned int        num_split_done;       /* count of splits actually done */

    unsigned int        num_jsplit;           /* count of jump_splits started */
    unsigned int        num_jsplit_cand;      /* count of the candidates produced by jump_splits */
    unsigned int        num_jsplit_leaf;      /* count of jump_splits aborted because the node is a leaf */
    unsigned int        num_jsplit_already;   /* count of jump_splits aborted because the node is already split */
    unsigned int        num_jsplit_pd;        /* count of jump_splits aborted because the node's parent is not split */
    unsigned int        num_jsplit_na;        /* count of jump_splits aborted because the node is not active */
    unsigned int        num_jsplit_ed;        /* count of jump_splits aborted because the node's edge depends on another edge being split first */
    unsigned int        num_jsplit_done;      /* count of jump_splits actually done */
};

struct XGView
{
    unsigned int        type;
    bool                instrument;           /* if true, a record of this view is kept */

    unsigned int        (*xg_view_node_visibility)(XGLod* lod, unsigned int node_index, XGInstrumentation* ins);
    void                (*xg_view_render)(void);
    void                (*xg_view_print)(void);
    void		(*xg_view_set_position)(const CLvertex* position);
    void		(*xg_view_set_orientation)(const CLnormal* orientation);
    void                (*xg_view_translate)(const CLnormal* translation);
    void                (*xg_view_rotate)(float angle, const CLnormal* rotation);
    void                (*xg_view_scale)(float scale);
};

/*!
  \todo Add comments for XGSilhouette struct contents.

  \todo The view_cone probably should be a external XGView
  
  \todo There is a stack in this data structure. Is this really necessary?
  Does it store persistent information or is it just used during
  refinement. Maybe make local to xg_silhouette_build()

  \todo Really this is just a specific case of the XGLod structure, surely it
  could be held within a XGLod.
*/
struct XGSilhouette
{ 
    XGModel*            creator;                        /* ptr to xgmodel from which it was created */
    
    unsigned int        num_vertices;                   
    unsigned int        num_nodes;
    unsigned int        num_half_edges;
    unsigned int        num_primitives;
    
    XGList**            vertex_adjacent_half_edges;
    XGList**            half_edge_adjacent_vertices;
    XGList**            half_edge_adjacent_primitives;
    
    CLnormal*           primitive_normals;
    CLvertex*           primitive_centroids;
    
    unsigned int*       node_visibilities;
    unsigned int*       half_edge_visibilities;
    unsigned int*       primitive_facings;

    XGList*             visible_nodes;
    XGList*             visible_edges;

    Stack*              stack;
    
    CLUcone*            view_cone;
};

struct XGShadowVolume
{
    CLUsphere sphere;
    CLUcone   cone;
    CLUplane  plane;
};

/* xg_list_link */
XGListLink* xg_list_link_new(void);
void xg_list_link_delete(XGListLink* link);
/* xg_list_link_copy() deleted session 21: exported but zero callers in
   library, demos and probes (the review's B2 'aliasing splice' myth was
   a misattribution of this dead helper; see XG-REVIEW.md B2). */
XGListLink* xg_list_link_default(XGListLink* link);
void xg_list_link_print_debug(const XGListLink* link);

/* xg_list */
XGList*              xg_list_new(void);
void                 xg_list_delete(XGList* list);
XGList* xg_list_copy(XGList* dest, const XGList* src);
XGList* xg_list_default(XGList* list);
void xg_list_print(const XGList* list);
void xg_list_print_debug(const XGList* list);
void xg_list_write(const XGList* src, FILE* file);
void xg_list_read(XGList* dest, FILE* file);
bool xg_list_ordered_equal(const XGList* list0, const XGList* list1);
bool xg_list_out_of_order_equal(const XGList* list0, const XGList* list1);
XGListLink* xg_list_add_item_start(XGList* list, unsigned int item);
XGListLink* xg_list_add_item_end(XGList* list, unsigned int item);
XGListLink* xg_list_add_item_before(XGList* list, XGListLink* link, unsigned int item);
XGListLink* xg_list_replace_item(XGListLink* link, unsigned int item);
void xg_list_remove_item(XGList* list, XGListLink* link, XGListLink** protected_iterator);
void xg_list_remove_item_slow(XGList* list, unsigned int item, XGListLink** protected_iterator);
XGList* xg_list_intersection(const XGList* list0, const XGList* list1);
XGList* xg_list_union(const XGList* list0, const XGList* list1);
unsigned int xg_list_first_not(const XGList* list, unsigned int item);
bool xg_list_is_empty(const XGList* list);
void xg_list_remove_duplicates(XGList* list);
bool xg_list_contains(const XGList* list, unsigned int item);
//XGListLink* xg_list_insert_item_before(XGList* list, XGListLink* link, unsigned int item);
unsigned int xg_list_index_of(const XGList* list, unsigned int item);
unsigned int xg_list_item_at(const XGList* list, unsigned int index);
XGList* xg_list_sort(XGList* list);
XGListLink* xg_list_highest(const XGList* list, unsigned int limit);
XGListLink* xg_list_link_at(XGList* list, unsigned int index);
bool xg_list_test(XGList* list);


/* xg_half_edge */
XGHalfEdge*          xg_half_edge_new(void);
void                 xg_half_edge_delete(XGHalfEdge* edge);
XGHalfEdge*          xg_half_edge_copy(XGHalfEdge* dest, const XGHalfEdge* src);
XGHalfEdge*          xg_half_edge_default(XGHalfEdge* edge);
void                 xg_half_edge_write(const XGHalfEdge* src, FILE* file);
void                 xg_half_edge_read(XGHalfEdge* dest, FILE* file);
bool                 xg_half_edge_print(const XGHalfEdge* edge);
bool                 xg_half_edge_equal(const XGHalfEdge* edge0, const XGHalfEdge* edge1);

/* xg_node */
XGNode*              xg_node_new(void);
void                 xg_node_delete(XGNode* node);
XGNode*              xg_node_copy(XGNode* dest, const XGNode* src);
XGNode*              xg_node_default(XGNode* node);
void                 xg_node_write(const XGNode* src, FILE* file);
void                 xg_node_read(XGNode* dest, FILE* file);
bool                 xg_node_print(const XGNode* node);
bool                 xg_node_is_leaf(const XGNode* node);
bool                 xg_node_is_root(const XGNode* node);
bool                 xg_node_is_superroot(const XGNode* node);
bool                 xg_node_has_child(const XGNode* node, unsigned int child_index);

/* xg_merge_tree */
XGMergeTree*         xg_merge_tree_new(void);
void                 xg_merge_tree_delete(XGMergeTree* mt);
XGMergeTree*         xg_merge_tree_copy(XGMergeTree* dest, const XGMergeTree* src);
XGMergeTree*         xg_merge_tree_default(XGMergeTree* mt);
void                 xg_merge_tree_write(const XGMergeTree* src, FILE* file);
void                 xg_merge_tree_read(XGMergeTree* dest, FILE* file);
bool                 xg_merge_tree_print(const XGMergeTree* mt);
bool                 xg_merge_tree_print_edge_collapsers(const XGMergeTree* mt);
bool                 xg_merge_tree_print_vertex_nodes(const XGMergeTree* mt);
bool                 xg_merge_tree_print_descendants_from_list(const XGMergeTree* mt, XGList* ancestor_list);
bool                 xg_merge_tree_build(XGModel* xgmodel, CLmodel* clmodel, unsigned int cost_metric_type);
bool                 xg_merge_tree_build_single_pass(XGModel* xgmodel, CLmodel* clmodel, unsigned int cost_metric_type);
bool                 xg_merge_tree_test(const XGMergeTree* mt);
bool                 xg_merge_tree_test_hierarchy(const XGMergeTree* mt);
void                 xg_merge_tree_generation_n_children(const XGMergeTree* mt, unsigned int base_node, unsigned int num_generations, XGList* result);
void                 xg_merge_tree_generation_n_children_all(const XGMergeTree* mt, unsigned int base_node, unsigned int num_generations, XGList* result);
float                xg_merge_tree_min_sphere(const XGMergeTree* mt);
float                xg_merge_tree_max_sphere(const XGMergeTree* mt);
unsigned int         xg_merge_tree_node_get_highest_ancestor(const XGMergeTree* mt, unsigned int node_index);
unsigned int         xg_merge_tree_node_get_highest_ancestor_from_list(const XGMergeTree* mt, unsigned int node_index, XGList* ancestor_list);
unsigned int         xg_merge_tree_count_leaf_nodes(const XGMergeTree* mt);
unsigned int         xg_merge_tree_count_leafroot_nodes(const XGMergeTree* mt);
unsigned int         xg_merge_tree_count_no_parent_nodes(const XGMergeTree* mt);
float                xg_merge_tree_sphere_volume_total(const XGMergeTree* mt);
float                xg_merge_tree_sphere_volume_at_depth(const XGMergeTree* mt, unsigned int depth);

/* xg_model */
XGModel*             xg_model_new(void);
void                 xg_model_delete(XGModel* model);
XGModel*             xg_model_copy(XGModel* dest, const XGModel* src);
XGModel*             xg_model_default(XGModel* model);
void                 xg_model_write(const XGModel* src, FILE* file);
void                 xg_model_read(XGModel* dest, FILE* file);
bool                 xg_model_print(const XGModel* model);
bool                 xg_model_build(XGModel* xgmodel, CLmodel* clmodel, unsigned int cost_metric_type);
bool                 xg_model_build_single_pass(XGModel* xgmodel, CLmodel* clmodel, unsigned int cost_metric_type);
XGLod*               xg_model_get_lowest_LOD(XGModel* model);
XGLod*               xg_model_get_highest_LOD(XGModel* model);
XGLod*               xg_model_get_LOD( XGModel* model, unsigned int level );
unsigned int         xg_model_max_level(const XGModel* model);
unsigned int         xg_model_min_level(const XGModel* model);
bool                 xg_model_test(const XGModel* model);

/* xg_topology */
XGTopology*          xg_topology_new(void);
void                 xg_topology_delete(XGTopology* topology);
XGTopology*          xg_topology_copy(XGTopology* dest, const XGTopology* src);
XGTopology*          xg_topology_default(XGTopology* topology);
void                 xg_topology_write(const XGTopology* src, FILE* file);
/* xg_topology_write_region_dot_file() declaration removed session 21 (C5
   residue). D8 correction session 22: a dot-file dumper DID exist all
   along under the name xg_topology_print_region_dot_file() (declared now). */
void                 xg_topology_read(XGTopology* dest, FILE* file);
bool                 xg_topology_print(const XGTopology* topology);
bool                 xg_topology_print_region(const XGTopology* topology, unsigned int edge_index);
bool                 xg_topology_print_uncollapsed_edges(const XGTopology* topology);
bool                 xg_topology_print_edge_list(const XGTopology* topology, XGList* list);
bool                 xg_topology_print_region_dot_file(const XGTopology* topology, unsigned int edge_index, char* filename);

bool                 xg_topology_equal(const XGTopology* topology0, const XGTopology* topology1);
bool                 xg_topology_build(XGModel* xgmodel, const CLmodel* clmodel);
XGTopology*          xg_topology_copy_region(const XGTopology* topology, unsigned int* edge_index);

XGList*              xg_topology_walk_next(const XGTopology* topology, unsigned int start_edge);                               /* CW, around end_vertex */
XGList*              xg_topology_walk_next_partial(const XGTopology* topology, unsigned int start_edge, unsigned int end_edge);   /* CW, until end_edge */
XGList*              xg_topology_walk_next_reverse(const XGTopology* topology, unsigned int start_edge);                                         /* CCW */
unsigned int         xg_topology_walk_next_reverse_last(const XGTopology* topology, unsigned int start_edge);         /* CCW, returns last edge visited */

XGList*              xg_topology_walk_prev(const XGTopology* topology, unsigned int start_edge);                            /* CCW, around start_vertex */
XGList*              xg_topology_walk_prev_partial(const XGTopology* topology, unsigned int start_edge, unsigned int end_edge);  /* CCW, until end_edge */
XGList*              xg_topology_walk_prev_reverse(const XGTopology* topology, unsigned int start_edge);                                          /* CW */
unsigned int         xg_topology_walk_prev_reverse_last(const XGTopology* topology, unsigned int start_edge);          /* CW, returns last edge visited */

XGList*              xg_topology_walk_opposite_next(const XGTopology* topology, unsigned int start_edge);

XGList*              xg_topology_edge_region(const XGTopology* topology, unsigned int edge_index);
XGList*              xg_topology_edge_extended_region(const XGTopology* topology, unsigned int edge_index);

unsigned int         xg_topology_count_TECC_edges(const XGTopology* topology);

void                 xg_topology_cost_edges(XGTopology* topology, const XGMergeTree* mt, unsigned int cost_metric_type);
void                 xg_topology_cost_edges_list(XGTopology* topology, const XGMergeTree* mt, unsigned int cost_metric_type, XGList* list, rb_red_blk_tree* rb_tree, unsigned int* total_removed_count);
void                 xg_topology_cost_edges_list_debug(XGTopology* topology, const XGMergeTree* mt, unsigned int cost_metric_type, XGList* list, rb_red_blk_tree* rb_tree);
void                 xg_topology_cost_edges_stats(const XGTopology* topology, const XGMergeTree* mt, unsigned int cost_metric_type);

XGList**             xg_topology_get_adjacent_edge_lists(const XGTopology* topology);

bool                 xg_topology_test(const XGTopology* topology);
bool                 xg_topology_edge_test_TECC(const XGTopology* topology, unsigned int edge_index);
unsigned int         xg_topology_edge_test_invalid_split(const XGTopology* topology, unsigned int edge_index);
bool                 xg_topology_edge_test_foldover_collapse(const XGTopology* topology, unsigned int edge_index);
bool                 xg_topology_edge_test_TECC_collapse(XGTopology* topology, unsigned int edge_index);
/* D8 (session 22): xg_topology_edge_test_walk_next/prev were declared since
   2007 but never defined; the real circulation validators are the *_test
   pair below. */
bool                 xg_topology_walk_next_test(const XGTopology* topology, unsigned int start_edge);
bool                 xg_topology_walk_prev_test(const XGTopology* topology, unsigned int start_edge);

void                 xg_topology_edge_collapse(XGTopology* topology, const XGNode* node);
bool                 xg_topology_edge_split(XGTopology* topology, const XGNode* node, const XGNode* child_node0, const XGNode* child_node1);

XGList*              xg_topology_edge_get_adjacent_vertices_start_vertex(const XGTopology* topology,
									 unsigned int edge_index);
XGList*              xg_topology_edge_get_adjacent_vertices_end_vertex(const XGTopology* topology,
								       unsigned int edge_index);
/* D8 (session 22): the bare xg_topology_edge_get_adjacent_polygons() was
   declared since 2007 but never defined; the two real variants answer
   different questions and there is no canonical one to delegate to. */
XGList*              xg_topology_edge_get_adjacent_polygons_non_incident(const XGTopology* topology,
									 unsigned int edge_index);
XGList*              xg_topology_get_active_polygons(const XGTopology* topology);

/* Compute the silhouette edges of an arbitrary topology (any LOD level)
 * with respect to an arbitrary viewpoint (camera or light position).
 *
 * silhouette[] is a caller-allocated array of topology->num_half_edges
 * unsigned chars; BOTH half edges of every silhouette geometric edge are
 * marked 1, everything else 0. Returns the number of silhouette edges
 * (counted once per geometric edge, matching the demos' old 'count').
 *
 * Semantics lifted verbatim from demos/xgsilhouette.c (P2.5,
 * doc/FIX-PLAN.md): facingness is dot(centroid - viewpoint, normal) > 0
 * with normals from cluSetNormalTriangle over primitivesets[0]
 * (GL_TRIANGLES); collapsed edges are skipped; edges adjacent to a
 * missing left_face (boundary/ghost, (unsigned int)-1) are NOT silhouettes
 * (NB: the merge-tree subsystem XGSilhouette instead treats boundary
 * edges as silhouettes - the two answer different questions).
 */
unsigned int         xg_topology_silhouette_edges(XGTopology* topology,
                                                  const CLvertex* viewpoint,
                                                  unsigned char* silhouette);
XGList*              xg_topology_edge_get_polygon_vertices(const XGTopology* topology,
							   unsigned int edge_index);

unsigned int         xg_topology_get_num_uncollapsed_edges(const XGTopology* topology);


/* xg_lod */
XGLod*               xg_lod_new(void);
void                 xg_lod_delete(XGLod* lod);
XGLod*               xg_lod_copy(XGLod* dest, const XGLod* src);
XGLod*               xg_lod_default(XGLod* lod);

void                 xg_lod_write(const XGLod* src, FILE* file);
void                 xg_lod_read(XGLod* dest, FILE* file);

bool                 xg_lod_print(const XGLod* lod);
bool                 xg_lod_print_node_states_summary(const XGLod* lod);
bool                 xg_lod_print_node_ops_summary(const XGLod* lod);
bool                 xg_lod_print_node_visibilities_summary(const XGLod* lod);
bool                 xg_lod_print_active_polygons_summary(const XGLod* lod);
bool                 xg_lod_print_list_positions_summary(const XGLod* lod);
bool                 xg_lod_print_summary(const XGLod* lod);
bool                 xg_lod_print_active_nodes(const XGLod* lod);

/* D8 (session 22): the camelCase printUnstableActiveNodes /
   printNumActivePolygons were rename-drift ghosts; these are the real
   implementations, declared at last. */
bool                 xg_lod_print_active_nodes_unstable(const XGLod* lod);
bool                 xg_lod_print_num_active_polygons(const XGLod* lod);

bool                 xg_lod_equal(const XGLod* lod0, const XGLod* lod1);
unsigned int         xg_lod_refine(XGLod* lod, const XGView* view, XGInstrumentation* ins);
unsigned int         xg_lod_refine_add_detail(XGLod* lod);
unsigned int         xg_lod_refine_remove_detail(XGLod* lod);
unsigned int         xg_lod_get_level(const XGLod* lod);
unsigned int         xg_lod_get_num_stable_nodes(const XGLod* lod);
void                 xg_lod_refine_highest_LOD(XGLod* lod);
void                 xg_lod_refine_highest_LOD_fast(XGLod* lod);

bool                 xg_lod_node_split(XGLod* lod, unsigned int node_index);
bool                 xg_lod_node_collapse(XGLod* lod, unsigned int node_index, XGListLink** protected_iterator);

bool                 xg_lod_test(const XGLod* lod);
bool                 xg_lod_test_node_visibilities(XGLod* lod, const XGView* view, XGInstrumentation* ins);
bool                 xg_lod_test_deficit_surplus(XGLod* lod, const XGView* view, XGInstrumentation* ins);
void                 xg_lod_test_describe_collapses(XGLod* lod, XGView* view, XGInstrumentation* ins);

/* D8 (session 22): xg_lod_node_type() declared since 2007, never defined;
   xg_lod_node_state() + xg_lod_node_op() below cover the concept. */
unsigned int         xg_lod_node_op(const XGLod* lod, unsigned int node_index);
unsigned int         xg_lod_node_state(const XGLod* lod, unsigned int node_index);
bool                 xg_lod_node_is_active(const XGLod* lod, unsigned int node_index);
bool                 xg_lod_node_is_split(const XGLod* lod, unsigned int node_index);
bool                 xg_lod_node_is_collapsed(const XGLod* lod, unsigned int node_index);
unsigned int         xg_lod_node_visibility(const XGLod* lod, unsigned int node_index);
bool                 xg_lod_node_is_visible(const XGLod* lod, unsigned int node_index);

void                 xg_lod_node_set_node_op_split(const XGLod* lod, unsigned int node_index);
void                 xg_lod_node_set_node_op_collapsed(const XGLod* lod, unsigned int node_index);

void                 xg_lod_update_active_polygons_all(XGLod* lod);
void                 xg_lod_update_active_polygons_visible(XGLod* lod);
void                 xg_lod_update_node_visibilities(XGLod* lod, const XGView* view, XGInstrumentation* ins);

XGList*              xg_lod_get_invisible_sequence(XGLod* lod, const XGView* view, unsigned int node, XGInstrumentation* ins);

void                 xg_lod_print_vertex_degree(XGLod* lod);
void                 xg_lod_print_triangle_quality(XGLod* lod);
/*!
  \todo Perhaps hide these xg_view_*_setup() funcs and use one master setup
  function that calls the correct setup depending on the type of the XGView.
*/
/* xg_view */
XGView*              xg_view_new(void);
void                 xg_view_delete(XGView* view);
XGView*              xg_view_default(XGView* view);
XGView*              xg_view_cone_setup(XGView* view);
XGView*              xg_view_plane_setup(XGView* view);
XGView*              xg_view_silhouette_setup(XGView* view);
XGView*              xg_view_sphere_setup(XGView* view);
XGView*              xg_view_LOD_setup(XGView* view);
XGView*              xg_view_projection_setup(XGView* view);

void                 xg_view_silhouette_set_position(const CLvertex* position);
void                 xg_view_silhouette_set_orientation(const CLnormal* orientation);

/* xg_instrumentation */
XGInstrumentation* xg_instrumentation_new(void);
void               xg_instrumentation_delete(XGInstrumentation* ins);
XGInstrumentation* xg_instrumentation_default(XGInstrumentation* ins);
bool               xg_instrumentation_print(const XGInstrumentation* ins);
bool           	   xg_instrumentation_print_operations(const XGInstrumentation* ins);
void               xg_instrumentation_increment_split(XGInstrumentation* ins);
void               xg_instrumentation_increment_leaf_split(XGInstrumentation* ins);
void               xg_instrumentation_increment_double_split(XGInstrumentation* ins);
void               xg_instrumentation_increment_parent_dependent_split(XGInstrumentation* ins);
void               xg_instrumentation_increment_edge_dependent_split(XGInstrumentation* ins);
void               xg_instrumentation_add_split_candidates(XGInstrumentation* ins, unsigned int num_candidates);
void               xg_instrumentation_add_collapse_candidates(XGInstrumentation* ins, unsigned int num_candidates);
void               xg_instrumentation_increment_root_collapse(XGInstrumentation* ins);
void               xg_instrumentation_increment_tecc_collapse(XGInstrumentation* ins);
void               xg_instrumentation_increment_inactive_sibling_collapse(XGInstrumentation* ins);
void               xg_instrumentation_increment_visible_sibling_collapse(XGInstrumentation* ins);
void               xg_instrumentation_increment_visible_parent_collapse(XGInstrumentation* ins);
void               xg_instrumentation_increment_collapse(XGInstrumentation* ins);
void               xg_instrumentation_calc_stats(unsigned int num_samples, unsigned int* samples);
void               xg_instrumentation_calc_stats_float(unsigned int num_samples, float* samples);
/* Returns a malloc'ed current time; the CALLER must free() it
 * (the demos historically leaked one pair per measured operation). */
struct timeval*    xg_instrumentation_get_time(void);
/* Elapsed time end-start in MILLISECONDS (pre-reconstruction this
 * returned microseconds despite every caller labelling ms; fixed
 * session 20, see src/xginstrumentation.c). */
unsigned int       xg_instrumentation_calc_time(struct timeval* end, struct timeval* start);

/* xg.c */
float                xg_acos(float x);
char*              xg_define_translate(unsigned int define);
char*              xg_bool_translate(bool value);

float              triangle_quality(CLvertex* v0, CLvertex* v1, CLvertex* v2);

/* functions to access command-line parameters, in xgparams.c */
bool               xg_params_print(void);
void               xg_params_handler(int argc, char **argv, char* program_name, bool input, bool output);

void               xg_params_enable(CLenum e);
void               xg_params_disable(CLenum e);
bool               xg_params_is_enabled(CLenum e);

unsigned int       xg_params_verbose_start(void);
unsigned int       xg_params_testing_start(void);
float              xg_params_screen_space_threshold(void);
unsigned int       xg_params_min_roots(void);

unsigned int       xg_params_jump_split_length(void);
unsigned int       xg_params_jump_collapse_length(void);
GLfloat            xg_params_mesh_foldover_threshold(void);
bool               xg_params_allow_partial_visibility(void);
unsigned int       xg_params_initial_node(void);
char*              xg_params_input_filename(void);
char*              xg_params_output_filename(void);

/* XGSilhouette */
XGSilhouette*      xg_silhouette_new(void);
XGSilhouette*      xg_silhouette_default(XGSilhouette *sil);
void               xg_silhouette_delete(XGSilhouette* sil);

/* function to create a silhouette from a model (use this!)*/
XGSilhouette*      xg_silhouette_build(XGModel* xgmodel);

/* functions to get the viewing position for the silhouette */
void               xg_silhouette_set_view_position(XGSilhouette *sil, const CLvertex* pos);
void               xg_silhouette_set_view_direction(XGSilhouette *sil, const CLnormal* dir);
void               xg_silhouette_set_view_half_angle(XGSilhouette *sil, float half_angle);

/* function to find the silhouette edges each frame */
void               xg_silhouette_refine(XGSilhouette* sil);

/* function to create an output mesh */
void               xg_silhouette_get_mesh(XGSilhouette* sil, CLmesh* mesh);

/* XGShadowVolume */
XGShadowVolume*    xg_shadow_volume_new(void);
void               xg_shadow_volume_delete(XGShadowVolume* sv);
XGShadowVolume*    xg_shadow_volume_copy(XGShadowVolume* dest, const XGShadowVolume* src);
XGShadowVolume*    xg_shadow_volume_default(XGShadowVolume* sv);
bool               xg_shadow_volume_print(const XGShadowVolume* sv);
XGShadowVolume*    xg_shadow_volume_set(XGShadowVolume* sv, CLlight* light, CLvertex* occluder_offset, CLUsphere* occluder);
int                xg_shadow_volume_intersect_sphere(const XGShadowVolume* volume, const CLUsphere* sphere);

/* macro to print to console (if verbose operation is enabled) */
#define XG_DEBUGPRINT(...) if (xg_params_is_enabled(XG_PARAMS_VERBOSE)) printf(__VA_ARGS__);

#define XG_TESTINGPRINT(...) if (xg_params_is_enabled(XG_PARAMS_TESTING)) printf(__VA_ARGS__);

#endif
