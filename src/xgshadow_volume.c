/*
  The eXperimental Geometry (XG) Library
  http://www.onetwenty.org

  $Revision: 520 $
  $Date: 2009-09-26 15:01:23 +0800 (Sat, 26 Sep 2009) $

  Purpose : Functions acting upon the XGShadowVolume struct.
*/

#include <xg.h>

/*!
  \brief Mallocs space for a new XGShadowVolume struct.

  \return A pointer to the new XGShadowVolume struct.
*/
XGShadowVolume* xg_shadow_volume_new(void)
{
    return (XGShadowVolume*) CL_MALLOC(sizeof(XGShadowVolume));
}

/*!
  \brief Frees the space malloc'ed for this XGShadowVolume struct.

  \param sv The XGShadowVolume struct to free.
*/
void xg_shadow_volume_delete(XGShadowVolume* sv)
{
    free(sv);
}

/*!
  \brief Copies the contents of a XGShadowVolume to a second XGShadowVolume.

  \param dest The destination XGShadowVolume.

  \param src The source XGShadowVolume.

  \return A pointer to the destination.
*/
XGShadowVolume* xg_shadow_volume_copy(XGShadowVolume* dest, const XGShadowVolume* src)
{
    cluCopySphere(&dest->sphere, &src->sphere);
    cluCopyCone(&dest->cone, &src->cone);
    cluCopyPlane(&dest->plane, &src->plane);
    
    return dest;
}

/*!
  \brief Sets the values in an existing XGShadowVolume to suitable defaults.

  \param sv The XGShadowVolume structure to default.

  \return A pointer to the existing XGShadowVolume.
*/
XGShadowVolume* xg_shadow_volume_default(XGShadowVolume* sv)
{
    cluDefaultSphere(&sv->sphere);
    cluDefaultCone(&sv->cone);
    cluDefaultPlane(&sv->plane);
    return sv;
}

/*!
  \brief Prints the contents of a XGShadowVolume struct.

  \param sv A pointer to the XGShadowVolume struct to print.

  \return True, if the print preforms correctly, false otherwise.  
*/
bool xg_shadow_volume_print(const XGShadowVolume* sv)
{
    cluPrintSphere(&sv->sphere);
    cluPrintCone(&sv->cone);
    cluPrintPlane(&sv->plane);

    return true;
}

/*!
  \brief Function to setup a XGShadowVolume struct given a light source and
  a occludin sphere to cast the shadow.

  \param sv A pointer to the XGShadowVolume struct to setup

  \param light A pointer to the light source being occluded.

  \param occluder_offset The offset of the occluder object from the origin.

  \param occluder A pointer to the CLUsphere that is casting the shadow.

  \todo I guess eventually the occluder_offset should be a transform, since
  the offset of the occluder from the origin may be more complex than a simple
  translation.
*/
XGShadowVolume* xg_shadow_volume_set(XGShadowVolume* sv,
				     CLlight* light,
				     CLvertex* occluder_offset,
				     CLUsphere* occluder)
{
    CLnormal plane_normal;
    CLvertex plane_vertex;
    CLvertex light_vertex;
    
    float d;
    float pt2;
    float h;
    CLnormal offset;
    
    /* setup light vertex */
    cluSetVertex(&light_vertex, light->position[0], light->position[1], light->position[2]);
    
    /* copy occluding sphere into shadow volume */
    cluCopySphere(&sv->sphere, occluder);

    /* adjust sphere due to occluder_offset */
    cluVertexAdd(&sv->sphere.origin, (CLnormal*) occluder_offset);

    /* calculate shadow cone */
    cluSetConeSphereVertex(&sv->cone, &sv->sphere, &light_vertex);

    cluSetNormal(&plane_normal,
		 sv->cone.direction.i,
		 sv->cone.direction.j,
		 sv->cone.direction.k);
    
    
    d = cluVertexDistance(&occluder->origin, &light_vertex); 
    pt2 = (d + occluder->radius) * (d - occluder->radius);
    h = sqrt(pt2 + occluder->radius * occluder->radius);
    
    clCopyNormal(&offset, &sv->cone.direction);
    cluNormalScale(&offset, h);
    
    clCopyVertex(&plane_vertex, &sv->cone.origin);
    cluVertexAdd(&plane_vertex, &offset);
    
    cluSetPlaneVertexNormal(&sv->plane,
			    &plane_vertex,
			    &plane_normal);

    return sv;
}

int xg_shadow_volume_intersect_sphere(const XGShadowVolume* volume, const CLUsphere* sphere)
{
    float angle;             /* radians */
    float temp_cone_angle;   /* radians */
    float volume_cone_angle; /* radians */
    CLUcone temp_cone;
    
    /*
      create a temporary cone whose:
      - origin is the same as the shadow volume cone origin.
      - direction points toward the center of sphere
      - half_angle is sufficient to tightly enclose sphere.
    */
    
    cluSetConeSphereVertex(&temp_cone, sphere, &volume->cone.origin);
    
    /*
      calculate the angle between the shadow volume cone direction and the
      temp cone direction
    */
    angle = xg_acos((cluNormalDotProduct(&volume->cone.direction,
					 &temp_cone.direction)));  /* batch4: NaN-proof */
    
    /*
      determine the correct values for temp_cone_angle and volume_cone_angle
      in radians
    */
    temp_cone_angle =   CL_DEG2RAD(temp_cone.half_angle);
    volume_cone_angle = CL_DEG2RAD(volume->cone.half_angle);
    
#if 0
    /* debug */
    printf("angle %f (%fdeg)\n", angle, CL_RAD2DEG(angle));
    /* end debug */
#endif
    
    if (angle > (volume_cone_angle + temp_cone_angle))
    {
#if 0
	/* debug */
	printf("angle %f > (volume half angle %f + temp cone half angle %f) \n",
	       angle,
	       volume_cone_angle,
	       temp_cone_angle);
	/* end debug */
#endif
	
	return XG_SHADOW_OUT;
    }
    
    if (volume_cone_angle > temp_cone_angle)
    {
	if (angle + temp_cone_angle <= volume_cone_angle)
	{
	    return XG_SHADOW_IN;
	}
    }
    
#if 0
    /* debug */
    printf("angle + temp cone angle %f ... volume half angle %f\n",
	   angle + temp_cone_angle,
	   volume_cone_angle);
    /* end debug */
#endif    

    return XG_SHADOW_SPAN;
}

