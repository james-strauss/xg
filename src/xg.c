/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Miscellaneous support functions.
*/

#include <xg.h>

static char  print_string[XG_DEFAULT_STRING_LENGTH];

static char* enum_strings[] = {
    "XG_NODE_TYPE_SUPERROOT",
    "XG_NODE_TYPE_ROOT",
    "XG_NODE_TYPE_INTERNAL",
    "XG_NODE_TYPE_LEAF",
    "XG_NODE_TYPE_LEAFROOT",
    "XG_NODE_TYPE_DUMMY",
    "XG_NODE_TYPE_UNKNOWN",

    "XG_OP_UNKNOWN",
    "XG_OP_JUMP_SPLIT",
    "XG_OP_SPLIT",
    "XG_OP_NOOP",
    "XG_OP_COLLAPSE",
    "XG_OP_JUMP_COLLAPSE",

    "XG_NODE_STATE_SPLIT",
    "XG_NODE_STATE_ACTIVE",
    "XG_NODE_STATE_ACTIVESTABLE",
    "XG_NODE_STATE_COLLAPSED",

    "XG_VIS_UNKNOWN",
    "XG_VIS_INVISIBLE_OUTSIDE_VIEW_VOLUME",
    "XG_VIS_INVISIBLE_BACKFACING_NORMALS",
    "XG_VIS_INVISIBLE_INSUFFICIENT_SCREENSPACE",
    "XG_VIS_INVISIBLE_NOT_SILHOUETTE",
    "XG_VIS_VISIBLE_PARTIAL",
    "XG_VIS_VISIBLE"
};

/*!
  Usable AlmostEqual function

  \note From http://www.cygnus-software.com/papers/comparingfloats/comparingfloats.htm
*/
bool AlmostEqual2sComplement(float A, float B, int maxUlps)
{
    int aInt;
    int bInt;
    int intDiff;

    // Make sure maxUlps is non-negative and small enough that the
    // default NAN won't compare as equal to anything.
    assert(maxUlps > 0 && maxUlps < 4 * 1024 * 1024);

    aInt = *(int*)&A;

    // Make aInt lexicographically ordered as a twos-complement int

    if (aInt < 0)

        aInt = 0x80000000 - aInt;

    // Make bInt lexicographically ordered as a twos-complement int

    bInt = *(int*)&B;

    if (bInt < 0)

        bInt = 0x80000000 - bInt;

    intDiff = abs(aInt - bInt);

    if (intDiff <= maxUlps)

        return true;

    return false;

}

/*!
  \brief Translates a unsigned int #define from xg.h into its human readable form.

  \param define The #define to translate.

  \returns A pointer to an internal string containing the translation.

  \note This string is internal to the library and is pre-allocated. The user should not free it.
*/
/*!
  \brief acos() with the input clamped to [-1, 1].

  Unit-direction dot products routinely land at 1+epsilon / -1-epsilon
  after float rounding; the 2007 code fed those straight to acos() and
  silently propagated NaN through cone visibility tests (XG-REVIEW C9,
  batch 4 session 21). At the endpoints the clamp returns the exact
  0/pi angle, which is the geometrically correct limit.

  \param x The value for which to compute the arc cosine.

  \return The angle in radians in [0, pi].
*/
float xg_acos(float x)
{
    if (x <= -1.0f)
    {
	return 3.14159265358979323846f;
    }
    if (x >= 1.0f)
    {
	return 0.0f;
    }
    return (float)acos((double)x);
}

char* xg_define_translate(unsigned int define)
{
    sprintf(print_string, "%s", enum_strings[define]);
    return print_string;
}

/*!
  \brief Translates a bool into its human readable form.

  \param value The boolean to translate.

  \returns A pointer to an internal string containing the translation.

  \note This string is internal to the library and is pre-allocated. The user should not free it.
*/
char* xg_bool_translate(bool value)
{
    if (value)
    {
	sprintf(print_string, "true");
    }
    else
    {
	sprintf(print_string, "false");
    }
    return print_string;
}

/*!
  \brief Calculate the quality of the triangle described by three vertices.
*/
float triangle_quality(CLvertex* v0, CLvertex* v1, CLvertex* v2)
{
    CLnormal a;
    CLnormal b;
    CLnormal c;

    float a_length;
    float b_length;
    float c_length;

    float lengths;

    float area;
    float denominator;

    float quality;

    /* calculate the vector for each edge */
    cluNormalDifference(&a, v0, v1);
    cluNormalDifference(&b, v1, v2);
    cluNormalDifference(&c, v2, v0);
    
    /* calculate magnitudes (lengths) of each edge */
    a_length = cluNormalMagnitude(&a);
    b_length = cluNormalMagnitude(&b);
    c_length = cluNormalMagnitude(&c);
    
    /*
      calculate the area of the triangle
      - according to Heron's formula:
      area = sqrt((a+b+c) (a+b-c) (b+c-a) (c+a-b)) / 4
    */
    lengths = (a_length + b_length + c_length) *
	(a_length + b_length - c_length) *
	(b_length + c_length - a_length) *
	(c_length + a_length - b_length);
    
#if 0
    printf("lengths = %f\n", lengths);
#endif

    if (flt_equals(lengths,0.0f))
    {
	area = 0.0f;
    }
    else
    {
	area = sqrt(lengths) / 4.0f;
    }

#if 0
    printf("area = %f\n", area);
#endif

    /*
      calculate the of the triangle quality
      - according to Gueziec
      quality = 4 * sqrt(3) * area / (a^2 + b^2 + c^2)
    */
    denominator = (a_length*a_length) + (b_length*b_length) + (c_length*c_length);

    

    quality = 4.0f * sqrt(3.0f) * area / denominator;

    /* debug */
    if (quality <= -XG_EPSILON)
    {
	printf("a_length = %f\n", a_length);
	printf("b_length = %f\n", b_length);
	printf("c_length = %f\n", c_length);
	printf("lengths = %f\n", lengths);
	if (flt_equals(lengths,0.0f))
	{
	    printf("area set manually\n");
	}
	printf("area = %f\n", area);
	printf("denominator = %f\n", area);

	if (flt_equals(denominator,0.0f))
	{
	    printf("div by zero\n");
	}
	else
	{
	    printf("denominator not zero\n");
	}
	
	printf("quality = %f\n", quality);
	/* Batch 5 (session 21): a (numerically impossible) negative
	 * triangle quality aborted the process; report, clamp, continue. */
	quality = 0.0f;
    }
    /* end debug */

    return quality;
}
