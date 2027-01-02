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

    /* D9 (session 22): the active-polygon updaters. _all must reproduce
     * xg_lod_test's edge-rule invariant exactly; _visible must be that
     * base minus split&&invisible claims, and keep count==bitmap.
     * (The OLD _visible aborted after its first clear - a debug return -
     * so the full-sweep assertions below are the regression anchors.) */
    {
	unsigned int i, j;
	xg_lod_update_active_polygons_all(lod);
	if (!xg_lod_test(lod))
	{
	    printf("FAIL: D9 xg_lod_test after _all rebuild\n");
	    return 7;
	}
	printf("D9 _all == edge rule: xg_lod_test PASS\n");

	xg_lod_update_active_polygons_visible(lod);
	/* every split&&invisible node's polygons must now be clear */
	for (i = 0; i < lod->creator->merge_tree->num_nodes; i++)
	{
	    if (xg_lod_node_is_split(lod, i) && !xg_lod_node_is_visible(lod, i))
	    {
		for (j = 0; j < 2; j++)
		{
		    unsigned int poly = lod->creator->merge_tree->nodes[i].collapsed_polygon_indices[j];
		    if (poly < lod->size_active_polygons && lod->active_polygons[0][poly])
		    {
			printf("FAIL: D9 _visible left polygon %u of"
			       " split&&invisible node %u active\n", poly, i);
			return 8;
		    }
		}
	    }
	}
	printf("D9 _visible suppressed all split&&invisible claims\n");

	xg_lod_update_active_polygons_all(lod);
	if (!xg_lod_test(lod))
	{
	    printf("FAIL: D9 round-trip _visible->_all lost consistency\n");
	    return 6;
	}
	printf("D9 update_active_polygons PASS\n");
    }

    /* B3 session 21: full teardown so LeakSanitizer sees a clean
     * baseline and the delete paths themselves get exercised */
    xg_lod_delete(lod);
    xg_model_delete(model);

    return 0;
}
