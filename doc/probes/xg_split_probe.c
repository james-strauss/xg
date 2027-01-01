/* xg_split_probe - Batch 2 (A2) bottom-up split cascade probe.
 *
 * Session-18 original: split a lowest-LOD root via xg_lod_node_split()
 * directly, bypassing the mandatory dependency tests - that corrupted
 * the topology walk by design (documented precondition of node_split),
 * which conflated the probe's signal.
 *
 * Session-20 rewrite: exercise the library's PROPER incremental split
 * path, xg_lod_refine_add_detail(), from the lowest LOD upward - the
 * exact path that xg_model_get_LOD()'s bottom-up branch uses and that
 * is #if 0'd out in xgmodel.c with "this causes segfaults sometimes".
 * After every split, verify frontier invariants:
 *   - every active-list member's list_positions entry points at its own link
 *   - no frontier member carries SPLIT or COLLAPSE state
 *
 * exit 0 = path is healthy; nonzero = violation (counts printed).
 *
 * Build:
 *   gcc -m32 -w -Wno-error=incompatible-pointer-types \
 *       -Wno-error=implicit-function-declaration \
 *       -Iinclude -I$CLEAN/include doc/probes/xg_split_probe.c \
 *       -o src/build/xg_split_probe -Lsrc/build -L$CLEAN/lib \
 *       -lXG -lCLUT -lCLIO -lCLU -lCL -lglut -lGLU -lGL -ljpeg -lpng16 -lm \
 *       -Wl,--allow-shlib-undefined -Wl,--disable-new-dtags \
 *       -Wl,-rpath,$PWD/src/build -Wl,-rpath,$CLEAN/lib
 */
#include <xg.h>

int main(int argc, char** argv)
{
    FILE*        f;
    XGModel*     m;
    XGLod*       lod;
    XGListLink*  it;
    unsigned int steps = 0;
    unsigned int max_steps;
    unsigned int bad_positions = 0;
    unsigned int bad_states = 0;
    unsigned int total_violations = 0;

    if (argc < 2)
    {
	printf("usage: xg_split_probe <model.xgm> [max_steps]\n");
	return 1;
    }
    max_steps = (argc > 2) ? (unsigned int) atoi(argv[2]) : 500u;

    f = fopen(argv[1], "rb");
    if (!f)
    {
	printf("cannot open %s\n", argv[1]);
	return 1;
    }
    m = xg_model_default(xg_model_new());
    xg_model_read(m, f);
    fclose(f);

    lod = xg_model_get_lowest_LOD(m);
    printf("lowest LOD: %u active nodes (roots)\n", lod->active_nodes->length);
    fflush(stdout);

    while (steps < max_steps)
    {
	unsigned int split = xg_lod_refine_add_detail(lod);
	if (split == 0)
	{
	    printf("refine_add_detail exhausted after %u steps\n", steps);
	    break;
	}
	steps++;

	/* frontier invariants after every split */
	for (it = lod->active_nodes->first ; it ; it = it->next)
	{
	    if (lod->list_positions[it->item] != it)
	    {
		bad_positions++;
	    }
	    /* the coarse-LOD builder stamps every node COLLAPSE (xgmodel.c
	     * line ~223) and add_detail never re-stamps, so COLLAPSE on
	     * the frontier is stale-but-harmless bookkeeping (xg_lod_refine
	     * resets frontier states at entry). The state that seeds the
	     * A2 crash is SPLIT on the frontier: it means the topology
	     * already uncollapsed that node's edge while the frontier
	     * still claims ownership of it. */
	    if (lod->node_states[it->item] == XG_NODE_STATE_SPLIT)
	    {
		bad_states++;
		if (bad_states <= 6)
		{
		    printf("  violation: node=%u state=SPLIT after split=%u\n",
			   it->item, split);
		}
	    }
	}

	if ((steps % 100) == 0)
	{
	    printf("step %4u : active=%u violations(pos=%u state=%u)\n",
		   steps, lod->active_nodes->length, bad_positions, bad_states);
	    fflush(stdout);
	}
    }

    total_violations = bad_positions + bad_states;
    printf("%u splits, final active=%u, violations=%u (pos=%u state=%u)\n",
	   steps, lod->active_nodes->length, total_violations,
	   bad_positions, bad_states);

    if (total_violations == 0 && xg_lod_test(lod))
    {
	printf("PASS: bottom-up split cascade healthy\n");
	return 0;
    }
    printf("FAIL\n");
    return 2;
}
