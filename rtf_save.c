#include "rtf_save.h"
#include <string.h>
#include <stdio.h>

static void ajouter_unite_unicode(GString *rtf, guint16 unite)
{
    int valeur = (unite > 32767) ? (int)unite - 65536 : (int)unite;
    g_string_append_printf(rtf, "\\u%d?", valeur);
}

static void ajouter_caractere_rtf(GString *rtf, gunichar c)
{
    if (c == '\\' || c == '{' || c == '}')
    {
        g_string_append_c(rtf, '\\');
        g_string_append_c(rtf, (char)c);
    }
    else if (c == '\t')
    {
        g_string_append(rtf, "\\tab ");
    }
    else if (c == '\r')
    {
        /* Ignore */
    }
    else if (c >= 32 && c <= 126)
    {
        g_string_append_c(rtf, (char)c);
    }
    else if (c > 0xFFFF)
    {
        guint32 val = c - 0x10000;
        guint16 haut = 0xD800 + (val >> 10);
        guint16 bas = 0xDC00 + (val & 0x3FF);
        ajouter_unite_unicode(rtf, haut);
        ajouter_unite_unicode(rtf, bas);
    }
    else
    {
        ajouter_unite_unicode(rtf, (guint16)c);
    }
}

/* Verifie la presence d'un tag (supporte "gras" ET "rtf_gras") */
static gboolean has_style(const GtkTextIter *iter, GtkTextTag *t1, GtkTextTag *t2)
{
    if (t1 && gtk_text_iter_has_tag(iter, t1)) return TRUE;
    if (t2 && gtk_text_iter_has_tag(iter, t2)) return TRUE;
    return FALSE;
}

/* Verifie si un iter possede l'un des tags de la liste */
static gboolean iter_a_un_des_tags(const GtkTextIter *iter, GtkTextTagTable *table, const char **noms)
{
    for (int i = 0; noms[i] != NULL; i++)
    {
        GtkTextTag *t = gtk_text_tag_table_lookup(table, noms[i]);
        if (t && gtk_text_iter_has_tag(iter, t))
            return TRUE;
    }
    return FALSE;
}

/* Verifie si la ligne courante contient un tag d'alignement donne */
static gboolean ligne_a_tag(const GtkTextIter *debut_ligne, GtkTextTagTable *table, const char **noms)
{
    GtkTextIter iter = *debut_ligne;
    while (!gtk_text_iter_is_end(&iter))
    {
        if (iter_a_un_des_tags(&iter, table, noms))
            return TRUE;
        if (gtk_text_iter_get_char(&iter) == '\n')
            break;
        gtk_text_iter_forward_char(&iter);
    }
    return FALSE;
}


static int trouver_taille_iter(const GtkTextIter *iter)
{
    GSList *tags = gtk_text_iter_get_tags(iter);
    int pt = 12; /* Par défaut 12 pt */

    for (GSList *l = tags; l != NULL; l = l->next)
    {
        GtkTextTag *t = GTK_TEXT_TAG(l->data);
        gchar *nom = NULL;
        g_object_get(t, "name", &nom, NULL);
        if (nom && strncmp(nom, "taille_", 7) == 0)
        {
            pt = atoi(nom + 7);
            g_free(nom);
            break;
        }
        g_free(nom);
    }
    g_slist_free(tags);
    return pt;
}


static GString *convertir_buffer_rtf(GtkTextBuffer *buffer)
{
    GString *rtf = g_string_new(
        "{\\rtf1\\ansi\\ansicpg1252\\uc1\n"
        "{\\fonttbl{\\f0\\fnil Sans;}}\n"
        "\\f0\\fs24\n"
    );

    GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buffer);

    const char *tags_centre[] = {"align_centre", "centre", "centrer", "rtf_centre", NULL};
    const char *tags_droite[] = {"align_droite", "droite", "rtf_droite", NULL};
    const char *tags_justifie[] = {"align_justifie", "justifie", "justifier", NULL};
    const char *tags_gras[] = {"gras", "bold", "rtf_gras", NULL};
    const char *tags_italique[] = {"italique", "italic", "rtf_italique", NULL};
    const char *tags_souligne[] = {"souligne", "underline", "rtf_souligne", NULL};

    GtkTextIter iter;
    gtk_text_buffer_get_start_iter(buffer, &iter);

    gboolean en_gras = FALSE;
    gboolean en_italique = FALSE;
    gboolean en_souligne = FALSE;
    gboolean debut_paragraphe = TRUE;
    int taille_courante = 12;

    while (!gtk_text_iter_is_end(&iter))
    {
        if (debut_paragraphe)
        {
            if (ligne_a_tag(&iter, table, tags_centre))
                g_string_append(rtf, "\\pard\\qc\n");
            else if (ligne_a_tag(&iter, table, tags_droite))
                g_string_append(rtf, "\\pard\\qr\n");
            else if (ligne_a_tag(&iter, table, tags_justifie))
                g_string_append(rtf, "\\pard\\qj\n");
            else
                g_string_append(rtf, "\\pard\\ql\n");

            if (en_gras) g_string_append(rtf, "\\b ");
            if (en_italique) g_string_append(rtf, "\\i ");
            if (en_souligne) g_string_append(rtf, "\\ul ");

            debut_paragraphe = FALSE;
        }

        gunichar c = gtk_text_iter_get_char(&iter);

        if (c == '\n')
        {
            g_string_append(rtf, "\\par\n");
            debut_paragraphe = TRUE;
            gtk_text_iter_forward_char(&iter);
            continue;
        }

        /* Vérification de la taille */
        int taille_pt = trouver_taille_iter(&iter);
        if (taille_pt != taille_courante)
        {
            taille_courante = taille_pt;
            g_string_append_printf(rtf, "\\fs%d ", taille_courante * 2);
        }

        /* Vérification du gras, italique, souligné */
        gboolean veut_gras = iter_a_un_des_tags(&iter, table, tags_gras);
        gboolean veut_italique = iter_a_un_des_tags(&iter, table, tags_italique);
        gboolean veut_souligne = iter_a_un_des_tags(&iter, table, tags_souligne);

        if (veut_gras != en_gras)
        {
            en_gras = veut_gras;
            g_string_append(rtf, en_gras ? "\\b " : "\\b0 ");
        }

        if (veut_italique != en_italique)
        {
            en_italique = veut_italique;
            g_string_append(rtf, en_italique ? "\\i " : "\\i0 ");
        }

        if (veut_souligne != en_souligne)
        {
            en_souligne = veut_souligne;
            g_string_append(rtf, en_souligne ? "\\ul " : "\\ulnone ");
        }

        ajouter_caractere_rtf(rtf, c);
        gtk_text_iter_forward_char(&iter);
    }

    if (en_gras) g_string_append(rtf, "\\b0 ");
    if (en_italique) g_string_append(rtf, "\\i0 ");
    if (en_souligne) g_string_append(rtf, "\\ulnone ");

    g_string_append(rtf, "\n}\n");
    return rtf;
}



gboolean enregistrer_rtf(GtkTextBuffer *buffer,
                         GFile *file,
                         GError **error)
{
    if (buffer == NULL || file == NULL)
        return FALSE;

    GString *rtf = convertir_buffer_rtf(buffer);

    gboolean resultat = g_file_replace_contents(
        file,
        rtf->str,
        rtf->len,
        NULL,
        FALSE,
        G_FILE_CREATE_NONE,
        NULL,
        NULL,
        error
    );

    g_string_free(rtf, TRUE);
    return resultat;
}
