/*
 * xg_units_acos_probe.c - Batch 4 (C9/C10, session 21) numeric anchor.
 *
 * Verifies:
 *  - xg_acos() clamps out-of-range dot products to exact 0/pi instead
 *    of returning NaN;
 *  - the CONE HALF-ANGLE UNIT IS DEGREES end to end: a point light at
 *    distance 4 with a radius-1 occluder must yield asin(1/4) =
 *    14.4776 degrees via cluSetConeSphereVertex -> sv->cone.half_angle;
 *  - xg_shadow_volume_intersect_sphere classifies on-axis IN and
 *    off-axis OUT correctly with the DEG2RAD conversions intact.
 *
 * Build (from repo root):
 *   gcc -m32 -w -Iinclude -I$HOME/working/clean/include \
 *       doc/probes/xg_units_acos_probe.c -o src/build/xg_units_acos_probe \
 *       -Lsrc/build -L$HOME/working/clean/lib \
 *       -L$HOME/working/clean/external/prefix/usr/lib/i386-linux-gnu \
 *       -lXG -lCLUT -lCLIO -lCLU -lCL -lglut -lGLU -lGL -ljpeg -lpng16 -lm \
 *       -Wl,--allow-shlib-undefined -Wl,--disable-new-dtags \
 *       -Wl,-rpath,$PWD/src/build -Wl,-rpath,$HOME/working/clean/lib \
 *       -Wl,-rpath,$HOME/working/clean/external/prefix/usr/lib/i386-linux-gnu
 * Run: ./src/build/xg_units_acos_probe   (expect "B4 PASS", exit 0)
 */
#include <xg.h>
#include <math.h>
int main(void)
{
    int ok = 1;
    printf("xg_acos( 1.0000002f) = %f (want 0)\n", xg_acos(1.0000002f));
    printf("xg_acos(-1.0000002f) = %f (want pi)\n", xg_acos(-1.0000002f));
    printf("xg_acos(        0.5f) = %f (want 1.047198)\n", xg_acos(0.5f));
    if (!(xg_acos(1.0000002f) == 0.0f) || !(fabsf(xg_acos(-1.0000002f) - 3.14159265f) < 1e-6f)) ok = 0;
    if (isnan(xg_acos(2.0f)) || isnan(xg_acos(-2.0f))) ok = 0;

    /* shadow volume end-to-end: point light at z=4, occluder sphere r=1
       at origin; sample sphere far off-axis => OUT, on axis => IN/SPAN */
    XGShadowVolume sv;
    CLvertex zero = {0,0,0};
    CLlight light;
    memset(&light, 0, sizeof light);
    light.position[0] = 0; light.position[1] = 0; light.position[2] = 4; light.position[3] = 1;
    CLUsphere occ; occ.origin = zero; occ.radius = 1.0f;
    xg_shadow_volume_set(&sv, &light, NULL, &occ);
    printf("cone half_angle = %f deg (want asin(1/4)=14.4776)\n", sv.cone.half_angle);
    if (isnan(sv.cone.half_angle) || fabsf(sv.cone.half_angle - 14.4776f) > 0.1f) ok = 0;

    CLUsphere s_in = { {0,0,-2}, 0.2f };
    CLUsphere s_out = { {3,0,-2}, 0.2f };
    int rin  = xg_shadow_volume_intersect_sphere(&sv, &s_in);
    int rout = xg_shadow_volume_intersect_sphere(&sv, &s_out);
    printf("on-axis behind = %d (IN=%d), off-axis = %d (OUT=%d)\n", rin, XG_SHADOW_IN, rout, XG_SHADOW_OUT);
    if (rin != XG_SHADOW_IN || rout != XG_SHADOW_OUT) ok = 0;

    printf(ok ? "B4 PASS\n" : "B4 FAIL\n");
    return ok ? 0 : 1;
}
