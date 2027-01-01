#include "rtf.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

typedef struct
{
    gboolean gras;
    gboolean italique;
    gboolean souligne;
    gboolean ignorer;

    int taille;
    int alignement;
    int uc;

} EtatRTF;

typedef struct
{
    GtkTextBuffer *buffer;
    EtatRTF etat;
    GArray *pile;

    int codepage;
    int debut_paragraphe;

} LecteurRTF;

static GtkTextTag *obtenir_ou_creer_tag(GtkTextBuffer *buffer, const char *nom)
{
    GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buffer);
    GtkTextTag *tag = gtk_text_tag_table_lookup(table, nom);

    if (tag != NULL)
        return tag;

    if (strcmp(nom, "gras") == 0)
        return gtk_text_buffer_create_tag(buffer, nom, "weight", PANGO_WEIGHT_BOLD, NULL);
    if (strcmp(nom, "italique") == 0)
        return gtk_text_buffer_create_tag(buffer, nom, "style", PANGO_STYLE_ITALIC, NULL);
    if (strcmp(nom, "souligne") == 0)
        return gtk_text_buffer_create_tag(buffer, nom, "underline", PANGO_UNDERLINE_SINGLE, NULL);
    if (strcmp(nom, "align_centre") == 0)
        return gtk_text_buffer_create_tag(buffer, nom, "justification", GTK_JUSTIFY_CENTER, NULL);
    if (strcmp(nom, "align_droite") == 0)
        return gtk_text_buffer_create_tag(buffer, nom, "justification", GTK_JUSTIFY_RIGHT, NULL);
    if (strcmp(nom, "align_gauche") == 0)
        return gtk_text_buffer_create_tag(buffer, nom, "justification", GTK_JUSTIFY_LEFT, NULL);

    return NULL;
}

static void preparer_styles(GtkTextBuffer *buffer)
{
    obtenir_ou_creer_tag(buffer, "gras");
    obtenir_ou_creer_tag(buffer, "italique");
    obtenir_ou_creer_tag(buffer, "souligne");
    obtenir_ou_creer_tag(buffer, "align_gauche");
    obtenir_ou_creer_tag(buffer, "align_centre");
    obtenir_ou_creer_tag(buffer, "align_droite");
}

static void appliquer_alignement(LecteurRTF *lecteur)
{
    GtkTextBuffer *buffer = lecteur->buffer;
    int position_fin = gtk_text_buffer_get_char_count(buffer);

    /* S'il n'y a pas de nouveau texte depuis le dernier paragraphe, on ne fait rien */
    if (lecteur->debut_paragraphe >= position_fin)
        return;

    GtkTextIter debut, fin;
    gtk_text_buffer_get_iter_at_offset(buffer, &debut, lecteur->debut_paragraphe);
    gtk_text_buffer_get_iter_at_offset(buffer, &fin, position_fin);

    /* Récupérer la justification demandée */
    GtkJustification justif = GTK_JUSTIFY_LEFT;
    const char *nom_tag = NULL;

    if (lecteur->etat.alignement == 1)
    {
        nom_tag = "align_centre";
        justif = GTK_JUSTIFY_CENTER;
    }
    else if (lecteur->etat.alignement == 2)
    {
        nom_tag = "align_droite";
        justif = GTK_JUSTIFY_RIGHT;
    }
    else if (lecteur->etat.alignement == 3)
    {
        nom_tag = "align_justifie";
        justif = GTK_JUSTIFY_FILL;
    }

    if (nom_tag != NULL)
    {
        GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buffer);
        GtkTextTag *tag = gtk_text_tag_table_lookup(table, nom_tag);

        if (tag == NULL)
        {
            tag = gtk_text_buffer_create_tag(buffer, nom_tag,
                                             "justification", justif,
                                             NULL);
        }
        else
        {
            g_object_set(tag, "justification", justif, NULL);
        }

        /* Priorité maximale pour surpasser le style par défaut */
        gtk_text_tag_set_priority(tag, gtk_text_tag_table_get_size(table) - 1);
        gtk_text_buffer_apply_tag(buffer, tag, &debut, &fin);

    }

    lecteur->debut_paragraphe = position_fin;
}




static void inserer_texte(LecteurRTF *lecteur, const char *texte)
{
    if (lecteur->etat.ignorer || texte == NULL || *texte == '\0')
        return;

    GtkTextBuffer *buffer = lecteur->buffer;
    GtkTextIter fin;

    gtk_text_buffer_get_end_iter(buffer, &fin);
    int position = gtk_text_iter_get_offset(&fin);

    gtk_text_buffer_insert(buffer, &fin, texte, -1);

    GtkTextIter debut;
    gtk_text_buffer_get_iter_at_offset(buffer, &debut, position);
    gtk_text_buffer_get_end_iter(buffer, &fin);

    EtatRTF *e = &lecteur->etat;

    if (e->gras)
    {
        GtkTextTag *tag = obtenir_ou_creer_tag(buffer, "gras");
        if (tag) gtk_text_buffer_apply_tag(buffer, tag, &debut, &fin);
    }

    if (e->italique)
    {
        GtkTextTag *tag = obtenir_ou_creer_tag(buffer, "italique");
        if (tag) gtk_text_buffer_apply_tag(buffer, tag, &debut, &fin);
    }

        if (e->souligne)
    {
        GtkTextTag *tag = obtenir_ou_creer_tag(buffer, "souligne");
        if (tag) gtk_text_buffer_apply_tag(buffer, tag, &debut, &fin);
    }

    /* Appliquer la taille de police lue */
    if (e->taille > 0)
    {
        char nom_taille[32];
        snprintf(nom_taille, sizeof(nom_taille), "taille_%d", e->taille);

        GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buffer);
        GtkTextTag *tag_taille = gtk_text_tag_table_lookup(table, nom_taille);

        if (tag_taille == NULL)
        {
            tag_taille = gtk_text_buffer_create_tag(buffer, nom_taille,
                                                    "size-points", (double)e->taille,
                                                    NULL);
        }
        gtk_text_buffer_apply_tag(buffer, tag_taille, &debut, &fin);
    }

}

static void inserer_unicode(LecteurRTF *lecteur, gunichar caractere)
{
    if (!g_unichar_validate(caractere))
        caractere = 0xFFFD;

    char utf8[7] = {0};
    int longueur = g_unichar_to_utf8(caractere, utf8);
    utf8[longueur] = '\0';

    inserer_texte(lecteur, utf8);
}

static void inserer_octet(LecteurRTF *lecteur, unsigned char octet)
{
    char source[2] = {(char)octet, '\0'};
    char encodage[32];
    snprintf(encodage, sizeof(encodage), "WINDOWS-%d", lecteur->codepage);

    GError *erreur = NULL;
    char *utf8 = g_convert(source, 1, "UTF-8", encodage, NULL, NULL, &erreur);

    if (utf8 != NULL)
    {
        inserer_texte(lecteur, utf8);
        g_free(utf8);
    }
    else
    {
        inserer_unicode(lecteur, 0xFFFD);
        g_clear_error(&erreur);
    }
}

static gboolean destination_ignoree(const char *cmd)
{
    static const char *destinations[] = {
        "fonttbl", "colortbl", "stylesheet", "info", "pict",
        "header", "footer", "generator", NULL
    };

    for (int i = 0; destinations[i]; i++)
    {
        if (strcmp(cmd, destinations[i]) == 0)
            return TRUE;
    }
    return FALSE;
}

static void traiter_commande(LecteurRTF *lecteur, const char *cmd, int valeur, gboolean parametre)
{



    EtatRTF *e = &lecteur->etat;

    /* Affiche toutes les commandes d'alignement lues */
    if (strcmp(cmd, "qc") == 0 || strcmp(cmd, "qr") == 0 || strcmp(cmd, "ql") == 0 || strcmp(cmd, "pard") == 0)
    {
        g_print("[CMD RTF LUE] Commande : \\%s (ignorer=%d)\n", cmd, e->ignorer);
    }

    if (destination_ignoree(cmd))
    {
        e->ignorer = TRUE;
        return;
    }


    if (strcmp(cmd, "ansicpg") == 0 && parametre)
    {
        if (valeur == 1252)
            lecteur->codepage = valeur;
        return;
    }

    if (e->ignorer)
        return;

    /* Gestion rigoureuse de \b, \b0, \i, \i0, \ul, \ulnone */
    if (strcmp(cmd, "b") == 0)
    {
        e->gras = (!parametre) || (valeur != 0);
    }
    else if (strcmp(cmd, "i") == 0)
    {
        e->italique = (!parametre) || (valeur != 0);
    }
    else if (strcmp(cmd, "ul") == 0)
    {
        e->souligne = (!parametre) || (valeur != 0);
    }
    else if (strcmp(cmd, "ulnone") == 0)
    {
        e->souligne = FALSE;
    }
    else if (strcmp(cmd, "qc") == 0)
    {
        e->alignement = 1;
    }
    else if (strcmp(cmd, "qr") == 0)
    {
        e->alignement = 2;
    }
    else if (strcmp(cmd, "ql") == 0 || strcmp(cmd, "pard") == 0)
    {
        e->alignement = 0;
    }
        else if (strcmp(cmd, "par") == 0)
    {
        appliquer_alignement(lecteur);
        inserer_texte(lecteur, "\n");
        lecteur->debut_paragraphe = gtk_text_buffer_get_char_count(lecteur->buffer);
    }

    else if (strcmp(cmd, "tab") == 0)
    {
        inserer_texte(lecteur, "\t");
    }

    else if (strcmp(cmd, "fs") == 0 && parametre)
    {
        e->taille = valeur / 2; /* Convertir les demi-points RTF en points */
    }
}

gboolean rtf_importer(const char *contenu, GtkTextBuffer *buffer)
{
    if (contenu == NULL || buffer == NULL)
        return FALSE;

    if (strncmp(contenu, "{\\rtf", 5) != 0)
        return FALSE;

        LecteurRTF lecteur = {0};
    lecteur.buffer = buffer;
    lecteur.codepage = 1252;
    lecteur.debut_paragraphe = 0;
    lecteur.etat.taille = 12; /* <-- Placer ici */
    lecteur.pile = g_array_new(FALSE, FALSE, sizeof(EtatRTF));


    preparer_styles(buffer);
    gtk_text_buffer_set_text(buffer, "", -1);

    const unsigned char *p = (const unsigned char *)contenu;
    int profondeur = 0;

    while (*p)
    {
        if (*p == '{')
        {
            g_array_append_val(lecteur.pile, lecteur.etat);
            profondeur++;
            p++;
            continue;
        }

                if (*p == '}')
        {
            /* On applique l'alignement avant que le dépilement n'efface l'état */
            appliquer_alignement(&lecteur);

            if (profondeur > 0 && lecteur.pile->len > 0)
            {
                /* On conserve l'alignement courant pour ne pas revenir à gauche sur la fin du doc */
                int align_garde = lecteur.etat.alignement;

                lecteur.etat = g_array_index(lecteur.pile, EtatRTF, lecteur.pile->len - 1);
                g_array_set_size(lecteur.pile, lecteur.pile->len - 1);
                profondeur--;

                /* Si on est dans le corps du texte, on ne perd pas l'alignement de la ligne */
                if (!lecteur.etat.ignorer)
                {
                    lecteur.etat.alignement = align_garde;
                }
            }
            p++;
            continue;
        }


        if (*p == '\\')
        {
            p++;
            if (*p == '\0') break;

            if (*p == '\\' || *p == '{' || *p == '}')
            {
                inserer_unicode(&lecteur, *p);
                p++;
                continue;
            }

            if (*p == '*')
            {
                lecteur.etat.ignorer = TRUE;
                p++;
                continue;
            }

            if (!g_ascii_isalpha(*p))
            {
                p++;
                continue;
            }

            char commande[64];
            int n = 0;
            while (g_ascii_isalpha(*p) && n < 63)
            {
                commande[n++] = (char)*p++;
            }
            commande[n] = '\0';

            gboolean parametre = FALSE;
            int valeur = 0;

            if (*p == '-' || g_ascii_isdigit(*p))
            {
                char *fin = NULL;
                valeur = (int)strtol((const char *)p, &fin, 10);
                p = (const unsigned char *)fin;
                parametre = TRUE;
            }

            /* Un espace unique apres une commande de controle est un delimiteur RTF */
            if (*p == ' ')
                p++;

            traiter_commande(&lecteur, commande, valeur, parametre);
            continue;
        }

        if (*p == '\r' || *p == '\n')
        {
            p++;
            continue;
        }

        if (!lecteur.etat.ignorer)
        {
            if (*p < 128)
                inserer_unicode(&lecteur, *p);
            else
                inserer_octet(&lecteur, *p);
        }

        p++;
    }

    lecteur.etat.taille = 12;

    appliquer_alignement(&lecteur);
    g_array_free(lecteur.pile, TRUE);
    return TRUE;
}
