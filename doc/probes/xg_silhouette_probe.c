#include <xg.h>

/* doc/probes/xg_silhouette_probe.c
 *
 * Silhouette subsystem probe (review finding A1 cluster).
 *
 * PRE-FIX baseline (tag review-baseline): xg_silhouette_build() aborts
 * with "adding item to null list" (xglist.c).
 * POST-FIX expectation: full build -> refine -> get_mesh -> delete runs
 * clean, visible_edges > 0, library silhouette set is a subset of the
 * brute-force reference, exit 0.
 */

/* the camelCase implementations exist in libXG but are declared nowhere
   in xg.h (review finding); declare them here like the demos do */
void xgSilhouetteSetViewPosition(XGSilhouette* sil, const CLvertex* pos);
void xgSilhouetteSetViewDirection(XGSilhouette* sil, const CLnormal* dir);
void xgSilhouetteSetViewHalfAngle(XGSilhouette* sil, float half_angle);
void xgSilhouetteGetMesh(XGSilhouette* sil, CLmesh* mesh);

/* brute-force reference silhouette over the fine topology; marks both
 * half-edge indices of every silhouette edge pair in ref[] (1 = yes).
 * Same facingness convention the library uses: view vector =
 * centroid - origin, dot >= 0 means back facing. */
static void brute_force_silhouette(XGTopology* topo, CLvertex* eye,
                                   unsigned char* ref)
{
    CLmesh*     mesh = topo->mesh;
    CLvertex*   V    = mesh->vertices;
    unsigned int ps, f, tri;
    unsigned int i;

    for (i = 0; i < topo->num_half_edges; i++)
    {
        ref[i] = 0;
    }

    for (ps = 0; ps < mesh->num_primitivesets; ps++)
    {
        CLprimitiveset* p = mesh->primitivesets[ps];
        if (p->mode != 4 /* GL_TRIANGLES */) continue;
        for (f = 0; f * 3 + 2 < p->num_indices; f++)
        {
            tri = f * 3;
            (void)tri; (void)V;
            /* per-face data fetched on demand below via half_edges */
        }
    }

    /* walk half-edge pairs once */
    for (i = 0; i < topo->num_half_edges; i++)
    {
        XGHalfEdge* e  = &topo->half_edges[i];
        XGHalfEdge* o  = &topo->half_edges[e->opposite];
        unsigned int f1 = e->left_face;
        unsigned int f2 = o->left_face;
        char   back1, back2;
        CLvertex c1, c2, v1, v2;
        CLnormal n1, n2, d1, d2;

        if (o->boundary && !e->boundary) continue; /* ghost; pair seen from other side */

        /* boundary edges are silhouettes */
        if (e->boundary || o->boundary ||
            f1 == (unsigned int)-1 || f2 == (unsigned int)-1)
        {
            ref[i] = 1;
            ref[e->opposite] = 1;
            continue;
        }

        /* face 1: vertices from primitiveset 0 indices (triangles) */
        {
            unsigned int a = mesh->primitivesets[0]->indices[f1*3 + 0];
            unsigned int b = mesh->primitivesets[0]->indices[f1*3 + 1];
            unsigned int c = mesh->primitivesets[0]->indices[f1*3 + 2];
            v1 = V[a]; v2 = V[b];
            c1.x = (V[a].x + V[b].x + V[c].x) / 3.0f;
            c1.y = (V[a].y + V[b].y + V[c].y) / 3.0f;
            c1.z = (V[a].z + V[b].z + V[c].z) / 3.0f;
            d1.i = V[b].x - V[a].x; d1.j = V[b].y - V[a].y; d1.k = V[b].z - V[a].z;
            n1.i = V[c].x - V[a].x; n1.j = V[c].y - V[a].y; n1.k = V[c].z - V[a].z;
            cluNormalCrossProduct(&n1, &d1, &n1); /* n1 = d1 x n1 */
        }
        {
            unsigned int a = mesh->primitivesets[0]->indices[f2*3 + 0];
            unsigned int b = mesh->primitivesets[0]->indices[f2*3 + 1];
            unsigned int c = mesh->primitivesets[0]->indices[f2*3 + 2];
            (void)v2;
            c2.x = (V[a].x + V[b].x + V[c].x) / 3.0f;
            c2.y = (V[a].y + V[b].y + V[c].y) / 3.0f;
            c2.z = (V[a].z + V[b].z + V[c].z) / 3.0f;
            d2.i = V[b].x - V[a].x; d2.j = V[b].y - V[a].y; d2.k = V[b].z - V[a].z;
            n2.i = V[c].x - V[a].x; n2.j = V[c].y - V[a].y; n2.k = V[c].z - V[a].z;
            cluNormalCrossProduct(&n2, &d2, &n2);
        }

        d1.i = c1.x - eye->x; d1.j = c1.y - eye->y; d1.k = c1.z - eye->z;
        d2.i = c2.x - eye->x; d2.j = c2.y - eye->y; d2.k = c2.z - eye->z;

        back1 = (cluNormalDotProduct(&d1, &n1) >= 0.0f);
        back2 = (cluNormalDotProduct(&d2, &n2) >= 0.0f);

        if (back1 != back2)
        {
            ref[i] = 1;
            ref[e->opposite] = 1;
        }
    }
}

int main(int argc, char** argv)
{
    FILE*          f;
    XGModel*       m;
    XGSilhouette*  s;
    XGListLink*    it;
    CLmesh*        lm;
    CLvertex       eye;
    CLnormal       dir;
    unsigned char* ref;
    unsigned int   i, n_lib = 0, n_ref = 0, n_bad = 0;

    if (argc < 2) return 2;
    f = fopen(argv[1], "rb");
    if (!f) { printf("cannot open %s\n", argv[1]); return 2; }
    m = xg_model_default(xg_model_new());
    xg_model_read(m, f);
    fclose(f);
    printf("model read: nodes=%u\n", m->merge_tree->num_nodes);

    printf("calling xg_silhouette_build...\n");
    s = xg_silhouette_build(m);
    printf("SURVIVED silhouette_build\n");

    /* viewpoint: 10 units along +z looking back at origin */
    cluSetVertex(&eye, 0.0f, 0.0f, 10.0f);
    cluSetNormal(&dir, 0.0f, 0.0f, -1.0f);
    xgSilhouetteSetViewPosition(s, &eye);
    xgSilhouetteSetViewDirection(s, &dir);
    xgSilhouetteSetViewHalfAngle(s, 180.0f);

    printf("calling xg_silhouette_refine...\n");
    fflush(stdout);
    xg_silhouette_refine(s);
    printf("SURVIVED refine: visible_nodes=%d visible_edges=%d\n",
           s->visible_nodes ? s->visible_nodes->length : -1,
           s->visible_edges ? s->visible_edges->length : -1);

    /* get_mesh path */
    lm = clDefaultMesh(clNewMesh());
    xgSilhouetteGetMesh(s, lm);
    printf("get_mesh: %u indices (%u pairs)\n",
           lm->primitivesets[0]->num_indices,
           lm->primitivesets[0]->num_indices / 2);

    /* ground truth: library set must be a subset of brute force set */
    ref = (unsigned char*) calloc(s->num_half_edges, 1);
    brute_force_silhouette(m->fine_topology, &eye, ref);
    for (i = 0; i < s->num_half_edges; i++) n_ref += ref[i];
    for (it = s->visible_edges ? s->visible_edges->first : NULL; it; it = it->next)
    {
        n_lib++;
        if (it->item >= s->num_half_edges || !ref[it->item])
        {
            n_bad++;
            printf("MISMATCH: library edge %u not silhouette per brute force\n", it->item);
        }
    }
    printf("brute-force silhouette half-edges=%u, library=%u, mismatches=%u\n",
           n_ref, n_lib, n_bad);

    xg_silhouette_delete(s);
    printf("%s\n", n_bad ? "FAIL" : "PROBE OK");
    return n_bad ? 1 : 0;
}
