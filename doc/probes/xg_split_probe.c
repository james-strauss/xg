#include <xg.h>
int main(int argc, char** argv)
{
    FILE* f; XGModel* m; XGLod* lod; XGListLink* it;
    unsigned int target = 0;
    int bad = 0, total = 0;
    f = fopen(argv[1], "rb");
    m = xg_model_default(xg_model_new());
    xg_model_read(m, f); fclose(f);
    lod = xg_model_get_lowest_LOD(m);
    printf("lowest LOD: %u active nodes (roots)\n", lod->active_nodes->length);
    for (it = lod->active_nodes->first; it; it = it->next)
        if (it->item > target) target = it->item;
    printf("splitting root node %u (children %u,%u)\n", target,
           m->merge_tree->nodes[target].children[0],
           m->merge_tree->nodes[target].children[1]);
    xg_lod_node_split(lod, target);
    for (it = lod->active_nodes->first; it; it = it->next)
    {   total++;
        if (lod->list_positions[it->item] != it) bad++;
    }
    printf("after split: %d of %d active nodes have WRONG list_positions\n", bad, total);
    printf("list_positions[child1=%u] is active_nodes->first ? %s\n",
           m->merge_tree->nodes[target].children[1],
           lod->list_positions[m->merge_tree->nodes[target].children[1]] == lod->active_nodes->first ? "YES (BUG)" : "no");
    fflush(stdout);
    return 0;
}
