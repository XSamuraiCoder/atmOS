/* The installed plugins (atmos_plugin.h). */
#ifndef ATMOS_PLUGINS_H
#define ATMOS_PLUGINS_H

#include "atmos.h"

void plugins_scan(void);                                /* once, before anything else here */

bool plugin_menus(void);                                /* is there a TI-OS menu plugin? */

int theme_count(void);
const char *theme_name(int i);
bool theme_read(int i, void *look, unsigned size);

int font_count(void);
const char *font_name(int i);
const void *font_load(int i);                           /* NULL: not usable */

int plugin_app_count(void);
const char *plugin_app_name(int i);
const app_t *plugin_app_load(int i);                    /* NULL: no room */

#endif
