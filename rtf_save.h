#ifndef RTF_SAVE_H
#define RTF_SAVE_H

#include <gtk/gtk.h>

/* Enregistre le contenu d'un GtkTextBuffer en RTF */

gboolean enregistrer_rtf(
    GtkTextBuffer *buffer,
    GFile *file,
    GError **error
);

#endif
