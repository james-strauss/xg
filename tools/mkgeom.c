/* mkgeom - generate closed, non-convex test models as .xgm for the XG
 * demos (session 20: the tetra is convex, so its light-silhouette loop
 * is ALWAYS 4 edges - useless for eyeballing silhouette changes; these
 * shapes produce counts that move constantly with the light).
 *
 * usage: mkgeom <torus|wrinkle> <output.xgm>
 *
 * Pipeline mirrors tests/mkxgm.c (Clean3D repo): hand-build a CLmodel
 * (outward-oriented), xg_model_build, xg_model_write.
 *
 * Build: see tools/build_mkgeom32.sh
 */
#include <xg.h>
#include <math.h>
#include <string.h>

typedef struct
{
    double R;        /* major radius            */
    double r0;       /* minor radius            */
    int    major;    /* segments around z axis  */
    int    minor;    /* tube segments           */
    int    wrinkle;  /* tube radial harmonics   */
    double amp;      /* wrinkle amplitude       */
} Shape;

static void surface_pt(const Shape* s, double u, double v, CLvertex* p)
{
    double rr = s->r0 * (1.0 + s->amp * cos(s->wrinkle * u));
    double ring = s->R + rr * cos(v);
    p->x = (float)(ring * cos(u));
    p->y = (float)(ring * sin(u));
    p->z = (float)(rr * sin(v));
}

/* outward direction at parameter u on the tube (perpendicular away from
 * the tube's central circle) */
static void surface_out(const Shape* s, double u, CLnormal* n)
{
    (void)s;
    n->i = (float)cos(u);
    n->j = (float)sin(u);
    n->k = 0.0f;
}

int main(int argc, char** argv)
{
    Shape        shape;
    CLcontext*   context;
    CLmodel*     model;
    CLmesh*      mesh;
    CLprimitiveSet* ps;
    XGModel*     xgmodel;
    FILE*        file;
    unsigned int nu, nv, i, j, t;
    unsigned int vcount, icount;

    if (argc < 3)
    {
        printf("usage: mkgeom <torus|wrinkle|wrinklehi> <output.xgm>\n");
        return 1;
    }

    shape.wrinkle = 0;
    shape.amp     = 0.0;
    if (strcmp(argv[1], "torus") == 0)
    {
        shape.R = 1.6; shape.r0 = 0.55; shape.major = 30; shape.minor = 15;
    }
    else if (strcmp(argv[1], "wrinkle") == 0)
    {
        shape.R = 1.6; shape.r0 = 0.55; shape.major = 30; shape.minor = 15;
        shape.wrinkle = 3; shape.amp = 0.38;
    }
    else if (strcmp(argv[1], "wrinklehi") == 0)
    {
        shape.R = 1.6; shape.r0 = 0.55; shape.major = 64; shape.minor = 32;
        shape.wrinkle = 3; shape.amp = 0.38;
    }
    else
    {
        printf("unknown shape '%s'\n", argv[1]);
        return 1;
    }

    nu = (unsigned int)shape.major;
    nv = (unsigned int)shape.minor;
    vcount = nu * nv;
    icount = nu * nv * 6;

    mesh = clDefaultMesh(clNewMesh());
    mesh->num_vertices = vcount;
    mesh->vertices = (CLvertex*) malloc(vcount * sizeof(CLvertex));
    mesh->normals  = (CLnormal*) malloc(vcount * sizeof(CLnormal));
    mesh->colours  = (CLcolour*) malloc(vcount * sizeof(CLcolour));

    for (i = 0; i < nu; i++)
    {
        double u = 2.0 * CL_PI * (double)i / (double)nu;
        for (j = 0; j < nv; j++)
        {
            double v = 2.0 * CL_PI * (double)j / (double)nv;
            CLnormal outward;
            unsigned int k = i * nv + j;
            double len;

            surface_pt(&shape, u, v, &mesh->vertices[k]);
            surface_out(&shape, u, &outward);
            /* true outward of the tilted tube ring: use vertex minus tube
               centre, then normalise */
            {
                double rr = shape.r0 * (1.0 + shape.amp * cos(shape.wrinkle * u));
                double cx = shape.R * cos(u);
                double cy = shape.R * sin(u);
                double dx = mesh->vertices[k].x - cx;
                double dy = mesh->vertices[k].y - cy;
                double dz = mesh->vertices[k].z - 0.0;
                len = sqrt(dx*dx + dy*dy + dz*dz);
                if (len < 1e-9) len = 1.0;
                mesh->normals[k].i = (float)(dx / len);
                mesh->normals[k].j = (float)(dy / len);
                mesh->normals[k].k = (float)(dz / len);
            }
            (void)outward;

            mesh->colours[k].r = (float)(0.5 + 0.5 * cos(u));
            mesh->colours[k].g = (float)(0.5 + 0.5 * cos(v));
            mesh->colours[k].b = 0.6f;
            mesh->colours[k].a = 1.0f;
        }
    }

    ps = clDefaultPrimitiveSet(clNewPrimitiveSet());
    ps->mode = GL_TRIANGLES;
    ps->num_indices = icount;
    ps->indices = (unsigned int*) malloc(icount * sizeof(unsigned int));

    t = 0;
    for (i = 0; i < nu; i++)
    {
        unsigned int i1 = (i + 1) % nu;
        for (j = 0; j < nv; j++)
        {
            unsigned int j1 = (j + 1) % nv;
            unsigned int a = i  * nv + j;
            unsigned int b = i1 * nv + j;
            unsigned int c = i1 * nv + j1;
            unsigned int d = i  * nv + j1;

            ps->indices[t++] = a; ps->indices[t++] = b; ps->indices[t++] = c;
            ps->indices[t++] = a; ps->indices[t++] = c; ps->indices[t++] = d;
        }
    }

    /* orientation pass: flip any triangle whose normal points inward
     * (tube-local). With a consistent parameterisation this flips all
     * faces or none. */
    {
        unsigned int f;
        for (f = 0; f + 2 < icount; f += 3)
        {
            CLvertex* p0 = &mesh->vertices[ps->indices[f + 0]];
            CLvertex* p1 = &mesh->vertices[ps->indices[f + 1]];
            CLvertex* p2 = &mesh->vertices[ps->indices[f + 2]];
            CLnormal  fn;
            double    ux, uy, uz, wx, wy, wz, nx, ny, nz, cx, cy;
            double    dot;
            (void)fn;

            ux = p1->x - p0->x; uy = p1->y - p0->y; uz = p1->z - p0->z;
            wx = p2->x - p0->x; wy = p2->y - p0->y; wz = p2->z - p0->z;
            nx = uy * wz - uz * wy;
            ny = uz * wx - ux * wz;
            nz = ux * wy - uy * wx;

            cx = (p0->x + p1->x + p2->x) / 3.0;
            cy = (p0->y + p1->y + p2->y) / 3.0;
            /* tube-local outward: face centroid minus its nearest point
             * on the tube's central circle (exact for tori) */
            {
                double l = sqrt(cx * cx + cy * cy);
                double qx, qy, qz;
                if (l < 1e-9) l = 1.0;
                qx = cx - shape.R * (cx / l);
                qy = cy - shape.R * (cy / l);
                qz = ( p0->z + p1->z + p2->z) / 3.0;
                dot = nx * qx + ny * qy + nz * qz;
            }
            if (dot < 0.0)
            {
                unsigned int tmp = ps->indices[f + 1];
                ps->indices[f + 1] = ps->indices[f + 2];
                ps->indices[f + 2] = tmp;
            }
        }
    }

    mesh->primitivesets = (CLprimitiveSet**) malloc(sizeof(CLprimitiveSet*));
    mesh->primitivesets[0] = ps;
    mesh->num_primitivesets = 1;

    context = clDefaultContext(clNewContext());
    model = clDefaultModel(clNewModel());
    clModelAddMesh(model, mesh);

    xgmodel = xg_model_default(xg_model_new());
    xg_model_build(xgmodel, model, XG_COST_METRIC_TRIANGLE_QUALITY);

    file = fopen(argv[2], "wb");
    if (!file)
    {
        printf("cant open %s\n", argv[2]);
        return 1;
    }
    xg_model_write(xgmodel, file);
    fclose(file);

    printf("wrote %s (%s): %u verts, %u tris\n", argv[2], argv[1], vcount, icount / 3);
    return 0;
}
