/* silcount - load an .xgm and report xg_topology_silhouette_edges()
 * counts from a ring of light positions, to sanity-check that a model
 * gives visually interesting, light-dependent silhouettes.
 * usage: silcount <model.xgm>
 */
#include <xg.h>
#include <math.h>

int main(int argc, char** argv)
{
    FILE*        f;
    XGModel*     m;
    XGTopology*  topo;
    unsigned char* res;
    unsigned int i;
    CLvertex     eye;

    if (argc < 2) { printf("usage: silcount <model.xgm>\n"); return 1; }
    f = fopen(argv[1], "rb");
    if (!f) { printf("cannot open %s\n", argv[1]); return 1; }
    m = xg_model_default(xg_model_new());
    xg_model_read(m, f);
    fclose(f);

    topo = m->fine_topology;
    res = (unsigned char*) calloc(topo->num_half_edges, 1);

    printf("model: %s  (%u half-edges)\n", argv[1], topo->num_half_edges);

    /* lights at various heights ringing the model */
    {
        static const float radii[3] = { 0.9f, 2.0f, 6.0f };
        static const float highs[3] = { 0.0f, 1.2f, 3.0f };
        int ri, hi, a;
        for (ri = 0; ri < 3; ri++)
        {
            for (hi = 0; hi < 3; hi++)
            {
                printf("light r=%.1f z=%+.1f : ", radii[ri], highs[hi]);
                for (a = 0; a < 8; a++)
                {
                    double ang = 2.0 * CL_PI * a / 8.0;
                    cluSetVertex(&eye, radii[ri] * (float)cos(ang),
                                          radii[ri] * (float)sin(ang),
                                          highs[hi]);
                    printf("%3u ",
                           xg_topology_silhouette_edges(topo, &eye, res));
                }
                printf("\n");
            }
        }
    }
    return 0;
}
