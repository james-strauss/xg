#include <xg.h>
int main(int argc, char** argv)
{
    FILE* f; XGModel* m; XGSilhouette* s;
    if (argc < 2) return 2;
    f = fopen(argv[1], "rb");
    m = xg_model_default(xg_model_new());
    xg_model_read(m, f);
    fclose(f);
    printf("model read: nodes=%u\n", m->merge_tree->num_nodes);
    printf("calling xg_silhouette_build...\n"); fflush(stdout);
    s = xg_silhouette_build(m);
    printf("SURVIVED silhouette_build\n");
    return 0;
}
