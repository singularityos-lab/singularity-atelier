#define _GNU_SOURCE
#include <foundation/runtime.h>
#include <lcms2.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void atelier_lab_to_rgb(const double *lab, double *rgb)
{
    cmsHPROFILE from = cmsCreateLab4Profile(NULL);
    cmsHPROFILE to = cmsCreate_sRGBProfile();
    cmsHTRANSFORM change = cmsCreateTransform(from, TYPE_Lab_DBL, to, TYPE_RGB_DBL, INTENT_RELATIVE_COLORIMETRIC, 0);
    if (change) {
        cmsDoTransform(change, lab, rgb, 1);
        cmsDeleteTransform(change);
    }
    cmsCloseProfile(from);
    cmsCloseProfile(to);
}

/* Shows how a colour looks on the device of a profile. Gives 0 when the profile cannot be read. */
int32_t atelier_soft_proof(const fdn_string *path, const double *rgb, double *result)
{
    char *name = strndup(path->data ? path->data : "", path->length);
    cmsHPROFILE target = name ? cmsOpenProfileFromFile(name, "r") : NULL;
    free(name);
    if (!target)
        return 0;
    cmsHPROFILE screen = cmsCreate_sRGBProfile();
    cmsHTRANSFORM change = cmsCreateProofingTransform(screen, TYPE_RGB_DBL, screen, TYPE_RGB_DBL, target,
                                                      INTENT_PERCEPTUAL, INTENT_RELATIVE_COLORIMETRIC,
                                                      cmsFLAGS_SOFTPROOFING);
    if (change) {
        cmsDoTransform(change, rgb, result, 1);
        cmsDeleteTransform(change);
    }
    cmsCloseProfile(screen);
    cmsCloseProfile(target);
    return 1;
}
