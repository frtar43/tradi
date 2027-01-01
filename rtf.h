#ifndef RTF_H
#define RTF_H

#include <gtk/gtk.h>

gboolean rtf_importer(const char *contenu,
                      GtkTextBuffer *buffer);

#endif
