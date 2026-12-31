/* the installer wears the same sky as the app */
#include "../../src/sky.c"

bool theme_read(int i, void *look, unsigned size)      /* and has no plugins */
{
    (void)i; (void)look; (void)size;
    return false;
}
