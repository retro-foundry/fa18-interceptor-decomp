#ifndef FA18_PLACEMENT_VISIBILITY_H
#define FA18_PLACEMENT_VISIBILITY_H
/* Original draw rejection caches belong to the original camera/frustum.
 * An isolated extended image must evaluate its own visibility each time. */
enum PlacementVisibility {
    PLACEMENT_VISIBILITY_CACHED,
    PLACEMENT_VISIBILITY_CURRENT_IMAGE
};
#endif
