/* xg_slod_probe - Batch 2 (A2) anchor probe.
 *
 * Headless reproduction of the SLOD orbit crash that the xgsilhouette
 * 'b' key hits on every model tried:
 *   wrinklehi: ~angle 82  "Cannot split edge 675 : Edge is not collapsed"
 *   wrinkle:   ~angle 51  "Cannot split edge 806 ..."
 *   torus:     ~angle 278 (A6 TECC signature instead)
 *   rle:       session-6 trace, edge 3718 + SIGABRT
 *
 * Drives xg_lod_refine() around the same unit XZ circle the demo uses
 * (light radius 1.0 sits INSIDE the torus hole, hugging the inner wall).
 *
 * usage: xg_slod_probe <model.xgm> [max_angles]
 * exit 0 = survived the orbit; 2 = library aborted (the bug).
 *
 * Build: tools/build_slod_probe32.sh
 */
#include <xg.h>
#include <math.h>

int main(int argc, char** argv)
{
    FILE*             f;
    XGModel*          model;
    XGLod*            lod;
    unsigned int      max_angles = 360;
    unsigned int      angle;
    CLvertex          light_pos;

    if (argc < 2)
    {
	printf("usage: xg_slod_probe <model.xgm> [max_angles]\n");
	return 1;
    }
    if (argc > 2)
    {
	max_angles = (unsigned int) atoi(argv[2]);
    }

    f = fopen(argv[1], "rb");
    if (!f)
    {
	printf("cannot open %s\n", argv[1]);
	return 1;
    }
    model = xg_model_default(xg_model_new());
    xg_model_read(model, f);
    fclose(f);

    lod = xg_model_get_highest_LOD(model);
    if (!lod)
    {
	printf("no highest LOD\n");
	return 1;
    }

    printf("probe: %s  active nodes at start: %u\n",
	   argv[1], lod->active_nodes->length);
    fflush(stdout);

    for (angle = 0 ; angle < max_angles ; angle++)
    {
	XGView*          view;
	XGInstrumentation* ins;

	/* same placement as the 'b' key */
	light_pos.x = (float) sin(CL_DEG2RAD((float) angle));
	light_pos.y = 0.0f;
	light_pos.z = (float) cos(CL_DEG2RAD((float) angle));

	view = xg_view_silhouette_setup(xg_view_new());
	view->xg_view_set_position(&light_pos);

	ins = xg_instrumentation_default(xg_instrumentation_new());

	xg_lod_refine(lod, view, ins);

	if ((angle % 30) == 0 || angle + 1 == max_angles)
	{
	    printf("angle %3u : active nodes = %5u (splits=%u collapses=%u "
		   "dbl_split=%u parent_dep=%u edge_dep=%u list_too_long=%u)\n",
		   angle,
		   lod->active_nodes->length,
		   ins->num_split_done,
		   ins->num_col_done,
		   ins->num_split_already,
		   ins->num_split_pd,
		   ins->num_split_ed,
		   ins->num_jsplit_done);
	    fflush(stdout);
		}

	xg_instrumentation_delete(ins);
	xg_view_delete(view);
    }

    printf("SURVIVED %u angles (active nodes %u)\n",
	   max_angles, lod->active_nodes->length);

    if (!xg_lod_test(lod))
    {
	printf("FAIL: xg_lod_test after orbit\n");
	return 3;
    }
    if (!xg_topology_test(lod->topology))
    {
	printf("FAIL: xg_topology_test after orbit\n");
	return 4;
    }
    printf("lod + topology tests PASS\n");

    /* B3 session 21: full teardown so LeakSanitizer sees a clean
     * baseline and the delete paths themselves get exercised */
    xg_lod_delete(lod);
    xg_model_delete(model);

    return 0;
}
