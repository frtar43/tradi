#include <gtk/gtk.h>
#include <stdlib.h>
#include <time.h>
#include "rtf_save.h"
#include "rtf.h"
#include <sqlite3.h>
#include "exposes_dogmatiques.h"
#include "questions_catechisme.h"


typedef struct {
    GtkWidget *label_ref;
    GtkWidget *label_texte;
    GtkWidget *label_grammaire;
    sqlite3   *db;
} VueVulgate;

// Tire un extrait aléatoire depuis tradi.db
static void charger_lecture_aleatoire(VueVulgate *vue) {
    if (!vue || !vue->db) return;

    // 1. Piocher un verset parmi les 31 100 versets de la Bible
    const char *sql_verset =
        "SELECT livre || ' ' || chapitre || ', ' || verset, texte_latin "
        "FROM bible_vulgate ORDER BY RANDOM() LIMIT 1;";

    // 2. Piocher une règle de grammaire au hasard dans la banque
    const char *sql_regle =
        "SELECT titre || ' : ' || explication "
        "FROM regles_grammaire ORDER BY RANDOM() LIMIT 1;";

    sqlite3_stmt *stmt_v;
    sqlite3_stmt *stmt_r;

    // Lecture du verset
    if (sqlite3_prepare_v2(vue->db, sql_verset, -1, &stmt_v, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt_v) == SQLITE_ROW) {
            const char *ref   = (const char *)sqlite3_column_text(stmt_v, 0);
            const char *texte = (const char *)sqlite3_column_text(stmt_v, 1);

            // Référence biblique (ex : Genesis 1, 1)
            char *markup_ref = g_strdup_printf(
                "<span size='large' weight='bold' foreground='#8B0000'>%s</span>",
                ref ? ref : ""
            );
            gtk_label_set_markup(GTK_LABEL(vue->label_ref), markup_ref);
            g_free(markup_ref);

            // Texte latin officiel de la Vulgate
            char *markup_texte = g_strdup_printf(
                "<span font_family='Georgia, Garamond, serif' size='14336'>« %s »</span>",
                texte ? texte : ""
            );
            gtk_label_set_markup(GTK_LABEL(vue->label_texte), markup_texte);
            g_free(markup_texte);
        }
        sqlite3_finalize(stmt_v);
    }

    // Lecture d'un rappel grammatical
    if (sqlite3_prepare_v2(vue->db, sql_regle, -1, &stmt_r, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt_r) == SQLITE_ROW) {
            const char *regle = (const char *)sqlite3_column_text(stmt_r, 0);

            char *markup_regle = g_strdup_printf(
                "<span size='small' foreground='#444444'><b>Rappel grammatical :</b> <i>%s</i></span>",
                regle ? regle : ""
            );
            gtk_label_set_markup(GTK_LABEL(vue->label_grammaire), markup_regle);
            g_free(markup_regle);
        }
        sqlite3_finalize(stmt_r);
    }
}


// Callback pour le bouton "Lecture suivante"
static void on_lecture_suivante_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    charger_lecture_aleatoire((VueVulgate *)user_data);
}

// Libération des ressources (fermeture DB + mémoire) à la fermeture de la fenêtre
static void on_fenetre_vulgate_destroy(gpointer data) {
    VueVulgate *vue = (VueVulgate *)data;
    if (vue) {
        if (vue->db) {
            sqlite3_close(vue->db);
        }
        g_free(vue);
    }
}

// Ouvre la fenêtre "Langues de feu"
void ouvrir_fenetre_langues_de_feu(GtkButton *btn, gpointer user_data) {
    GtkWindow *fenetre_parente = user_data ? GTK_WINDOW(user_data) : NULL;
    if (!fenetre_parente && btn) {
        GtkRoot *root = gtk_widget_get_root(GTK_WIDGET(btn));
        if (GTK_IS_WINDOW(root)) fenetre_parente = GTK_WINDOW(root);
    }

    sqlite3 *db = NULL;
    if (sqlite3_open("tradi.db", &db) != SQLITE_OK) {
        g_printerr("Erreur d'ouverture de tradi.db : %s\n", sqlite3_errmsg(db));
        if (db) sqlite3_close(db);
        return;
    }

    GtkWidget *fenetre = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(fenetre), "Langues de feu — Néo-Vulgate");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 640, 440);
    if (fenetre_parente) {
        gtk_window_set_transient_for(GTK_WINDOW(fenetre), fenetre_parente);
    }

    VueVulgate *vue = g_new0(VueVulgate, 1);
    vue->db = db;

    g_object_set_data_full(G_OBJECT(fenetre), "vue_vulgate", vue, on_fenetre_vulgate_destroy);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_set_margin_start(vbox, 24);
    gtk_widget_set_margin_end(vbox, 24);
    gtk_widget_set_margin_top(vbox, 20);
    gtk_widget_set_margin_bottom(vbox, 20);
    gtk_window_set_child(GTK_WINDOW(fenetre), vbox);

    vue->label_ref = gtk_label_new(NULL);
    gtk_widget_set_halign(vue->label_ref, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(vbox), vue->label_ref);

    vue->label_texte = gtk_label_new(NULL);
    gtk_label_set_wrap(GTK_LABEL(vue->label_texte), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(vue->label_texte), PANGO_WRAP_WORD);
    gtk_label_set_max_width_chars(GTK_LABEL(vue->label_texte), 58);
    gtk_label_set_justify(GTK_LABEL(vue->label_texte), GTK_JUSTIFY_FILL);
    gtk_widget_set_vexpand(vue->label_texte, TRUE);
    gtk_widget_set_valign(vue->label_texte, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(vbox), vue->label_texte);

    GtkWidget *sep = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_append(GTK_BOX(vbox), sep);

    vue->label_grammaire = gtk_label_new(NULL);
    gtk_label_set_wrap(GTK_LABEL(vue->label_grammaire), TRUE);
    gtk_widget_set_halign(vue->label_grammaire, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(vbox), vue->label_grammaire);

    GtkWidget *btn_suivant = gtk_button_new_with_label("📖 Lecture suivante");
    gtk_widget_set_halign(btn_suivant, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(btn_suivant, 8);
    g_signal_connect(btn_suivant, "clicked", G_CALLBACK(on_lecture_suivante_clicked), vue);
    gtk_box_append(GTK_BOX(vbox), btn_suivant);

    charger_lecture_aleatoire(vue);
    gtk_window_present(GTK_WINDOW(fenetre));
}

/* Langues disponibles */
typedef enum
{
    LANG_FRANCAIS,
    LANG_ENGLISH,
    LANG_ESPANOL,
    LANG_DEUTSCH
} Langue;

/* Traductions des neuf boutons */
static const char *traductions[4][9] =
{
    /* Francais */
    {
        "Petit-Office",
        "Révélations",
        "Prières",
        "Grégorien",
        "Infos du Pape",
        "Langues de feu",
        "Mystères de foi",
        "Médiathèque",
        "Au secours"
    },
    /* English */
    {
        "Little-Office",
        "Revelations",
        "Prayers",
        "Gregorian Chant",
        "Papal News",
        "Tongues of Fire",
        "Mysteries of Faith",
        "Media Library",
        "Help"
    },
    /* Espanol */
    {
        "Pequeña oficina",
        "Revelaciones",
        "Oraciones",
        "Canto Gregoriano",
        "Noticias del Papa",
        "Lenguas de fuego",
        "Misterios de fe",
        "Mediateca",
        "Ayuda"
    },
    /* Deutsch */
    {
        "Kleinere Messe",
        "Offenbarungen",
        "Gebete",
        "Gregorianischer Gesang",
        "Nachrichten vom Papst",
        "Feuerzungen",
        "Geheimnisse des Glaubens",
        "Mediathek",
        "Hilfe"
    }
};

/* Traductions des menus */
typedef struct
{
    const char *fichier;
    const char *nouveau;
    const char *ouvrir;
    const char *quitter;

    const char *edition;
    const char *copier;
    const char *coller;

    const char *langage;

    const char *aide;
    const char *apropos;
} TraductionMenus;

static const TraductionMenus menus_traduits[4] =
{
    /* Francais */
    {
        "Fichier",
        "Nouveau fichier RTF",
        "Ouvrir un fichier RTF",
        "Quitter",
        "Édition",
        "Copier",
        "Coller",
        "Langage",
        "Info",
        "À propos"
    },
    /* English */
    {
        "File",
        "New RTF File",
        "Open RTF File",
        "Quit",
        "Edit",
        "Copy",
        "Paste",
        "Language",
        "Info",
        "About"
    },
    /* Espanol */
    {
        "Archivo",
        "Nuevo archivo RTF",
        "Abrir archivo RTF",
        "Salir",
        "Edición",
        "Copiar",
        "Pegar",
        "Idioma",
        "Info",
        "Acerca de"
    },
    /* Deutsch */
    {
        "Datei",
        "Neue RTF-Datei",
        "RTF-Datei öffnen",
        "Beenden",
        "Bearbeiten",
        "Kopieren",
        "Einfügen",
        "Sprache",
        "Info",
        "Über"
    }
};




/* Creation des menus selon la langue */
static GMenu *creer_menus(Langue langue)
{
    const TraductionMenus *t = &menus_traduits[langue];
    GMenu *principal = g_menu_new();

    /* Menu Fichier */
    GMenu *fichier = g_menu_new();
    g_menu_append(fichier, t->nouveau, "win.nouveau");
    g_menu_append(fichier, t->ouvrir, "win.ouvrir");
    g_menu_append(fichier, t->quitter, "win.quitter");
    g_menu_append_submenu(principal, t->fichier, G_MENU_MODEL(fichier));

    /* Menu Edition */
    GMenu *edition = g_menu_new();
    g_menu_append(edition, t->copier, "win.copier");
    g_menu_append(edition, t->coller, "win.coller");
    g_menu_append_submenu(principal, t->edition, G_MENU_MODEL(edition));

    /* Menu Langage */
    GMenu *langage = g_menu_new();
    g_menu_append(langage, "Français", "win.francais");
    g_menu_append(langage, "English", "win.english");
    g_menu_append(langage, "Español", "win.espanol");
    g_menu_append(langage, "Deutsch", "win.deutsch");
    g_menu_append_submenu(principal, t->langage, G_MENU_MODEL(langage));

    /* Menu Aide */
    GMenu *aide = g_menu_new();
    g_menu_append(aide, t->apropos, "win.apropos");
    g_menu_append_submenu(principal, t->aide, G_MENU_MODEL(aide));

    g_object_unref(fichier);
    g_object_unref(edition);
    g_object_unref(langage);
    g_object_unref(aide);

    return principal;
}

/* Action Quitter */
static void action_quitter(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
    (void)action; (void)parameter;
    GtkWindow *window = GTK_WINDOW(user_data);
    gtk_window_close(window);
}

/* Appliquer un style au texte selectionne */
static void appliquer_style(GtkButton *button, gpointer user_data)
{
    GtkTextView *textview = GTK_TEXT_VIEW(user_data);
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(textview);
    GtkTextIter debut, fin;

    if (!gtk_text_buffer_get_selection_bounds(buffer, &debut, &fin))
    {
        g_print("Selectionnez d'abord du texte.\n");
        return;
    }

    const char *style = g_object_get_data(G_OBJECT(button), "style");
    if (style == NULL) return;

    gtk_text_buffer_apply_tag_by_name(buffer, style, &debut, &fin);
    gtk_widget_grab_focus(GTK_WIDGET(textview));
}

/* Creer un bouton de mise en forme */
static GtkWidget *creer_bouton_style(const char *titre, const char *style, GtkWidget *textview)
{
    GtkWidget *button = gtk_button_new_with_label(titre);
    g_object_set_data_full(G_OBJECT(button), "style", g_strdup(style), g_free);
    g_signal_connect(button, "clicked", G_CALLBACK(appliquer_style), textview);
    return button;
}

/* Creer les styles du document */
static void creer_styles(GtkTextBuffer *buffer)
{
    gtk_text_buffer_create_tag(buffer, "gras", "weight", PANGO_WEIGHT_BOLD, NULL);
    gtk_text_buffer_create_tag(buffer, "italique", "style", PANGO_STYLE_ITALIC, NULL);
    gtk_text_buffer_create_tag(buffer, "souligne", "underline", PANGO_UNDERLINE_SINGLE, NULL);
    gtk_text_buffer_create_tag(buffer, "align_gauche", "justification", GTK_JUSTIFY_LEFT, NULL);
    gtk_text_buffer_create_tag(buffer, "align_centre", "justification", GTK_JUSTIFY_CENTER, NULL);
    gtk_text_buffer_create_tag(buffer, "align_droite", "justification", GTK_JUSTIFY_RIGHT, NULL);
}

/* Aligner un ou plusieurs paragraphes */
static void appliquer_alignement(GtkButton *button, gpointer user_data)
{
    GtkTextView *textview = GTK_TEXT_VIEW(user_data);
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(textview);
    GtkTextIter debut, fin;

    const char *style = g_object_get_data(G_OBJECT(button), "alignement");
    if (style == NULL) return;

    if (!gtk_text_buffer_get_selection_bounds(buffer, &debut, &fin))
    {
        GtkTextMark *curseur = gtk_text_buffer_get_insert(buffer);
        gtk_text_buffer_get_iter_at_mark(buffer, &debut, curseur);
        fin = debut;
    }

    int derniere_ligne = gtk_text_iter_get_line(&fin);
    if (gtk_text_iter_get_line_offset(&fin) == 0 && gtk_text_iter_compare(&debut, &fin) < 0)
    {
        derniere_ligne--;
    }

    gtk_text_iter_set_line_offset(&debut, 0);
    gtk_text_buffer_get_iter_at_line(buffer, &fin, derniere_ligne);

    if (!gtk_text_iter_forward_line(&fin))
        gtk_text_buffer_get_end_iter(buffer, &fin);

    const char *styles[] = { "align_gauche", "align_centre", "align_droite" };
    for (int i = 0; i < 3; i++)
        gtk_text_buffer_remove_tag_by_name(buffer, styles[i], &debut, &fin);

    gtk_text_buffer_apply_tag_by_name(buffer, style, &debut, &fin);
    gtk_widget_grab_focus(GTK_WIDGET(textview));
}

static GtkWidget *creer_bouton_alignement(const char *titre, const char *style, GtkWidget *textview)
{
    GtkWidget *button = gtk_button_new_with_label(titre);
    g_object_set_data_full(G_OBJECT(button), "alignement", g_strdup(style), g_free);
    g_signal_connect(button, "clicked", G_CALLBACK(appliquer_alignement), textview);
    return button;
}

/* Fonction appelee apres le choix du fichier */
static void sauvegarde_terminee(GObject *source, GAsyncResult *result, gpointer user_data)
{
    GtkTextView *textview = GTK_TEXT_VIEW(user_data);
    GtkFileDialog *dialog = GTK_FILE_DIALOG(source);
    GError *error = NULL;

    GFile *file = gtk_file_dialog_save_finish(dialog, result, &error);
    if (file == NULL)
    {
        if (error != NULL)
        {
            if (!g_error_matches(error, GTK_DIALOG_ERROR, GTK_DIALOG_ERROR_DISMISSED))
                g_printerr("Erreur : %s\n", error->message);
            g_error_free(error);
        }
        return;
    }

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(textview);
    if (enregistrer_rtf(buffer, file, &error))
    {
        g_print("Document RTF enregistré avec succès.\n");
    }
    else
    {
        g_printerr("Erreur d'enregistrement : %s\n", error != NULL ? error->message : "Erreur inconnue");
        g_clear_error(&error);
    }

    g_object_unref(file);
}

static GtkTextTag *obtenir_tag_taille(GtkTextBuffer *buffer, int pt)
{
    char nom[32];
    snprintf(nom, sizeof(nom), "taille_%d", pt);

    GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buffer);
    GtkTextTag *tag = gtk_text_tag_table_lookup(table, nom);

    if (tag == NULL)
    {
        tag = gtk_text_buffer_create_tag(buffer, nom, "size-points", (double)pt, NULL);
    }
    return tag;
}

static void modifier_taille_selection(GtkTextView *textview, int delta)
{
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(textview);
    GtkTextIter debut, fin;

    if (!gtk_text_buffer_get_selection_bounds(buffer, &debut, &fin))
        return;

    int taille_courante = 12;
    GSList *tags = gtk_text_iter_get_tags(&debut);
    for (GSList *l = tags; l != NULL; l = l->next)
    {
        GtkTextTag *t = GTK_TEXT_TAG(l->data);
        gchar *nom = NULL;
        g_object_get(t, "name", &nom, NULL);
        if (nom && strncmp(nom, "taille_", 7) == 0)
        {
            taille_courante = atoi(nom + 7);
            g_free(nom);
            break;
        }
        g_free(nom);
    }
    g_slist_free(tags);

    int nouvelle_taille = taille_courante + delta;
    if (nouvelle_taille < 8) nouvelle_taille = 8;
    if (nouvelle_taille > 72) nouvelle_taille = 72;

    GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buffer);
    for (int pt = 8; pt <= 72; pt += 2)
    {
        char nom[32];
        snprintf(nom, sizeof(nom), "taille_%d", pt);
        GtkTextTag *t = gtk_text_tag_table_lookup(table, nom);
        if (t)
            gtk_text_buffer_remove_tag(buffer, t, &debut, &fin);
    }

    GtkTextTag *nouveau_tag = obtenir_tag_taille(buffer, nouvelle_taille);
    gtk_text_buffer_apply_tag(buffer, nouveau_tag, &debut, &fin);
}

static void on_agrandir_clicked(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    modifier_taille_selection(GTK_TEXT_VIEW(user_data), +2);
}

static void on_diminuer_clicked(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    modifier_taille_selection(GTK_TEXT_VIEW(user_data), -2);
}





/* Action Enregistrer RTF */
static void sauvegarder_document(GtkButton *button, gpointer user_data)
{
    (void)button;
    GtkWidget *textview = GTK_WIDGET(user_data);
    GtkWidget *window = gtk_widget_get_ancestor(textview, GTK_TYPE_WINDOW);

    GtkFileDialog *dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog, "Enregistrer le document RTF");
    gtk_file_dialog_set_initial_name(dialog, "document.rtf");

    GtkFileFilter *filtre = gtk_file_filter_new();
    gtk_file_filter_set_name(filtre, "Documents RTF (*.rtf)");
    gtk_file_filter_add_pattern(filtre, "*.rtf");

    GListStore *filtres = g_list_store_new(GTK_TYPE_FILE_FILTER);
    g_list_store_append(filtres, filtre);
    gtk_file_dialog_set_filters(dialog, G_LIST_MODEL(filtres));
    gtk_file_dialog_set_default_filter(dialog, filtre);

    gtk_file_dialog_save(dialog, window ? GTK_WINDOW(window) : NULL, NULL, sauvegarde_terminee, textview);

    g_object_unref(filtre);
    g_object_unref(filtres);
    g_object_unref(dialog);
}

/* Creation de la fenetre d'edition */
static GtkWidget *creer_editeur(GtkApplication *app)
{
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Nouveau document RTF * EXPÉRIMENTAL! *");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_widget_set_margin_top(toolbar, 8);
    gtk_widget_set_margin_bottom(toolbar, 8);
    gtk_widget_set_margin_start(toolbar, 8);
    gtk_widget_set_margin_end(toolbar, 8);

    GtkWidget *textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(textview), TRUE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(textview), TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(textview), GTK_WRAP_WORD);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(textview), 25);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(textview), 25);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(textview), 20);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(textview), 20);

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));
    creer_styles(buffer);

    gtk_box_append(GTK_BOX(toolbar), creer_bouton_style("Gras", "gras", textview));
    gtk_box_append(GTK_BOX(toolbar), creer_bouton_style("Italique", "italique", textview));
    gtk_box_append(GTK_BOX(toolbar), creer_bouton_style("Souligné", "souligne", textview));

    GtkWidget *btn_agrandir = gtk_button_new_with_label("A+");
    GtkWidget *btn_diminuer = gtk_button_new_with_label("A-");
    g_signal_connect(btn_agrandir, "clicked", G_CALLBACK(on_agrandir_clicked), textview);
    g_signal_connect(btn_diminuer, "clicked", G_CALLBACK(on_diminuer_clicked), textview);
    gtk_box_append(GTK_BOX(toolbar), btn_agrandir);
    gtk_box_append(GTK_BOX(toolbar), btn_diminuer);

    GtkWidget *btn_save = gtk_button_new_with_label("Enregistrer RTF");
    g_signal_connect(btn_save, "clicked", G_CALLBACK(sauvegarder_document), textview);
    gtk_box_append(GTK_BOX(toolbar), btn_save);

    gtk_box_append(GTK_BOX(toolbar), creer_bouton_alignement("Gauche", "align_gauche", textview));
    gtk_box_append(GTK_BOX(toolbar), creer_bouton_alignement("Centrer", "align_centre", textview));
    gtk_box_append(GTK_BOX(toolbar), creer_bouton_alignement("Droite", "align_droite", textview));

    gtk_box_append(GTK_BOX(box), toolbar);

    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), textview);
    gtk_box_append(GTK_BOX(box), scroll);

    gtk_window_set_child(GTK_WINDOW(window), box);
    gtk_window_present(GTK_WINDOW(window));
    gtk_widget_grab_focus(textview);

    return textview;
}

/* Charge un fichier RTF dans un editeur */
static void charger_document_rtf(GtkApplication *app, GFile *file)
{
    char *contenu = NULL;
    gsize longueur = 0;
    GError *error = NULL;

    if (!g_file_load_contents(file, NULL, &contenu, &longueur, NULL, &error))
    {
        g_printerr("Erreur de lecture : %s\n", error != NULL ? error->message : "Erreur inconnue");
        g_clear_error(&error);
        return;
    }

    GtkWidget *textview = creer_editeur(app);
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));

    if (!rtf_importer(contenu, buffer))
    {
        g_printerr("Impossible d'interpreter ce document RTF.\n");
        g_free(contenu);
        return;
    }

    char *nom = g_file_get_basename(file);
    GtkRoot *root = gtk_widget_get_root(textview);

    if (GTK_IS_WINDOW(root))
    {
        char *titre = g_strdup_printf("Tradi - %s", nom);
        gtk_window_set_title(GTK_WINDOW(root), titre);
        g_free(titre);
    }

    g_print("Document ouvert : %s\n", nom);
    g_free(nom);
    g_free(contenu);
}

static void fichier_rtf_selectionne(GObject *source, GAsyncResult *result, gpointer user_data)
{
    GtkWindow *window = GTK_WINDOW(user_data);
    GtkFileDialog *dialog = GTK_FILE_DIALOG(source);
    GError *error = NULL;

    GFile *file = gtk_file_dialog_open_finish(dialog, result, &error);
    if (file == NULL)
    {
        if (error != NULL)
        {
            if (!g_error_matches(error, GTK_DIALOG_ERROR, GTK_DIALOG_ERROR_DISMISSED))
                g_printerr("Erreur : %s\n", error->message);
            g_error_free(error);
        }
        g_object_unref(window);
        return;
    }

    GtkApplication *app = gtk_window_get_application(window);
    charger_document_rtf(app, file);

    g_object_unref(file);
    g_object_unref(window);
}

static void action_nouveau(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
    (void)action; (void)parameter;
    GtkWindow *window = GTK_WINDOW(user_data);
    GtkApplication *app = gtk_window_get_application(window);
    creer_editeur(app);
}

static void action_ouvrir(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
    (void)action; (void)parameter;
    GtkWindow *window = GTK_WINDOW(user_data);

    GtkFileDialog *dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog, "Ouvrir un fichier RTF");

    GtkFileFilter *filtre = gtk_file_filter_new();
    gtk_file_filter_set_name(filtre, "Documents RTF (*.rtf)");
    gtk_file_filter_add_pattern(filtre, "*.rtf");

    GListStore *filtres = g_list_store_new(GTK_TYPE_FILE_FILTER);
    g_list_store_append(filtres, filtre);
    gtk_file_dialog_set_filters(dialog, G_LIST_MODEL(filtres));
    gtk_file_dialog_set_default_filter(dialog, filtre);

    gtk_file_dialog_open(dialog, window, NULL, fichier_rtf_selectionne, g_object_ref(window));

    g_object_unref(filtre);
    g_object_unref(filtres);
    g_object_unref(dialog);
}

static void action_apropos(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
    (void)action; (void)parameter;
    GtkWindow *window = GTK_WINDOW(user_data);
    GtkWidget *dialog = gtk_about_dialog_new();

    gtk_about_dialog_set_program_name(GTK_ABOUT_DIALOG(dialog), "Tradi");
    gtk_about_dialog_set_version(GTK_ABOUT_DIALOG(dialog), "1.24");
    gtk_about_dialog_set_comments(GTK_ABOUT_DIALOG(dialog),
        "Application développée en C avec GTK4.\nCodé avec Intelligence Artificielle.");
    gtk_about_dialog_set_authors(GTK_ABOUT_DIALOG(dialog), (const char *[]) { "François Tardif", NULL });
    gtk_about_dialog_set_website(GTK_ABOUT_DIALOG(dialog), "mailto:francoistardif43@gmail.com");
    gtk_about_dialog_set_website_label(GTK_ABOUT_DIALOG(dialog), "francoistardif43@gmail.com");

    gtk_window_set_transient_for(GTK_WINDOW(dialog), window);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_window_present(GTK_WINDOW(dialog));
}

static void action_langage(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
    (void)parameter;
    GtkWidget *window = GTK_WIDGET(user_data);

    GtkWidget *label = g_object_get_data(G_OBJECT(window), "label_accueil");
    GtkWidget **boutons = g_object_get_data(G_OBJECT(window), "boutons_principaux");

    if (label == NULL || boutons == NULL) return;

    const char *nom_langue = g_action_get_name(G_ACTION(action));
    Langue langue = LANG_FRANCAIS;

    if (g_strcmp0(nom_langue, "english") == 0) langue = LANG_ENGLISH;
    else if (g_strcmp0(nom_langue, "espanol") == 0) langue = LANG_ESPANOL;
    else if (g_strcmp0(nom_langue, "deutsch") == 0) langue = LANG_DEUTSCH;

    for (int i = 0; i < 9; i++)
        gtk_button_set_label(GTK_BUTTON(boutons[i]), traductions[langue][i]);

    GtkWidget *menubar = g_object_get_data(G_OBJECT(window), "barre_menus");
    if (menubar != NULL)
    {
        GMenu *nouveaux_menus = creer_menus(langue);
        gtk_popover_menu_bar_set_menu_model(GTK_POPOVER_MENU_BAR(menubar), G_MENU_MODEL(nouveaux_menus));
        g_object_unref(nouveaux_menus);
    }

    switch (langue)
    {
        case LANG_FRANCAIS:
            gtk_label_set_text(GTK_LABEL(label), "Bienvenue dans Tradi, une application GTK4");
            break;
        case LANG_ENGLISH:
            gtk_label_set_text(GTK_LABEL(label), "Welcome to Tradi, a GTK4 application");
            break;
        case LANG_ESPANOL:
            gtk_label_set_text(GTK_LABEL(label), "Bienvenido a Tradi, una aplicación GTK4");
            break;
        case LANG_DEUTSCH:
            gtk_label_set_text(GTK_LABEL(label), "Willkommen bei Tradi, einer GTK4-Anwendung");
            break;
    }
}

//*******************************************************************
//                     Petit-Office
//*******************************************************************

#include <gtk/gtk.h>

#define NB_BOUTONS 8

typedef struct {
    GtkWidget *box_principale;
    GtkWidget *textview;
    GtkWidget *label_statut;
    GtkWidget *boutons_vol[NB_BOUTONS];
} VuePetitOffice;

/* Déclarations préalables */
static void on_bouton_office_clicked(GtkButton *btn, gpointer user_data);
static void charger_fichier_dans_textview(GtkTextView *tv, const char *chemin_fichier);

/* --- Fonction 1 : Lecture et affichage du fichier --- */
static void charger_fichier_dans_textview(GtkTextView *tv, const char *chemin_fichier)
{
    char *contenu = NULL;
    GError *erreur = NULL;

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(tv);

    /* 1. Lit le fichier sur le disque */
    if (!g_file_get_contents(chemin_fichier, &contenu, NULL, &erreur)) {
        char err_msg[256];
        g_snprintf(err_msg, sizeof(err_msg), "Impossible de charger le fichier : %s\n(%s)",
                   chemin_fichier, erreur ? erreur->message : "Erreur inconnue");
        gtk_text_buffer_set_text(buffer, err_msg, -1);
        g_clear_error(&erreur);
        return;
    }

    /* 2. Vide l'ancien contenu */
    gtk_text_buffer_set_text(buffer, "", 0);

    /* 3. Vérifie si le balisage est valide */
    GtkTextIter iter;
    gtk_text_buffer_get_start_iter(buffer, &iter);

    GError *markup_err = NULL;
    char *texte_brut = NULL;
    PangoAttrList *attributs = NULL;

    /* Si le balisage Pango/HTML simple est valide, on l'affiche avec le style */
    if (pango_parse_markup(contenu, -1, 0, &attributs, &texte_brut, NULL, &markup_err)) {
        gtk_text_buffer_insert_markup(buffer, &iter, contenu, -1);
        if (attributs) pango_attr_list_unref(attributs);
        g_free(texte_brut);
    } else {
        /* Sinon (balises <html>, <p>, <div>, etc.), on affiche le contenu en texte brut */
        gtk_text_buffer_set_text(buffer, contenu, -1);
        g_clear_error(&markup_err);
    }

    g_free(contenu);
}

/* --- Fonction 2 : Clic sur l'une des 8 Heures --- */
static void on_bouton_office_clicked(GtkButton *btn, gpointer user_data)
{
    VuePetitOffice *vv = (VuePetitOffice *)user_data;
    int idx = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "index_office"));

    /* Noms des fichiers pour chaque Heure (à adapter selon vos fichiers) */
    const char *fichiers[NB_BOUTONS] = {
        "matines.html", "laudes.html", "prime.html", "tierce.html",
        "sexte.html",   "none.html",   "vepres.html", "complies.html"
    };

    charger_fichier_dans_textview(GTK_TEXT_VIEW(vv->textview), fichiers[idx]);

    char message[128];
    g_snprintf(message, sizeof(message), "Heure sélectionnée : %s", gtk_button_get_label(btn));
    gtk_label_set_text(GTK_LABEL(vv->label_statut), message);
}

/* --- Fonction 3 : Création de la vue interne --- */
GtkWidget *creer_vue_petit_office(void)
{
    VuePetitOffice *vv = g_new0(VuePetitOffice, 1);

    vv->box_principale = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(vv->box_principale, 12);
    gtk_widget_set_margin_end(vv->box_principale, 12);
    gtk_widget_set_margin_top(vv->box_principale, 12);
    gtk_widget_set_margin_bottom(vv->box_principale, 12);

    /* Attache la structure à la boîte pour la libérer automatiquement à la fermeture */
    g_object_set_data_full(G_OBJECT(vv->box_principale), "vue_data", vv, g_free);

    /* Titre */
    GtkWidget *label_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_titre),
        "<span font='18' weight='bold' foreground='#7A1C1C'>Petit-Office de la Bienheureuse Vierge Marie</span>");
    gtk_box_append(GTK_BOX(vv->box_principale), label_titre);

    /* Boutons des Heures */
    GtkWidget *box_boutons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_halign(box_boutons, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(vv->box_principale), box_boutons);

    const char *titres_heures[NB_BOUTONS] = {
        "Matines", "Laudes", "Prime", "Tierce",
        "Sexte", "None", "Vêpres", "Complies"
    };

    for (int k = 0; k < NB_BOUTONS; k++) {
        vv->boutons_vol[k] = gtk_button_new_with_label(titres_heures[k]);
        g_object_set_data(G_OBJECT(vv->boutons_vol[k]), "index_office", GINT_TO_POINTER(k));
        g_signal_connect(vv->boutons_vol[k], "clicked", G_CALLBACK(on_bouton_office_clicked), vv);
        gtk_box_append(GTK_BOX(box_boutons), vv->boutons_vol[k]);
    }

    /* Zone de lecture scrollable */
    GtkWidget *scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled, TRUE);
    gtk_widget_set_hexpand(scrolled, TRUE);

    vv->textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(vv->textview), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(vv->textview), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(vv->textview), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(vv->textview), 30);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(vv->textview), 30);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(vv->textview), 20);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(vv->textview), 20);

    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), vv->textview);
    gtk_box_append(GTK_BOX(vv->box_principale), scrolled);

    /* Statut */
    vv->label_statut = gtk_label_new("Bienvenue au Petit-Office.");
    gtk_widget_set_halign(vv->label_statut, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(vv->box_principale), vv->label_statut);

    return vv->box_principale;
}

/* --- Fonction 4 : Ouverture de la fenêtre principale du Petit-Office --- */
void ouvrir_fenetre_petit_office(GtkWidget *parent)
{
    GtkWindow *win = parent && GTK_IS_WINDOW(parent) ? GTK_WINDOW(parent) : NULL;

    /* Récupère le chemin absolu du fichier dans le dossier courant */
    char *cwd = g_get_current_dir();
    char *chemin = g_build_filename(cwd, "petit_office.html", NULL);
    char *uri = g_filename_to_uri(chemin, NULL, NULL);

    if (uri) {
        /* Ouvre la page web dans le navigateur par défaut */
        gtk_show_uri(win, uri, GDK_CURRENT_TIME);
        g_free(uri);
    }

    g_free(chemin);
    g_free(cwd);
}



/* Fermer la fenêtre plein écran */
static void on_fermer_revelations(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    GtkWindow *fenetre = GTK_WINDOW(user_data);
    gtk_window_close(fenetre);
}

/* ========================================================================= */
/*                   JEU D'APPRENTISSAGE : LES PAPES                        */
/* ========================================================================= */

typedef struct {
    int id_chronologique;
    const char *nom;
    const char *annees;
    const char *resume;
    const char *icone;
} Pape;

static const Pape DONNEES_PAPES[] = {
    {1, "Saint Pie X", "1835 - 1914", "Restauration liturgique, communion fréquente et lutte antimoderniste.", "avatar-default"},
    {2, "Benoît XV", "1854 - 1922", "Pape de la paix pendant la Première Guerre mondiale et promulgateur du Code de 1917.", "avatar-default"},
    {3, "Pie XI", "1857 - 1939", "Accords du Latran créant la Cité du Vatican et encycliques contre le totalitarisme.", "avatar-default"},
    {4, "Vénérable Pie XII", "1876 - 1958", "Définition du dogme de l'Assomption et réformes liturgiques de la Semaine Sainte.", "avatar-default"},
    {5, "Saint Jean XXIII", "1881 - 1963", "Convocation du Concile Vatican II et encyclique Pacem in Terris.", "avatar-default"}
};

#define NB_PAPES 5

static GtkWidget *papes_list_box = NULL;
static GtkWidget *papes_label_resultat = NULL;

static GdkContentProvider *on_papes_drag_prepare(GtkDragSource *source, double x, double y, gpointer user_data)
{
    (void)source; (void)x; (void)y;
    GtkWidget *row = GTK_WIDGET(user_data);
    return gdk_content_provider_new_typed(GTK_TYPE_WIDGET, row);
}

static gboolean on_papes_drop(GtkDropTarget *target, const GValue *value, double x, double y, gpointer user_data)
{
    (void)target; (void)x; (void)y;
    if (!G_VALUE_HOLDS(value, GTK_TYPE_WIDGET)) return FALSE;

    GtkWidget *source_row = g_value_get_object(value);
    GtkWidget *target_row = GTK_WIDGET(user_data);

    if (source_row == target_row) return FALSE;

    int tgt_index = gtk_list_box_row_get_index(GTK_LIST_BOX_ROW(target_row));

    g_object_ref(source_row);
    gtk_list_box_remove(GTK_LIST_BOX(papes_list_box), source_row);
    gtk_list_box_insert(GTK_LIST_BOX(papes_list_box), source_row, tgt_index);
    g_object_unref(source_row);

    if (papes_label_resultat)
        gtk_label_set_text(GTK_LABEL(papes_label_resultat), "Déplacez les tuiles pour trouver l'ordre exact.");

    return TRUE;
}

static GtkWidget *creer_tuile_pape(const Pape *pape)
{
    GtkWidget *row = gtk_list_box_row_new();
    gtk_widget_set_margin_top(row, 4);
    gtk_widget_set_margin_bottom(row, 4);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_start(box, 8);
    gtk_widget_set_margin_end(box, 8);
    gtk_widget_set_margin_top(box, 8);
    gtk_widget_set_margin_bottom(box, 8);

    GtkWidget *handle = gtk_image_new_from_icon_name("open-menu-symbolic");
    gtk_box_append(GTK_BOX(box), handle);

    GtkWidget *image = gtk_image_new_from_icon_name(pape->icone);
    gtk_image_set_pixel_size(GTK_IMAGE(image), 48);
    gtk_box_append(GTK_BOX(box), image);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_hexpand(vbox, TRUE);

    char titre_buf[128];
    g_snprintf(titre_buf, sizeof(titre_buf), "<b>%s</b> <span foreground='#777'>(%s)</span>", pape->nom, pape->annees);
    GtkWidget *label_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_titre), titre_buf);
    gtk_label_set_xalign(GTK_LABEL(label_titre), 0.0);
    gtk_box_append(GTK_BOX(vbox), label_titre);

    GtkWidget *label_resume = gtk_label_new(pape->resume);
    gtk_label_set_xalign(GTK_LABEL(label_resume), 0.0);
    gtk_label_set_wrap(GTK_LABEL(label_resume), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(label_resume), PANGO_WRAP_WORD_CHAR);
    gtk_box_append(GTK_BOX(vbox), label_resume);

    gtk_box_append(GTK_BOX(box), vbox);
    gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), box);

    g_object_set_data(G_OBJECT(row), "id_chrono", GINT_TO_POINTER(pape->id_chronologique));

    GtkDragSource *drag_source = gtk_drag_source_new();
    gtk_drag_source_set_actions(drag_source, GDK_ACTION_MOVE);
    g_signal_connect(drag_source, "prepare", G_CALLBACK(on_papes_drag_prepare), row);
    gtk_widget_add_controller(row, GTK_EVENT_CONTROLLER(drag_source));

    GtkDropTarget *drop_target = gtk_drop_target_new(GTK_TYPE_WIDGET, GDK_ACTION_MOVE);
    g_signal_connect(drop_target, "drop", G_CALLBACK(on_papes_drop), row);
    gtk_widget_add_controller(row, GTK_EVENT_CONTROLLER(drop_target));

    return row;
}

static void on_verifier_clique(GtkButton *btn, gpointer user_data)
{
    (void)btn; (void)user_data;
    int attendu = 1;
    gboolean gagne = TRUE;

    GtkWidget *child = gtk_widget_get_first_child(papes_list_box);
    while (child != NULL)
    {
        if (GTK_IS_LIST_BOX_ROW(child))
        {
            int id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(child), "id_chrono"));
            if (id != attendu)
            {
                gagne = FALSE;
                break;
            }
            attendu++;
        }
        child = gtk_widget_get_next_sibling(child);
    }

    if (gagne)
    {
        gtk_label_set_markup(GTK_LABEL(papes_label_resultat),
            "<span foreground='darkgreen' weight='bold'>Bravo ! L'ordre chronologique est parfaitement respecté.</span>");
    }
    else
    {
        gtk_label_set_markup(GTK_LABEL(papes_label_resultat),
            "<span foreground='red' weight='bold'>Ce n'est pas encore le bon ordre. Réessayez !</span>");
    }
}

static void ouvrir_jeu_papes(GtkButton *btn_declencheur, gpointer user_data)
{
    (void)btn_declencheur;
    GtkWindow *parent = user_data ? GTK_WINDOW(user_data) : NULL;

    GtkWidget *fenetre = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(fenetre), "Chronologie des Papes");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 600, 500);
    if (parent) gtk_window_set_transient_for(GTK_WINDOW(fenetre), parent);

    GtkWidget *vbox_main = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_start(vbox_main, 16);
    gtk_widget_set_margin_end(vbox_main, 16);
    gtk_widget_set_margin_top(vbox_main, 16);
    gtk_widget_set_margin_bottom(vbox_main, 16);
    gtk_window_set_child(GTK_WINDOW(fenetre), vbox_main);

    GtkWidget *consigne = gtk_label_new("Glissez et déposez les tuiles avec la souris pour les remettre dans l'ordre chronologique (du plus ancien au plus récent) :");
    gtk_label_set_wrap(GTK_LABEL(consigne), TRUE);
    gtk_box_append(GTK_BOX(vbox_main), consigne);

    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_box_append(GTK_BOX(vbox_main), scroll);

    papes_list_box = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(papes_list_box), GTK_SELECTION_NONE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), papes_list_box);

    int ordre[NB_PAPES];
    for (int i = 0; i < NB_PAPES; i++) ordre[i] = i;
    srand((unsigned int)time(NULL));
    for (int i = NB_PAPES - 1; i > 0; i--)
    {
        int j = rand() % (i + 1);
        int tmp = ordre[i];
        ordre[i] = ordre[j];
        ordre[j] = tmp;
    }

    for (int i = 0; i < NB_PAPES; i++)
    {
        GtkWidget *tuile = creer_tuile_pape(&DONNEES_PAPES[ordre[i]]);
        gtk_list_box_append(GTK_LIST_BOX(papes_list_box), tuile);
    }

    GtkWidget *barre_action = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_append(GTK_BOX(vbox_main), barre_action);

    GtkWidget *btn_verifier = gtk_button_new_with_label("Vérifier l'ordre");
    gtk_widget_add_css_class(btn_verifier, "suggested-action");
    g_signal_connect(btn_verifier, "clicked", G_CALLBACK(on_verifier_clique), NULL);
    gtk_box_append(GTK_BOX(barre_action), btn_verifier);

    papes_label_resultat = gtk_label_new("Déplacez les tuiles pour trouver l'ordre exact.");
    gtk_box_append(GTK_BOX(barre_action), papes_label_resultat);

    gtk_window_present(GTK_WINDOW(fenetre));
}



/* ========================================================================= */
/*                      MODULE : RÉVÉLATIONS (MARIA VALTORTA)               */
/* ========================================================================= */


typedef struct {
    GtkWidget *box_principale;
    GtkWidget *textview;
    GtkWidget *label_statut;
    GtkWidget *boutons_vol[10];
} VueValtorta;

/* Applique des couleurs et styles aux titres et paragraphes */
static void colorer_texte_valtorta(GtkTextBuffer *buffer)
{
    GtkTextIter start, end;
    gtk_text_buffer_get_start_iter(buffer, &start);

    int ligne_idx = 0;
    while (!gtk_text_iter_is_end(&start))
    {
        end = start;
        gtk_text_iter_forward_to_line_end(&end);

        char *ligne = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
        if (ligne && strlen(ligne) > 0)
        {
            // Détection heuristique d'un titre (court, commence par Chapitre, Tome, Vision, etc.)
            gboolean est_titre = (g_str_has_prefix(ligne, "Chapitre") ||
                                  g_str_has_prefix(ligne, "CHAPITRE") ||
                                  g_str_has_prefix(ligne, "Tome") ||
                                  g_str_has_prefix(ligne, "Volume") ||
                                  (strlen(ligne) < 60 && g_str_has_suffix(ligne, ":")));

            if (est_titre)
            {
                gtk_text_buffer_apply_tag_by_name(buffer, "valtorta_titre", &start, &end);
            }
            else
            {
                const char *tag_para = (ligne_idx % 2 == 0) ? "valtorta_paragraphe_a" : "valtorta_paragraphe_b";
                gtk_text_buffer_apply_tag_by_name(buffer, tag_para, &start, &end);
            }
            ligne_idx++;
        }
        g_free(ligne);

        if (!gtk_text_iter_forward_line(&start))
            break;
    }
}

/* Prépare les tags graphiques pour le texte de Valtorta */
static void preparer_tags_valtorta(GtkTextBuffer *buf)
{
    if (!GTK_IS_TEXT_BUFFER(buf)) return;
    GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buf);
    if (!table) return;

    /* 1. Grand titre centré */
    if (!gtk_text_tag_table_lookup(table, "titre_principal"))
    {
        gtk_text_buffer_create_tag(buf, "titre_principal",
            "justification", GTK_JUSTIFY_CENTER,
            "weight", PANGO_WEIGHT_BOLD,
            "size-points", 20.0,
            "foreground", "#7A1C1C", /* Rouge bordeaux */
            "pixels-above-lines", 20,
            "pixels-below-lines", 8,
            NULL);
    }

    /* 2. Sous-titre du volume centré */
    if (!gtk_text_tag_table_lookup(table, "titre_volume"))
    {
        gtk_text_buffer_create_tag(buf, "titre_volume",
            "justification", GTK_JUSTIFY_CENTER,
            "weight", PANGO_WEIGHT_BOLD,
            "size-points", 15.0,
            "foreground", "#2C3E50", /* Bleu nuit */
            "pixels-below-lines", 25,
            NULL);
    }

    /* 3. Titres de chapitres internes */
    if (!gtk_text_tag_table_lookup(table, "valtorta_titre"))
    {
        gtk_text_buffer_create_tag(buf, "valtorta_titre",
            "weight", PANGO_WEIGHT_BOLD,
            "scale", 1.3,
            "foreground", "#8B0000",
            "pixels-above-lines", 14,
            "pixels-below-lines", 8,
            NULL);
    }

    /* 4. Paragraphes alternés */
    if (!gtk_text_tag_table_lookup(table, "valtorta_paragraphe_a"))
    {
        gtk_text_buffer_create_tag(buf, "valtorta_paragraphe_a",
            "foreground", "#1A1A1A",
            "pixels-below-lines", 6,
            NULL);
    }

    if (!gtk_text_tag_table_lookup(table, "valtorta_paragraphe_b"))
    {
        gtk_text_buffer_create_tag(buf, "valtorta_paragraphe_b",
            "foreground", "#2C3E50",
            "pixels-below-lines", 6,
            NULL);
    }
}




/* Configure tous les styles graphiques dans le buffer (couleurs, polices, centrage) */
static void preparer_styles_valtorta(GtkTextBuffer *buf)
{
    GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buf);

    // Titre principal centré, gras, grand
    if (!gtk_text_tag_table_lookup(table, "titre_principal")) {
        gtk_text_buffer_create_tag(buf, "titre_principal",
            "justification", GTK_JUSTIFY_CENTER,
            "weight", PANGO_WEIGHT_BOLD,
            "size-points", 22.0,
            "foreground", "#7A1C1C", // Rouge bordeaux cardinal
            "pixels-above-lines", 20,
            "pixels-below-lines", 10,
            NULL);
    }

    // Sous-titre centré (nom du volume)
    if (!gtk_text_tag_table_lookup(table, "titre_volume")) {
        gtk_text_buffer_create_tag(buf, "titre_volume",
            "justification", GTK_JUSTIFY_CENTER,
            "weight", PANGO_WEIGHT_BOLD,
            "size-points", 16.0,
            "foreground", "#2C3E50", // Bleu nuit soutenu
            "pixels-below-lines", 25,
            NULL);
    }

    // Titres de chapitres ou préfaces
    if (!gtk_text_tag_table_lookup(table, "titre_chapitre")) {
        gtk_text_buffer_create_tag(buf, "titre_chapitre",
            "weight", PANGO_WEIGHT_BOLD,
            "size-points", 14.0,
            "foreground", "#8B0000", // Bordeaux
            "pixels-above-lines", 16,
            "pixels-below-lines", 6,
            NULL);
    }

    // Paragraphe standard de lecture (élégant et reposant)
    if (!gtk_text_tag_table_lookup(table, "paragraphe_normal")) {
        gtk_text_buffer_create_tag(buf, "paragraphe_normal",
            "justification", GTK_JUSTIFY_FILL,
            "size-points", 12.5,
            "foreground", "#1A1A1A", // Presque noir pour confort visuel
            "pixels-below-lines", 8,
            NULL);
    }

    // Paroles ou paroles du Christ / dictées
    if (!gtk_text_tag_table_lookup(table, "parole_christ")) {
        gtk_text_buffer_create_tag(buf, "parole_christ",
            "justification", GTK_JUSTIFY_FILL,
            "size-points", 12.5,
            "weight", PANGO_WEIGHT_SEMIBOLD,
            "foreground", "#1A5276", // Bleu spirituel
            "left-margin", 20,
            "right-margin", 20,
            "pixels-below-lines", 8,
            NULL);
    }
}




/* Insère et met en page le fichier texte brut de Maria Valtorta*/
static void formater_et_inserer_texte(GtkTextBuffer *buf, int num_vol, const char *texte_brut)
{
    gtk_text_buffer_set_text(buf, "", -1);

    GtkTextIter iter;
    gtk_text_buffer_get_end_iter(buf, &iter);

    /* 1. Grand titre centré Maria Valtorta */
    gtk_text_buffer_insert_with_tags_by_name(buf, &iter,
        "L'ÉVANGILE TEL QU'IL M'A ÉTÉ RÉVÉLÉ\n", -1,
        "titre_principal", NULL);

    /* 2. Sous-titre du Volume */
    char entete_vol[128];
    snprintf(entete_vol, sizeof(entete_vol), "Maria Valtorta — Volume %d\n\n", num_vol);
    gtk_text_buffer_insert_with_tags_by_name(buf, &iter,
        entete_vol, -1,
        "titre_volume", NULL);

    /* 3. Découpage du fichier texte ligne par ligne pour appliquer les couleurs */
    char **lignes = g_strsplit(texte_brut, "\n", -1);
    for (int i = 0; lignes[i] != NULL; i++)
    {
        char *l = g_strstrip(lignes[i]);
        if (strlen(l) == 0)
        {
            gtk_text_buffer_insert(buf, &iter, "\n", 1);
            continue;
        }

        // Détection des titres de chapitres, préfaces, visions
        if (g_str_has_prefix(l, "Volume") ||
            g_str_has_prefix(l, "Préface") ||
            g_str_has_prefix(l, "Pr\xc3\xa9""face") ||
            g_str_has_prefix(l, "Chapitre") ||
            g_ascii_strncasecmp(l, "VISION", 6) == 0)
        {
            gtk_text_buffer_insert_with_tags_by_name(buf, &iter, l, -1, "titre_chapitre", NULL);
            gtk_text_buffer_insert(buf, &iter, "\n", 1);
        }
        // Paroles de Jésus / Dictées spécifiques (souvent entre guillemets ou débutant par Jésus dit :)
        else if (g_str_has_prefix(l, "Jésus dit") || g_str_has_prefix(l, "«") || g_str_has_prefix(l, "\""))
        {
            gtk_text_buffer_insert_with_tags_by_name(buf, &iter, l, -1, "parole_christ", NULL);
            gtk_text_buffer_insert(buf, &iter, "\n", 1);
        }
        else
        {
            gtk_text_buffer_insert_with_tags_by_name(buf, &iter, l, -1, "paragraphe_normal", NULL);
            gtk_text_buffer_insert(buf, &iter, "\n", 1);
        }
    }
    g_strfreev(lignes);
}


/* Clic sur un des 10 boutons de volume */
static void on_volume_txt_clicked(GtkButton *btn, gpointer user_data)
{
    VueValtorta *vv = (VueValtorta *)user_data;
    int num_vol = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "volume_num"));

    char nom_fichier[64];
    snprintf(nom_fichier, sizeof(nom_fichier), "Volume_%d.txt", num_vol);

    GFile *file = g_file_new_for_path(nom_fichier);
    char *contenu = NULL;
    gsize longueur = 0;
    GError *error = NULL;

    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(vv->textview));
    preparer_styles_valtorta(buf);

    if (g_file_load_contents(file, NULL, &contenu, &longueur, NULL, &error))
    {
        // Validation / conversion propre en UTF-8 si nécessaire
        char *utf8_valide = NULL;
        if (!g_utf8_validate(contenu, longueur, NULL)) {
            utf8_valide = g_locale_to_utf8(contenu, longueur, NULL, NULL, NULL);
        }

        formater_et_inserer_texte(buf, num_vol, utf8_valide ? utf8_valide : contenu);

        if (utf8_valide) g_free(utf8_valide);
        g_free(contenu);

        char msg[128];
        snprintf(msg, sizeof(msg), "Volume %d chargé avec succès (%s)", num_vol, nom_fichier);
        gtk_label_set_text(GTK_LABEL(vv->label_statut), msg);
    }
    else
    {
        char msg[256];
        snprintf(msg, sizeof(msg), "Impossible d'ouvrir '%s'. Assurez-vous qu'il est présent dans le dossier.", nom_fichier);
        gtk_label_set_text(GTK_LABEL(vv->label_statut), msg);
        gtk_text_buffer_set_text(buf, msg, -1);
        g_clear_error(&error);
    }

    g_object_unref(file);

    // Remettre le défilement tout en haut
    GtkTextIter debut;
    gtk_text_buffer_get_start_iter(buf, &debut);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(vv->textview), &debut, 0.0, FALSE, 0.0, 0.0);
}





/* Callback de clic sur l'un des 10 volumes */
/* Callback de clic sur l'un des 10 volumes (format TXT) */
static void on_volume_clicked(GtkButton *btn, gpointer user_data)
{
    VueValtorta *vv = (VueValtorta *)user_data;
    int numero_vol = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "volume_num"));

    char nom_fichier[64];
    snprintf(nom_fichier, sizeof(nom_fichier), "Volume_%d.txt", numero_vol);

    GFile *file = g_file_new_for_path(nom_fichier);
    char *contenu = NULL;
    gsize longueur = 0;
    GError *error = NULL;

    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(vv->textview));
    gtk_text_buffer_set_text(buf, "", -1);

    if (g_file_load_contents(file, NULL, &contenu, &longueur, NULL, &error))
    {
        // 1. Sécurité encodage : s'assurer que le texte est en UTF-8 pour GTK4
        char *texte_utf8 = NULL;
        if (g_utf8_validate(contenu, longueur, NULL))
        {
            texte_utf8 = g_strdup(contenu);
        }
        else
        {
            // Si le .txt a été enregistré en ANSI / Windows-1252
            texte_utf8 = g_convert(contenu, longueur, "UTF-8", "WINDOWS-1252", NULL, NULL, NULL);
            if (!texte_utf8)
            {
                texte_utf8 = g_locale_to_utf8(contenu, longueur, NULL, NULL, NULL);
            }
        }
        g_free(contenu);

        // 2. Préparer les styles (tags)
        preparer_tags_valtorta(buf);

        // 3. Insérer le titre centré et le texte
        if (texte_utf8)
        {
            GtkTextIter iter;
            gtk_text_buffer_get_end_iter(buf, &iter);

            // Grand titre centré
            gtk_text_buffer_insert_with_tags_by_name(buf, &iter,
                "L'ÉVANGILE TEL QU'IL M'A ÉTÉ RÉVÉLÉ\n", -1,
                "titre_principal", NULL);

            // Sous-titre Volume
            char sous_titre[128];
            snprintf(sous_titre, sizeof(sous_titre), "Maria Valtorta — Volume %d\n\n", numero_vol);
            gtk_text_buffer_insert_with_tags_by_name(buf, &iter,
                sous_titre, -1,
                "titre_volume", NULL);

            // Corps du texte
            gtk_text_buffer_insert(buf, &iter, texte_utf8, -1);
            g_free(texte_utf8);

            // 4. Appliquer les couleurs sur les paragraphes
            colorer_texte_valtorta(buf);

            char msg[128];
            snprintf(msg, sizeof(msg), "Chargé : %s", nom_fichier);
            gtk_label_set_text(GTK_LABEL(vv->label_statut), msg);
        }
    }
    else
    {
        char msg[256];
        snprintf(msg, sizeof(msg), "Fichier introuvable : %s (vérifiez le dossier)", nom_fichier);
        gtk_label_set_text(GTK_LABEL(vv->label_statut), msg);
        gtk_text_buffer_set_text(buf, msg, -1);
        g_clear_error(&error);
    }

    g_object_unref(file);

    // Revenir tout en haut du texte
    GtkTextIter debut;
    gtk_text_buffer_get_start_iter(buf, &debut);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(vv->textview), &debut, 0.0, FALSE, 0.0, 0.0);
}

static gboolean charger_premier_volume_idle(gpointer user_data)
{
    GtkWidget *bouton = GTK_WIDGET(user_data);
    g_signal_emit_by_name(bouton, "clicked");
    return G_SOURCE_REMOVE; /* Indique à GLib de ne l'exécuter qu'une seule fois */
}



/* Création de l'interface plein écran */
GtkWidget *creer_vue_valtorta(void)
{
    VueValtorta *vv = g_new0(VueValtorta, 1);

    vv->box_principale = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(vv->box_principale, 12);
    gtk_widget_set_margin_end(vv->box_principale, 12);
    gtk_widget_set_margin_top(vv->box_principale, 12);
    gtk_widget_set_margin_bottom(vv->box_principale, 12);

    /* 1. Titre général au-dessus des boutons */
    GtkWidget *label_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_titre),
        "<span font='18' weight='bold' foreground='#7A1C1C'>Maria Valtorta</span> — "
        "<span font='14' style='italic'>L'Évangile tel qu'il m'a été révélé</span>");
    gtk_box_append(GTK_BOX(vv->box_principale), label_titre);

    /* 2. Barre horizontale des 10 boutons */
    GtkWidget *box_boutons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_halign(box_boutons, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_bottom(box_boutons, 6);

    for (int i = 1; i <= 10; i++)
    {
        char label_btn[16];
        snprintf(label_btn, sizeof(label_btn), "Vol. %d", i);

        vv->boutons_vol[i - 1] = gtk_button_new_with_label(label_btn);
        g_object_set_data(G_OBJECT(vv->boutons_vol[i - 1]), "volume_num", GINT_TO_POINTER(i));
        g_signal_connect(vv->boutons_vol[i - 1], "clicked", G_CALLBACK(on_volume_txt_clicked), vv);

        gtk_box_append(GTK_BOX(box_boutons), vv->boutons_vol[i - 1]);
    }
    gtk_box_append(GTK_BOX(vv->box_principale), box_boutons);

    /* 3. Zone de lecture plein écran (TextView avec marge généreuse pour le confort) */
    GtkWidget *scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled, TRUE);
    gtk_widget_set_hexpand(scrolled, TRUE);

    vv->textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(vv->textview), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(vv->textview), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(vv->textview), GTK_WRAP_WORD_CHAR);

    // Marges de lecture façon livre
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(vv->textview), 45);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(vv->textview), 45);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(vv->textview), 25);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(vv->textview), 35);

    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), vv->textview);
    gtk_box_append(GTK_BOX(vv->box_principale), scrolled);

    /* 4. Barre de statut */
    vv->label_statut = gtk_label_new("Sélectionnez un volume pour démarrer la lecture.");
    gtk_widget_set_halign(vv->label_statut, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(vv->box_principale), vv->label_statut);


    // Charger le Volume 1 par défaut au démarrage
g_idle_add(charger_premier_volume_idle, vv->boutons_vol[0]);


    return vv->box_principale;
}










/* Ouvre un document PDF via le visualiseur par défaut du système */
static void on_ouvrir_pdf_nahed(GtkButton *btn, gpointer user_data)
{
    (void)btn; /* Évite l'avertissement de paramètre non utilisé */
    GtkWindow *fenetre = GTK_WINDOW(user_data);

    const char *chemin_pdf = "a_tous_musulmans.pdf";
    GFile *fichier = g_file_new_for_path(chemin_pdf);

    if (g_file_query_exists(fichier, NULL)) {
        GtkFileLauncher *lanceur = gtk_file_launcher_new(fichier);
        gtk_file_launcher_launch(lanceur, fenetre, NULL, NULL, NULL);
        g_object_unref(lanceur);
    } else {
        /* Correction : le type est bien GtkAlertDialog * */
        GtkAlertDialog *alerte = gtk_alert_dialog_new("Document introuvable : %s\n"
                                                      "Vérifiez qu'il est bien placé à côté du programme.", chemin_pdf);
        gtk_alert_dialog_show(alerte, fenetre);
        g_object_unref(alerte);
    }

    g_object_unref(fichier);
}


/* Ouvre un document PDF via le visualiseur par défaut du système */
static void on_ouvrir_pdf_gloria_polo(GtkButton *btn, gpointer user_data)
{
    (void)btn; /* Évite l'avertissement de paramètre non utilisé */
    GtkWindow *fenetre = GTK_WINDOW(user_data);

    const char *chemin_pdf = "Gloria-Polo-Temoignage.pdf";
    GFile *fichier = g_file_new_for_path(chemin_pdf);

    if (g_file_query_exists(fichier, NULL)) {
        GtkFileLauncher *lanceur = gtk_file_launcher_new(fichier);
        gtk_file_launcher_launch(lanceur, fenetre, NULL, NULL, NULL);
        g_object_unref(lanceur);
    } else {
        /* Correction : le type est bien GtkAlertDialog * */
        GtkAlertDialog *alerte = gtk_alert_dialog_new("Document introuvable : %s\n"
                                                      "Vérifiez qu'il est bien placé à côté du programme.", chemin_pdf);
        gtk_alert_dialog_show(alerte, fenetre);
        g_object_unref(alerte);
    }

    g_object_unref(fichier);
}


/* Ouvre le fichier HTML correspondant au livre sélectionné */
static void on_ouvrir_imitation_html(GtkButton *btn, gpointer user_data)
{
    (void)user_data;
    const char *fichier_html = (const char *)g_object_get_data(G_OBJECT(btn), "fichier_html");
    if (!fichier_html) return;

    GFile *fichier = g_file_new_for_path(fichier_html);

    if (g_file_query_exists(fichier, NULL)) {
        GtkFileLauncher *lanceur = gtk_file_launcher_new(fichier);
        /* Ouvre avec le navigateur web par défaut du système */
        gtk_file_launcher_launch(lanceur, NULL, NULL, NULL, NULL);
        g_object_unref(lanceur);
    } else {
        GtkAlertDialog *alerte = gtk_alert_dialog_new("Document introuvable : %s\n"
                                                      "Vérifiez qu'il est placé dans le dossier du programme.", fichier_html);
        gtk_alert_dialog_show(alerte, NULL);
        g_object_unref(alerte);
    }

    g_object_unref(fichier);
}



/* Ouvre un document PDF via le visualiseur par défaut du système */
static void on_ouvrir_pdf_marie_julie_jahenny(GtkButton *btn, gpointer user_data)
{
    (void)btn; /* Évite l'avertissement de paramètre non utilisé */
    GtkWindow *fenetre = GTK_WINDOW(user_data);

    const char *chemin_pdf = "les-propheties-de-la-fraudais-textes-au-clavier-2022-03-08.pdf";
    GFile *fichier = g_file_new_for_path(chemin_pdf);

    if (g_file_query_exists(fichier, NULL)) {
        GtkFileLauncher *lanceur = gtk_file_launcher_new(fichier);
        gtk_file_launcher_launch(lanceur, fenetre, NULL, NULL, NULL);
        g_object_unref(lanceur);
    } else {
        /* Correction : le type est bien GtkAlertDialog * */
        GtkAlertDialog *alerte = gtk_alert_dialog_new("Document introuvable : %s\n"
                                                      "Vérifiez qu'il est bien placé à côté du programme.", chemin_pdf);
        gtk_alert_dialog_show(alerte, fenetre);
        g_object_unref(alerte);
    }

    g_object_unref(fichier);
}


/* Ouvre un document PDF via le visualiseur par défaut du système */
static void on_ouvrir_pdf_maria_simma(GtkButton *btn, gpointer user_data)
{
    (void)btn; /* Évite l'avertissement de paramètre non utilisé */
    GtkWindow *fenetre = GTK_WINDOW(user_data);

    const char *chemin_pdf = "maria-simma-les-dernieres-revelations.pdf";
    GFile *fichier = g_file_new_for_path(chemin_pdf);

    if (g_file_query_exists(fichier, NULL)) {
        GtkFileLauncher *lanceur = gtk_file_launcher_new(fichier);
        gtk_file_launcher_launch(lanceur, fenetre, NULL, NULL, NULL);
        g_object_unref(lanceur);
    } else {
        /* Correction : le type est bien GtkAlertDialog * */
        GtkAlertDialog *alerte = gtk_alert_dialog_new("Document introuvable : %s\n"
                                                      "Vérifiez qu'il est bien placé à côté du programme.", chemin_pdf);
        gtk_alert_dialog_show(alerte, fenetre);
        g_object_unref(alerte);
    }

    g_object_unref(fichier);
}



/* Ouvre la fenêtre plein écran Maria Valtorta */
static void ouvrir_revelations_valtorta(GtkWindow *parent)
{
    GtkWidget *fenetre = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(fenetre), "Révélations & Témoignages");
    if (parent) gtk_window_set_transient_for(GTK_WINDOW(fenetre), parent);

    // Mode plein écran
    gtk_window_fullscreen(GTK_WINDOW(fenetre));

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_start(vbox, 16);
    gtk_widget_set_margin_end(vbox, 16);
    gtk_widget_set_margin_top(vbox, 12);
    gtk_widget_set_margin_bottom(vbox, 12);
    gtk_window_set_child(GTK_WINDOW(fenetre), vbox);

    // =========================================================================
    // 1. BARRE DU HAUT : Titre général + Bouton Fermer
    // =========================================================================
    GtkWidget *barre_titre = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);

    GtkWidget *titre_general = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(titre_general),
        "<span size='x-large' weight='bold' foreground='#8B0000'>Révélations &amp; Témoignages</span>");
    gtk_widget_set_hexpand(titre_general, TRUE);
    gtk_widget_set_halign(titre_general, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(barre_titre), titre_general);

    GtkWidget *btn_quitter = gtk_button_new_with_label("✕ Fermer");
    gtk_widget_set_valign(btn_quitter, GTK_ALIGN_CENTER);
    g_signal_connect(btn_quitter, "clicked", G_CALLBACK(on_fermer_revelations), fenetre);
    gtk_box_append(GTK_BOX(barre_titre), btn_quitter);

    gtk_box_append(GTK_BOX(vbox), barre_titre);

    GtkWidget *sep_haut = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_append(GTK_BOX(vbox), sep_haut);

    // =========================================================================
    // 2. CORPS EN DEUX COLONNES (Gauche: Sommaire / Droite: Liseuse)
    // =========================================================================
    GtkWidget *hbox_corps = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_widget_set_vexpand(hbox_corps, TRUE);
    gtk_box_append(GTK_BOX(vbox), hbox_corps);

    // -------------------------------------------------------------------------
    // PANNEAU GAUCHE : Défilement vertical pour tous les documents
    // -------------------------------------------------------------------------
    GtkWidget *scroll_gauche = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll_gauche), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(scroll_gauche, 320, -1); // Largeur confortable pour le menu

    GtkWidget *panneau_gauche = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_end(panneau_gauche, 10);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll_gauche), panneau_gauche);
    gtk_box_append(GTK_BOX(hbox_corps), scroll_gauche);

    // --- Section : À tous musulmans ---
    GtkWidget *lbl_nahed = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_nahed), "<b>À tous musulmans</b>");
    gtk_widget_set_halign(lbl_nahed, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(panneau_gauche), lbl_nahed);

    GtkWidget *btn_pdf_nahed = gtk_button_new_with_label("📄 Ouvrir le document PDF");
    gtk_widget_set_halign(btn_pdf_nahed, GTK_ALIGN_FILL);
    g_signal_connect(btn_pdf_nahed, "clicked", G_CALLBACK(on_ouvrir_pdf_nahed), fenetre);
    gtk_box_append(GTK_BOX(panneau_gauche), btn_pdf_nahed);

    GtkWidget *sep_g1 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top(sep_g1, 6);
    gtk_widget_set_margin_bottom(sep_g1, 6);
    gtk_box_append(GTK_BOX(panneau_gauche), sep_g1);


        /* --- Section : L'Imitation de Jésus-Christ --- */
    GtkWidget *lbl_imitation = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_imitation), "<b>L'Imitation de Jésus-Christ</b>\n<span size='small' color='#666'>Les 4 Livres</span>");
    gtk_widget_set_halign(lbl_imitation, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(panneau_gauche), lbl_imitation);

    /* Grille de boutons 2x2 ou empilés pour les 4 livres */
    const char *titres_livres[4] = {
        "📖 Livre I — Avis utiles",
        "📖 Livre II — Vie intérieure",
        "📖 Livre III — Consolation",
        "📖 Livre IV — Sacrement"
    };
    const char *fichiers_livres[4] = {
        "Imitation1.html",
        "Imitation2.html",
        "Imitation3.html",
        "Imitation4.html"
    };

    for (int k = 0; k < 4; k++)
    {
        GtkWidget *btn_livre = gtk_button_new_with_label(titres_livres[k]);
        gtk_widget_set_halign(btn_livre, GTK_ALIGN_FILL);

        /* Stocke le nom du fichier HTML directement dans le bouton */
        g_object_set_data(G_OBJECT(btn_livre), "fichier_html", (gpointer)fichiers_livres[k]);
        g_signal_connect(btn_livre, "clicked", G_CALLBACK(on_ouvrir_imitation_html), NULL);

        gtk_box_append(GTK_BOX(panneau_gauche), btn_livre);
    }

    /* Séparateur avec la section suivante */
    GtkWidget *sep_imitation = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top(sep_imitation, 6);
    gtk_widget_set_margin_bottom(sep_imitation, 6);
    gtk_box_append(GTK_BOX(panneau_gauche), sep_imitation);


    // --- Section : Dr Gloria Polo ---
    GtkWidget *lbl_gloria = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_gloria), "<b>Témoignage Dr Gloria Polo</b>");
    gtk_widget_set_halign(lbl_gloria, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(panneau_gauche), lbl_gloria);

    GtkWidget *btn_pdf_gloria = gtk_button_new_with_label("📄 Ouvrir le témoignage PDF");
    gtk_widget_set_halign(btn_pdf_gloria, GTK_ALIGN_FILL);
    g_signal_connect(btn_pdf_gloria, "clicked", G_CALLBACK(on_ouvrir_pdf_gloria_polo), fenetre);
    gtk_box_append(GTK_BOX(panneau_gauche), btn_pdf_gloria);

    GtkWidget *sep_g2 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top(sep_g1, 6);
    gtk_widget_set_margin_bottom(sep_g1, 6);
    gtk_box_append(GTK_BOX(panneau_gauche), sep_g2);


     // --- Section : Maria Simma ---
    GtkWidget *lbl_simma = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_simma), "<b>Les dernières révélations de Maria Simma</b>");
    gtk_widget_set_halign(lbl_simma, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(panneau_gauche), lbl_simma);

    GtkWidget *btn_pdf_simma = gtk_button_new_with_label("📄 maria-simma-les-dernieres-revelations PDF");
    gtk_widget_set_halign(btn_pdf_simma, GTK_ALIGN_FILL);
    g_signal_connect(btn_pdf_simma, "clicked", G_CALLBACK(on_ouvrir_pdf_maria_simma), fenetre);
    gtk_box_append(GTK_BOX(panneau_gauche), btn_pdf_simma);

    sep_g2 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top(sep_g1, 6);
    gtk_widget_set_margin_bottom(sep_g1, 6);
    gtk_box_append(GTK_BOX(panneau_gauche), sep_g2);

    // --- Section : Marie-Julie Jahenny ---
    GtkWidget *lbl_jahenny = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_jahenny), "<b>Les prophéties de Marie-Julie Jahenny</b>");
    gtk_widget_set_halign(lbl_jahenny, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(panneau_gauche), lbl_jahenny);

    GtkWidget *btn_pdf_jahenny = gtk_button_new_with_label("📄 les-propheties-de-la-fraudais-textes-au-clavier-2022-03-08 PDF");
    gtk_widget_set_halign(btn_pdf_jahenny, GTK_ALIGN_FILL);
    g_signal_connect(btn_pdf_jahenny, "clicked", G_CALLBACK(on_ouvrir_pdf_marie_julie_jahenny), fenetre);
    gtk_box_append(GTK_BOX(panneau_gauche), btn_pdf_jahenny);

    sep_g2 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top(sep_g1, 6);
    gtk_widget_set_margin_bottom(sep_g1, 6);
    gtk_box_append(GTK_BOX(panneau_gauche), sep_g2);

    // --- Section : Maria Valtorta (10 tomes verticaux) ---
    GtkWidget *lbl_valtorta = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_valtorta), "<b>Maria Valtorta</b>\n<span size='small' color='#666'>Les 10 Volumes</span>");
    gtk_widget_set_halign(lbl_valtorta, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(panneau_gauche), lbl_valtorta);

    // Séparateur vertical visuel entre le panneau gauche et la liseuse
    GtkWidget *sep_vertical = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
    gtk_box_append(GTK_BOX(hbox_corps), sep_vertical);

    // -------------------------------------------------------------------------
    // PANNEAU DROIT : Liseuse Maria Valtorta (prend toute la hauteur restante)
    // -------------------------------------------------------------------------
    GtkWidget *vbox_droite = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_set_hexpand(vbox_droite, TRUE);
    gtk_widget_set_vexpand(vbox_droite, TRUE);
    gtk_box_append(GTK_BOX(hbox_corps), vbox_droite);

    VueValtorta *vv = g_new0(VueValtorta, 1);

    vv->textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(vv->textview), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(vv->textview), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(vv->textview), GTK_WRAP_WORD);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(vv->textview), 40);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(vv->textview), 40);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(vv->textview), 24);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(vv->textview), 24);

    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_string(css,
        "textview {"
        "   font-family: 'Georgia', 'Garamond', 'Linux Libertine', serif;"
        "   font-size: 13pt;"
        "   background-color: #FAF8F5;"
        "}");
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    GtkWidget *scroll_text = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll_text, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll_text), vv->textview);
    gtk_box_append(GTK_BOX(vbox_droite), scroll_text);

    GtkWidget *label_statut = gtk_label_new("Sélectionnez un volume dans le panneau de gauche pour commencer la lecture.");
    gtk_widget_set_halign(label_statut, GTK_ALIGN_START);
    gtk_widget_add_css_class(label_statut, "dim-label");
    vv->label_statut = label_statut;
    gtk_box_append(GTK_BOX(vbox_droite), label_statut);

    g_object_set_data_full(G_OBJECT(fenetre), "vue_valtorta", vv, g_free);

    // Ajout des boutons des 10 tomes dans le panneau gauche
    for (int i = 1; i <= 10; i++)
    {
        char label_vol[32];
        snprintf(label_vol, sizeof(label_vol), "📖 Tome %d", i);
        GtkWidget *btn_vol = gtk_button_new_with_label(label_vol);
        gtk_widget_set_halign(btn_vol, GTK_ALIGN_FILL);

        g_object_set_data(G_OBJECT(btn_vol), "volume_num", GINT_TO_POINTER(i));
        g_signal_connect(btn_vol, "clicked", G_CALLBACK(on_volume_clicked), vv);

        gtk_box_append(GTK_BOX(panneau_gauche), btn_vol);
    }

    // Affichage de la fenêtre
    gtk_window_present(GTK_WINDOW(fenetre));
}



//********************************************************************
//                    PRIÈRES
//********************************************************************


/* Ouvre la fenêtre "Prières" avec la prière unique du jour et fond de croix */
void ouvrir_fenetre_prieres(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    GtkWindow *parent = user_data ? GTK_WINDOW(user_data) : NULL;

    sqlite3 *db = NULL;
    if (sqlite3_open("tradi.db", &db) != SQLITE_OK) {
        g_printerr("Erreur d'ouverture tradi.db pour les prières : %s\n", sqlite3_errmsg(db));
        if (db) sqlite3_close(db);
        return;
    }

    GtkWidget *fenetre = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(fenetre), "Prières — Tradi");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 700, 560);
    if (parent) gtk_window_set_transient_for(GTK_WINDOW(fenetre), parent);

    // --- Arrière-plan avec motifs de croix latines (SVG vectoriel CSS) ---
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        "window.fenetre-prieres {"
        "   background-color: #F8F4EB;" /* Fond parchemin clair */
        "   background-image: url(\"data:image/svg+xml;utf8,"
        "       <svg xmlns='http://www.w3.org/2000/svg' width='56' height='56' viewBox='0 0 56 56'>"
        "           <path d='M27 8 h2 v40 h-2 z M17 18 h22 v2 h-22 z' fill='%237A1C1C' fill-opacity='0.08'/>"
        "       </svg>\");"
        "}"
        ".carte-priere {"
        "   background-color: rgba(255, 255, 255, 0.88);"
        "   border: 1px solid #E2D7C3;"
        "   border-radius: 12px;"
        "   padding: 18px;"
        "}", -1);
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    gtk_widget_add_css_class(fenetre, "fenetre-prieres");

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start(vbox, 28);
    gtk_widget_set_margin_end(vbox, 28);
    gtk_widget_set_margin_top(vbox, 22);
    gtk_widget_set_margin_bottom(vbox, 22);
    gtk_window_set_child(GTK_WINDOW(fenetre), vbox);

    // En-tête : Date du jour
    GDateTime *maintenant = g_date_time_new_now_local();
    char *str_date = g_date_time_format(maintenant, "Prière du jour — %A %e %B %Y");
    GtkWidget *label_date = gtk_label_new(str_date);
    gtk_widget_add_css_class(label_date, "dim-label");
    gtk_box_append(GTK_BOX(vbox), label_date);
    g_free(str_date);

    // Titre de la prière
    GtkWidget *label_titre = gtk_label_new(NULL);
    gtk_box_append(GTK_BOX(vbox), label_titre);

    // Zone de texte scrollable (carte élégante semi-transparente)
    GtkWidget *scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled, TRUE);
    gtk_widget_add_css_class(scrolled, "carte-priere");

    GtkWidget *tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tv), GTK_WRAP_WORD);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(tv), 16);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(tv), 16);

    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), tv);
    gtk_box_append(GTK_BOX(vbox), scrolled);

    // --- Calcul de la graine du jour pour le tirage unique quotidien ---
    int annee = g_date_time_get_year(maintenant);
    int jour_annee = g_date_time_get_day_of_year(maintenant);
    int graine_du_jour = annee * 1000 + jour_annee; // Change uniquement à minuit
    g_date_time_unref(maintenant);

    // Sélection déterministe de la prière du jour
    char sql[300];
    snprintf(sql, sizeof(sql),
        "SELECT categorie, titre, texte FROM prieres "
        "ORDER BY ((id * 2654435761 + %d) %% 1000000007) LIMIT 1;",
        graine_du_jour);

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const char *cat   = (const char *)sqlite3_column_text(stmt, 0);
            const char *titre = (const char *)sqlite3_column_text(stmt, 1);
            const char *texte = (const char *)sqlite3_column_text(stmt, 2);

            // Titre en rouge bordeaux liturgique
            char *markup_titre = g_strdup_printf(
                "<span size='x-large' weight='bold' foreground='#7A1C1C'>%s</span>\n"
                "<span size='small' style='italic' foreground='#555555'>%s</span>",
                titre ? titre : "", cat ? cat : ""
            );
            gtk_label_set_markup(GTK_LABEL(label_titre), markup_titre);
            g_free(markup_titre);

            // Texte de la prière
            GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));
            gtk_text_buffer_set_text(buf, texte ? texte : "", -1);
        }
        sqlite3_finalize(stmt);
    }
    sqlite3_close(db);

    gtk_window_present(GTK_WINDOW(fenetre));
}


//******************************************************************
//                    Lecteur Gtk4
//******************************************************************

#include <gtk/gtk.h>

typedef struct {
    GtkMediaStream *stream;
    GtkWidget      *btn_play;
    GtkWidget      *label_status;
} LecteurGregorien;

/* Callback Play / Pause */
static void on_toggle_play(GtkButton *btn, gpointer user_data)
{
    LecteurGregorien *lecteur = (LecteurGregorien *)user_data;
    if (!lecteur || !lecteur->stream) return;

    if (gtk_media_stream_get_playing(lecteur->stream)) {
        gtk_media_stream_pause(lecteur->stream);
        gtk_button_set_icon_name(btn, "media-playback-start-symbolic");
        gtk_label_set_text(GTK_LABEL(lecteur->label_status), "En pause");
    } else {
        gtk_media_stream_play(lecteur->stream);
        gtk_button_set_icon_name(btn, "media-playback-pause-symbolic");
        gtk_label_set_text(GTK_LABEL(lecteur->label_status), "Connexion au flux...");
    }
}

/* Met à jour le bouton et le label quand le son démarre ou s'arrête */
static void on_notify_playing(GObject *object, GParamSpec *pspec, gpointer user_data)
{
    (void)pspec;
    GtkMediaStream *stream = GTK_MEDIA_STREAM(object);
    LecteurGregorien *lecteur = (LecteurGregorien *)user_data;

    if (gtk_media_stream_get_playing(stream)) {
        gtk_button_set_icon_name(GTK_BUTTON(lecteur->btn_play), "media-playback-pause-symbolic");
        gtk_label_set_markup(GTK_LABEL(lecteur->label_status),
            "<span foreground='#2E7D32' weight='bold'>● En direct</span>");
    } else {
        gtk_button_set_icon_name(GTK_BUTTON(lecteur->btn_play), "media-playback-start-symbolic");
    }
}

/* Affiche les erreurs éventuelles de GStreamer */
static void on_notify_error(GObject *object, GParamSpec *pspec, gpointer user_data)
{
    (void)pspec;
    GtkMediaStream *stream = GTK_MEDIA_STREAM(object);
    LecteurGregorien *lecteur = (LecteurGregorien *)user_data;

    const GError *err = gtk_media_stream_get_error(stream);
    if (err) {
        g_printerr("Erreur audio GStreamer : %s\n", err->message);
        char *msg = g_strdup_printf("<span foreground='#C62828'>Erreur : %s</span>", err->message);
        gtk_label_set_markup(GTK_LABEL(lecteur->label_status), msg);
        g_free(msg);
    }
}

/* Nettoyage à la fermeture de la fenêtre */
static void liberer_lecteur(gpointer data)
{
    LecteurGregorien *lecteur = (LecteurGregorien *)data;
    if (lecteur) {
        if (lecteur->stream) {
            gtk_media_stream_pause(lecteur->stream);
            g_object_unref(lecteur->stream);
        }
        g_free(lecteur);
    }
}

/* Fenêtre Lecteur de grégorien */
void ouvrir_fenetre_gregorien(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    GtkWindow *fenetre_parente = user_data ? GTK_WINDOW(user_data) : NULL;

    GtkWidget *fenetre = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(fenetre), "Lecteur de grégorien — Tradi");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 480, 320);
    gtk_window_set_resizable(GTK_WINDOW(fenetre), FALSE);
    if (fenetre_parente) {
        gtk_window_set_transient_for(GTK_WINDOW(fenetre), fenetre_parente);
    }

    // CSS
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        "window.fenetre-audio { background-color: #F8F5EE; }"
        ".carte-audio {"
        "   background-color: #FFFFFF;"
        "   border: 1px solid #E2D7C3;"
        "   border-radius: 12px;"
        "   padding: 24px;"
        "}"
        "button.btn-lecteur {"
        "   min-width: 58px;"
        "   min-height: 58px;"
        "   border-radius: 29px;"
        "   background-color: #7A1C1C;"
        "   color: #FFFFFF;"
        "}"
        "button.btn-lecteur:hover { background-color: #922424; }", -1);
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    gtk_widget_add_css_class(fenetre, "fenetre-audio");

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 18);
    gtk_widget_set_margin_start(vbox, 24);
    gtk_widget_set_margin_end(vbox, 24);
    gtk_widget_set_margin_top(vbox, 24);
    gtk_widget_set_margin_bottom(vbox, 24);
    gtk_window_set_child(GTK_WINDOW(fenetre), vbox);

    // Titre
    GtkWidget *label_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_titre),
        "<span size='x-large' weight='bold' foreground='#7A1C1C'>Lecteur de grégorien</span>");
    gtk_box_append(GTK_BOX(vbox), label_titre);

    // Carte
    GtkWidget *carte = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_add_css_class(carte, "carte-audio");
    gtk_box_append(GTK_BOX(vbox), carte);

    GtkWidget *label_station = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_station),
        "<span size='medium' weight='bold'>Radio Espérance — Chant Grégorien</span>\n"
        "<span size='small' foreground='#666666'>Offices et choeurs traditionnels en continu</span>");
    gtk_label_set_justify(GTK_LABEL(label_station), GTK_JUSTIFY_CENTER);
    gtk_box_append(GTK_BOX(carte), label_station);

    // Bouton Play
    GtkWidget *btn_play = gtk_button_new_from_icon_name("media-playback-start-symbolic");
    gtk_widget_add_css_class(btn_play, "btn-lecteur");
    gtk_widget_set_halign(btn_play, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(carte), btn_play);

    // Label de statut
    GtkWidget *label_status = gtk_label_new("Connexion au flux...");
    gtk_widget_add_css_class(label_status, "dim-label");
    gtk_widget_set_halign(label_status, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(carte), label_status);

    // Flux direct Radio Espérance Grégorien (MP3 128 kbps vérifié en ligne)
    const char *url_flux = "http://esperance.streamakaci.com/gregorien.mp3";
    GFile *media_file = g_file_new_for_uri(url_flux);
    GtkMediaStream *stream = gtk_media_file_new_for_file(media_file);
    g_object_unref(media_file);

    LecteurGregorien *lecteur = g_new0(LecteurGregorien, 1);
    lecteur->stream       = stream;
    lecteur->btn_play     = btn_play;
    lecteur->label_status = label_status;

    // Écouteurs d'événements
    g_signal_connect(stream, "notify::playing", G_CALLBACK(on_notify_playing), lecteur);
    g_signal_connect(stream, "notify::error", G_CALLBACK(on_notify_error), lecteur);
    g_signal_connect(btn_play, "clicked", G_CALLBACK(on_toggle_play), lecteur);

    // Démarrer la lecture
    gtk_media_stream_play(stream);

    // Nettoyage automatique
    g_object_set_data_full(G_OBJECT(fenetre), "lecteur-data", lecteur, liberer_lecteur);

    gtk_window_present(GTK_WINDOW(fenetre));
}



//********************************************************************
//                          Mystères de Foi
//********************************************************************


/* Structure pour définir chaque mystère */
typedef struct {
    const char *nom;
    const char *categorie;
    const char *url;
} MystereLien;

/* Ouvre la fenêtre "Mystères de foi" */
void ouvrir_fenetre_mysteres(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    GtkWindow *fenetre_parente = user_data ? GTK_WINDOW(user_data) : NULL;

    // 1. Fenêtre de taille moyenne
    GtkWidget *fenetre = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(fenetre), "Mystères de foi — Tradi");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 680, 500);
    if (fenetre_parente) {
        gtk_window_set_transient_for(GTK_WINDOW(fenetre), fenetre_parente);
    }

    // 2. Style visuel parchemin et or
        GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        "window.fenetre-mysteres { background-color: #F8F5EE; }"
        ".cadre-mysteres {"
        "   background-color: #FFFFFF;"
        "   border: 1px solid #E2D7C3;"
        "   border-radius: 12px;"
        "   padding: 16px;"
        "}"
        "linkbutton.btn-mystere {"
        "   background-color: #FDFBF7;"
        "   border: 1px solid #D8CCB8;"
        "   border-radius: 10px;"
        "   padding: 14px 18px;"
        "   min-height: 70px;"
        "}"
        "linkbutton.btn-mystere:hover {"
        "   background-color: #F3ECE1;"
        "   border-color: #C4A459;"
        "}"
        ".mystere-titre {"
        "   font-weight: bold;"
        "   font-size: 15px;"
        "   color: #7A1C1C;"
        "}"
        ".mystere-categorie {"
        "   font-size: 12px;"
        "   color: #6B6255;"
        "   font-style: italic;"
        "}", -1);

    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    gtk_widget_add_css_class(fenetre, "fenetre-mysteres");

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_margin_start(vbox, 24);
    gtk_widget_set_margin_end(vbox, 24);
    gtk_widget_set_margin_top(vbox, 20);
    gtk_widget_set_margin_bottom(vbox, 20);
    gtk_window_set_child(GTK_WINDOW(fenetre), vbox);

    // 3. En-tête de la fenêtre
    GtkWidget *vbox_titre = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_halign(vbox_titre, GTK_ALIGN_CENTER);

    GtkWidget *label_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_titre),
        "<span size='xx-large' weight='bold' foreground='#7A1C1C'>Mystères de foi</span>");
    gtk_box_append(GTK_BOX(vbox_titre), label_titre);

    GtkWidget *label_sous_titre = gtk_label_new(
        "Cliquez sur un mystère pour ouvrir la documentation dans votre navigateur");
    gtk_widget_add_css_class(label_sous_titre, "dim-label");
    gtk_box_append(GTK_BOX(vbox_titre), label_sous_titre);

    gtk_box_append(GTK_BOX(vbox), vbox_titre);

    // 4. Cadre scrollable avec grille de liens
    GtkWidget *scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled, TRUE);
    gtk_widget_add_css_class(scrolled, "cadre-mysteres");

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), grid);

        // 5. Liste corrigée avec &amp; pour Pango Markup
    const MystereLien liste_mysteres[] = {
        {"Notre-Dame de Fatima",        "Apparition mariale",             "https://fr.wikipedia.org/wiki/Apparitions_mariales_de_Fatima"},
        {"Notre-Dame de Guadalupe",     "Apparition &amp; Tilma",         "https://fr.wikipedia.org/wiki/Notre-Dame_de_Guadalupe"},
        {"Garabandal",                  "Apparition mariale",             "https://fr.wikipedia.org/wiki/Apparitions_mariales_de_Garabandal"},
        {"Notre-Dame d'Akita",          "Larmes &amp; Messages",          "https://fr.wikipedia.org/wiki/Notre-Dame_d%27Akita"},
        {"Medjugorje",                  "Apparition mariale",             "https://fr.wikipedia.org/wiki/Apparitions_mariales_de_Medjugorje"},
        {"Escalier de Santa Fe",        "Miracle de saint Joseph",        "https://fr.wikipedia.org/wiki/Escalier_de_Loretto"},
        {"Thérèse Neumann",             "Mystique &amp; Stigmates",       "https://fr.wikipedia.org/wiki/Th%C3%A9r%C3%A8se_Neumann"},
        {"Suaire de Turin",             "Sainte Relique",                 "https://fr.wikipedia.org/wiki/Suaire_de_Turin"},
        {"Lanciano",                    "Miracle eucharistique",          "https://fr.wikipedia.org/wiki/Miracle_eucharistique_de_Lanciano"},
        {"Saint Padre Pio",             "Stigmatisé &amp; Thaumaturge",   "https://fr.wikipedia.org/wiki/Padre_Pio_de_Pietrelcina"}
    };


    int nb_mysteres = sizeof(liste_mysteres) / sizeof(liste_mysteres[0]);

    // Disposition sur 2 colonnes
        // Disposition sur 2 colonnes avec boîtes verticales pour un espacement parfait
    for (int i = 0; i < nb_mysteres; i++) {
        // 1. Bouton de lien sans libellé textuel initial
        GtkWidget *link_btn = gtk_link_button_new(liste_mysteres[i].url);
        gtk_widget_add_css_class(link_btn, "btn-mystere");

        // 2. Boîte verticale interne avec espacement clair (6 px) entre les deux lignes
        GtkWidget *box_contenu = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        gtk_widget_set_halign(box_contenu, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(box_contenu, GTK_ALIGN_CENTER);

        // 3. Label du titre (nom du mystère)
        GtkWidget *label_nom = gtk_label_new(liste_mysteres[i].nom);
        gtk_label_set_wrap(GTK_LABEL(label_nom), TRUE);
        gtk_label_set_justify(GTK_LABEL(label_nom), GTK_JUSTIFY_CENTER);
        gtk_widget_add_css_class(label_nom, "mystere-titre");
        gtk_box_append(GTK_BOX(box_contenu), label_nom);

        // 4. Label de la catégorie / sous-titre
        GtkWidget *label_cat = gtk_label_new(liste_mysteres[i].categorie);
        gtk_label_set_wrap(GTK_LABEL(label_cat), TRUE);
        gtk_label_set_justify(GTK_LABEL(label_cat), GTK_JUSTIFY_CENTER);
        gtk_widget_add_css_class(label_cat, "mystere-categorie");
        gtk_box_append(GTK_BOX(box_contenu), label_cat);

        // Placer la boîte dans le bouton
        gtk_button_set_child(GTK_BUTTON(link_btn), box_contenu);

        // Positionnement dans la grille
        int col = i % 2;
        int row = i / 2;
        gtk_grid_attach(GTK_GRID(grid), link_btn, col, row, 1, 1);
    }


    gtk_box_append(GTK_BOX(vbox), scrolled);

    gtk_window_present(GTK_WINDOW(fenetre));
}

//************************************************************
//                   Médiathèque
//************************************************************

#include <gtk/gtk.h>

typedef struct {
    const char *titre;
    const char *description;
    const char *duree;
    const char *url;
} FilmChretien;

/* Ouvre la page web ou le direct KTO */
static void on_ouvrir_lien(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    const char *url = (const char *)user_data;
    if (url) {
        GtkUriLauncher *launcher = gtk_uri_launcher_new(url);
        gtk_uri_launcher_launch(launcher, NULL, NULL, NULL, NULL);
        g_object_unref(launcher);
    }
}

/* Ouvre la fenêtre "Médiathèque" */
void ouvrir_fenetre_mediatheque(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    GtkWindow *fenetre_parente = user_data ? GTK_WINDOW(user_data) : NULL;

    GtkWidget *fenetre = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(fenetre), "Médiathèque — Tradi");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 740, 620);
    if (fenetre_parente) {
        gtk_window_set_transient_for(GTK_WINDOW(fenetre), fenetre_parente);
    }

    // CSS Parchemin & Or
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        "window.fenetre-media { background-color: #F8F5EE; }"
        ".cadre-kto {"
        "   background-color: #1F1D1A;"
        "   border: 2px solid #C4A459;"
        "   border-radius: 12px;"
        "   padding: 16px;"
        "}"
        ".cadre-films {"
        "   background-color: #FFFFFF;"
        "   border: 1px solid #E2D7C3;"
        "   border-radius: 12px;"
        "   padding: 14px;"
        "}"
        "button.btn-kto-direct {"
        "   background-color: #C62828;"
        "   color: #FFFFFF;"
        "   font-weight: bold;"
        "   border-radius: 8px;"
        "   padding: 10px 18px;"
        "}"
        "button.btn-kto-direct:hover { background-color: #E53935; }"
        "linkbutton.carte-film {"
        "   background-color: #FDFBF7;"
        "   border: 1px solid #D8CCB8;"
        "   border-radius: 8px;"
        "   padding: 12px 16px;"
        "   min-height: 64px;"
        "}"
        "linkbutton.carte-film:hover {"
        "   background-color: #F3ECE1;"
        "   border-color: #C4A459;"
        "}"
        ".film-titre { font-weight: bold; font-size: 14px; color: #7A1C1C; }"
        ".film-details { font-size: 11px; color: #6B6255; font-style: italic; }", -1);
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    gtk_widget_add_css_class(fenetre, "fenetre-media");

    GtkWidget *vbox_principal = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_margin_start(vbox_principal, 20);
    gtk_widget_set_margin_end(vbox_principal, 20);
    gtk_widget_set_margin_top(vbox_principal, 16);
    gtk_widget_set_margin_bottom(vbox_principal, 16);
    gtk_window_set_child(GTK_WINDOW(fenetre), vbox_principal);

    // Titre principal
    GtkWidget *label_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_titre),
        "<span size='xx-large' weight='bold' foreground='#7A1C1C'>Médiathèque</span>");
    gtk_box_append(GTK_BOX(vbox_principal), label_titre);

    /* ======================================================== */
    /* SECTION HAUTE : KTO Télévision Catholique en direct       */
    /* ======================================================== */
    GtkWidget *cadre_kto = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_widget_add_css_class(cadre_kto, "cadre-kto");
    gtk_box_append(GTK_BOX(vbox_principal), cadre_kto);

    GtkWidget *vbox_kto_text = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(vbox_kto_text, TRUE);
    gtk_widget_set_valign(vbox_kto_text, GTK_ALIGN_CENTER);

    GtkWidget *label_kto_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_kto_titre),
        "<span size='large' weight='bold' foreground='#FFFFFF'>KTO Télévision Catholique</span> "
        "<span foreground='#E53935' weight='bold'>● EN DIRECT</span>");
    gtk_label_set_xalign(GTK_LABEL(label_kto_titre), 0.0);
    gtk_box_append(GTK_BOX(vbox_kto_text), label_kto_titre);

    GtkWidget *label_kto_desc = gtk_label_new(
        "Messes quotidiennes, offices des sanctuaires, débats et documentaires religieux.");
    gtk_label_set_xalign(GTK_LABEL(label_kto_desc), 0.0);
    gtk_widget_add_css_class(label_kto_desc, "dim-label");
    gtk_box_append(GTK_BOX(vbox_kto_text), label_kto_desc);

    gtk_box_append(GTK_BOX(cadre_kto), vbox_kto_text);

    // Bouton de lancement KTO Direct
    GtkWidget *btn_kto_direct = gtk_button_new_with_label("▶ Regarder le direct");
    gtk_widget_add_css_class(btn_kto_direct, "btn-kto-direct");
    gtk_widget_set_valign(btn_kto_direct, GTK_ALIGN_CENTER);
    g_signal_connect(btn_kto_direct, "clicked", G_CALLBACK(on_ouvrir_lien), "https://www.ktotv.com");
    gtk_box_append(GTK_BOX(cadre_kto), btn_kto_direct);

    /* ======================================================== */
    /* SECTION BASSE : Films chrétiens complets et gratuits     */
    /* ======================================================== */
    GtkWidget *label_section_films = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_section_films),
        "<span size='medium' weight='bold' foreground='#4A3B32'>Films chrétiens complets en français</span>");
    gtk_label_set_xalign(GTK_LABEL(label_section_films), 0.0);
    gtk_box_append(GTK_BOX(vbox_principal), label_section_films);

    GtkWidget *scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled, TRUE);
    gtk_widget_add_css_class(scrolled, "cadre-films");
    gtk_box_append(GTK_BOX(vbox_principal), scrolled);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), grid);

    // Liste des films complets disponibles légalement en streaming/YouTube
    const FilmChretien liste_films[] = {
        {
            "Jésus de Nazareth (Film officiel)",
            "D'après les Évangiles — Film complet",
            "2h 07m",
            "https://www.youtube.com/watch?v=FReVxyoucNU"
        },
        {
            "L'Évangile selon saint Jean",
            "Texte intégral de l'apôtre bien-aimé",
            "2h 56m",
            "https://www.youtube.com/watch?v=an8ZcPXxYLA"
        },
        {
            "François et Claire d'Assise",
            "L'idéal évangélique et la sainte pauvreté",
            "1h 45m",
            "https://www.youtube.com/results?search_query=film+francois+claire+assise+complet+francais"
        },
        {
            "Sainte Thérèse de Lisieux",
            "Histoire d'une âme — La petite voie d'amour",
            "1h 32m",
            "https://www.youtube.com/results?search_query=film+sainte+therese+de+lisieux+complet+francais"
        },
        {
            "Saint Padre Pio de Pietrelcina",
            "Le prêtre aux stigmates et thaumaturge",
            "3h 20m",
            "https://www.youtube.com/results?search_query=film+padre+pio+complet+francais"
        },
        {
            "Le Quatrième Roi Mage",
            "La quête poétique du roi Artaban d'après Van Dyke",
            "1h 12m",
            "https://www.youtube.com/results?search_query=le+quatrieme+roi+mage+film+complet"
        }
    };

    int nb_films = sizeof(liste_films) / sizeof(liste_films[0]);

    for (int i = 0; i < nb_films; i++) {
        GtkWidget *link_btn = gtk_link_button_new(liste_films[i].url);
        gtk_widget_add_css_class(link_btn, "carte-film");

        GtkWidget *box_film = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
        gtk_widget_set_halign(box_film, GTK_ALIGN_START);

        GtkWidget *lbl_nom = gtk_label_new(liste_films[i].titre);
        gtk_widget_add_css_class(lbl_nom, "film-titre");
        gtk_label_set_xalign(GTK_LABEL(lbl_nom), 0.0);
        gtk_box_append(GTK_BOX(box_film), lbl_nom);

        char *details_txt = g_strdup_printf("%s • Durée : %s",
            liste_films[i].description, liste_films[i].duree);
        GtkWidget *lbl_desc = gtk_label_new(details_txt);
        gtk_widget_add_css_class(lbl_desc, "film-details");
        gtk_label_set_xalign(GTK_LABEL(lbl_desc), 0.0);
        g_free(details_txt);
        gtk_box_append(GTK_BOX(box_film), lbl_desc);

        gtk_button_set_child(GTK_BUTTON(link_btn), box_film);

        int col = i % 2;
        int row = i / 2;
        gtk_grid_attach(GTK_GRID(grid), link_btn, col, row, 1, 1);
    }

    gtk_window_present(GTK_WINDOW(fenetre));
}


//*******************************************************************
//                         Au secours
//*******************************************************************
/* ===================================================================== */
/* LABYRINTHE DOCTRINAL - LIAISON QUESTIONS & EXPOSES DOGMATIQUES        */
/* ===================================================================== */

#define NB_QUESTIONS_CATECHISME (sizeof(QUESTIONS_CATECHISME) / sizeof(QUESTIONS_CATECHISME[0]))
#define NB_EXPOSES (sizeof(EXPOSES_THEOLOGIQUES) / sizeof(EXPOSES_THEOLOGIQUES[0]))

/* Données d'état du labyrinthe */
typedef struct {
    GtkWidget *fenetre;
    GtkWidget *lbl_source;
    GtkWidget *lbl_question;
    GtkWidget *btn_rep1;
    GtkWidget *btn_rep2;
    int index_actuel;
    int bonne_reponse_pos; /* 1 si btn_rep1, 2 si btn_rep2 */
} LabyrintheData;

/* Retrouve la synthèse théologique associée à la question */
static const ExposeDogmatique* obtenir_expose_par_id(int id)
{
    for (size_t i = 0; i < NB_EXPOSES; i++) {
        if (EXPOSES_THEOLOGIQUES[i].id == id) {
            return &EXPOSES_THEOLOGIQUES[i];
        }
    }
    return NULL;
}

/* Tire une question et sélectionne un leurre parmi les autres réponses */
static void charger_nouvelle_question(LabyrintheData *data)
{
    int nouveau_idx;
    do {
        nouveau_idx = rand() % NB_QUESTIONS_CATECHISME;
    } while (nouveau_idx == data->index_actuel && NB_QUESTIONS_CATECHISME > 1);

    data->index_actuel = nouveau_idx;
    const QuestionCatechisme *q = &QUESTIONS_CATECHISME[data->index_actuel];

    /* Choisir un leurre (une réponse d'une autre question) */
    int leurre_idx;
    do {
        leurre_idx = rand() % NB_QUESTIONS_CATECHISME;
    } while (leurre_idx == data->index_actuel && NB_QUESTIONS_CATECHISME > 1);

    const char *bonne_reponse = q->reponse;
    const char *mauvaise_reponse = QUESTIONS_CATECHISME[leurre_idx].reponse;

    /* Affiche le thème et la question */
    gtk_label_set_text(GTK_LABEL(data->lbl_source), q->theme ? q->theme : "Doctrine catholique");
    gtk_label_set_text(GTK_LABEL(data->lbl_question), q->question);

    /* Placement aléatoire de la bonne réponse sur le bouton 1 ou 2 */
    if (rand() % 2 == 0) {
        data->bonne_reponse_pos = 1;
        gtk_button_set_label(GTK_BUTTON(data->btn_rep1), bonne_reponse);
        gtk_button_set_label(GTK_BUTTON(data->btn_rep2), mauvaise_reponse);
    } else {
        data->bonne_reponse_pos = 2;
        gtk_button_set_label(GTK_BUTTON(data->btn_rep1), mauvaise_reponse);
        gtk_button_set_label(GTK_BUTTON(data->btn_rep2), bonne_reponse);
    }
}

/* Fenêtre modale affichant l'exposé théologique complet en cas d'erreur */
static void afficher_exposé_dogmatique(LabyrintheData *data)
{
    const QuestionCatechisme *q = &QUESTIONS_CATECHISME[data->index_actuel];
    const ExposeDogmatique *exp = obtenir_expose_par_id(q->id);

    GtkWidget *dialog = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(dialog), "Exposé dogmatique & magistériel");
    gtk_window_set_default_size(GTK_WINDOW(dialog), 600, 420);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_window_set_transient_for(GTK_WINDOW(dialog), GTK_WINDOW(data->fenetre));
    gtk_widget_add_css_class(dialog, "dialog-dogmatique");

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_margin_start(box, 24);
    gtk_widget_set_margin_end(box, 24);
    gtk_widget_set_margin_top(box, 20);
    gtk_widget_set_margin_bottom(box, 20);
    gtk_window_set_child(GTK_WINDOW(dialog), box);

    GtkWidget *lbl_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_titre),
        "<span size='large' weight='bold' foreground='#7A1C1C'>Doctrine de la sainte Église</span>");
    gtk_box_append(GTK_BOX(box), lbl_titre);

    /* Construction du texte avec balises Pango */
    char *texte_markup = NULL;
    if (exp) {
        texte_markup = g_strdup_printf(
            "<b>Thème :</b> %s\n"
            "<b>Thèse :</b> <i>%s</i>\n\n"
            "<b>Enseignement de la foi :</b>\n%s\n\n"
            "<small><b>Écriture sainte :</b> %s\n"
            "<b>Magistère :</b> %s\n"
            "<b>Catéchisme de l'Église Catholique :</b> %s</small>",
            exp->theme, exp->these, exp->synthese,
            exp->sources, exp->magistere, exp->cec);
    } else {
        texte_markup = g_strdup_printf(
            "<b>Réponse catholique :</b>\n%s", q->reponse);
    }

    GtkWidget *frame = gtk_frame_new(NULL);
    gtk_widget_set_vexpand(frame, TRUE);
    GtkWidget *lbl_expose = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_expose), texte_markup);
    g_free(texte_markup);

    gtk_label_set_wrap(GTK_LABEL(lbl_expose), TRUE);
    gtk_label_set_xalign(GTK_LABEL(lbl_expose), 0.0);
    gtk_widget_set_margin_start(lbl_expose, 14);
    gtk_widget_set_margin_end(lbl_expose, 14);
    gtk_widget_set_margin_top(lbl_expose, 14);
    gtk_widget_set_margin_bottom(lbl_expose, 14);
    gtk_frame_set_child(GTK_FRAME(frame), lbl_expose);
    gtk_box_append(GTK_BOX(box), frame);

    GtkWidget *btn_ok = gtk_button_new_with_label("OK, c'est compris");
    gtk_widget_add_css_class(btn_ok, "btn-compris");
    gtk_widget_set_halign(btn_ok, GTK_ALIGN_CENTER);
    g_signal_connect_swapped(btn_ok, "clicked", G_CALLBACK(gtk_window_destroy), dialog);
    gtk_box_append(GTK_BOX(box), btn_ok);

    gtk_window_present(GTK_WINDOW(dialog));
}

/* Callback de clic */
static void on_reponse_choisie(GtkButton *btn, gpointer user_data)
{
    LabyrintheData *data = (LabyrintheData *)user_data;
    int reponse_cliquee = (btn == GTK_BUTTON(data->btn_rep1)) ? 1 : 2;

    if (reponse_cliquee == data->bonne_reponse_pos) {
        charger_nouvelle_question(data);
    } else {
        afficher_exposé_dogmatique(data);
        charger_nouvelle_question(data);
    }
}



/* Génère le SVG du filigrane marial */
static const char *SVG_MARIAL_DATA =
"<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 800 900'>"
  "<!-- Croix et ornementations d'angle -->"
  "<g stroke='#C4A459' stroke-width='2.5' fill='none' opacity='0.35'>"
    "<path d='M80 80 h40 M100 60 v40 M700 80 h40 M720 60 v40 M80 800 h40 M100 780 v40 M700 800 h40 M720 780 v40' />"
  "</g>"
  "<!-- Roses stylisées -->"
  "<g fill='#7A1C1C' opacity='0.25'>"
    "<circle cx='100' cy='200' r='14'/><circle cx='90' cy='192' r='9'/><circle cx='110' cy='205' r='9'/>"
    "<circle cx='700' cy='200' r='14'/><circle cx='690' cy='192' r='9'/><circle cx='710' cy='205' r='9'/>"
    "<circle cx='100' cy='680' r='14'/><circle cx='700' cy='680' r='14'/>"
  "</g>"
  "<!-- Silhouette mariale -->"
  "<g opacity='0.22'>"
    "<path d='M400 230 C370 260 330 380 320 640 C340 660 460 660 480 640 C470 380 430 260 400 230 Z' fill='#7A1C1C'/>"
    "<circle cx='400' cy='210' r='28' fill='#C4A459'/>"
  "</g>"
  "<!-- Croissant de lune sous ses pieds -->"
  "<path d='M310 690 C360 740 440 740 490 690 C450 715 350 715 310 690 Z' fill='#C4A459' opacity='0.4'/>"
  "<!-- Couronne de douze étoiles d'or -->"
  "<g fill='#C4A459' opacity='0.5'>"
    "<polygon points='400,105 403,113 411,113 405,118 407,126 400,121 393,126 395,118 389,113 397,113'/>"
    "<polygon points='430,115 433,123 441,123 435,128 437,136 430,131 423,136 425,128 419,123 427,123'/>"
    "<polygon points='370,115 373,123 381,123 375,128 377,136 370,131 363,136 365,128 359,123 367,123'/>"
    "<polygon points='455,135 458,143 466,143 460,148 462,156 455,151 448,156 450,148 444,143 452,143'/>"
    "<polygon points='345,135 348,143 356,143 350,148 352,156 345,151 338,156 340,148 334,143 342,143'/>"
    "<polygon points='470,165 473,173 481,173 475,178 477,186 470,181 463,186 465,178 459,173 467,173'/>"
    "<polygon points='330,165 333,173 341,173 335,178 337,186 330,181 323,186 325,178 319,173 327,173'/>"
    "<polygon points='475,195 478,203 486,203 480,208 482,216 475,211 468,216 470,208 464,203 472,203'/>"
    "<polygon points='325,195 328,203 336,203 330,208 332,216 325,211 318,216 320,208 314,203 322,203'/>"
    "<polygon points='465,225 468,233 476,233 470,238 472,246 465,241 458,246 460,238 454,233 462,233'/>"
    "<polygon points='335,225 338,233 346,233 340,238 342,246 335,241 328,246 330,238 324,233 332,233'/>"
    "<polygon points='400,135 403,143 411,143 405,148 407,156 400,151 393,156 395,148 389,143 397,143'/>"
  "</g>"
"</svg>";









/* Ouvre la fenêtre "Au secours — Labyrinthe doctrinal" */
void ouvrir_fenetre_au_secours(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    GtkWindow *fenetre_parente = user_data ? GTK_WINDOW(user_data) : NULL;

    srand((unsigned int)time(NULL));

    LabyrintheData *data = g_new0(LabyrintheData, 1);
    data->index_actuel = -1;

    GtkWidget *fenetre = gtk_window_new();
    data->fenetre = fenetre;
    gtk_window_set_title(GTK_WINDOW(fenetre), "Au secours — Labyrinthe de la sainte doctrine");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 740, 580);
    if (fenetre_parente) {
        gtk_window_set_transient_for(GTK_WINDOW(fenetre), fenetre_parente);
    }

    // CSS propre sans bloc SVG mal interprété
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        "window.fenetre-labyrinthe { background-color: #F8F5EE; }"
        ".cadre-question {"
        "   background-color: rgba(255, 255, 255, 0.90);"
        "   border: 2px solid #C4A459;"
        "   border-radius: 12px;"
        "   padding: 24px;"
        "}"
        "button.btn-reponse {"
        "   background-color: rgba(253, 251, 247, 0.95);"
        "   border: 1px solid #C4A459;"
        "   border-radius: 8px;"
        "   padding: 16px 20px;"
        "   font-size: 15px;"
        "   color: #2D241E;"
        "   min-height: 80px;"
        "}"
        "button.btn-reponse:hover {"
        "   background-color: #7A1C1C;"
        "   color: #FFFFFF;"
        "   border-color: #7A1C1C;"
        "}"
        "window.dialog-dogmatique { background-color: #FDFBF7; }"
        "button.btn-compris {"
        "   background-color: #7A1C1C;"
        "   color: #FFFFFF;"
        "   font-weight: bold;"
        "   border-radius: 6px;"
        "   padding: 10px 24px;"
        "}", -1);

    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    gtk_widget_add_css_class(fenetre, "fenetre-labyrinthe");

    // 1. Overlay pour superposer le contenu sur le filigrane
    GtkWidget *overlay = gtk_overlay_new();
    gtk_window_set_child(GTK_WINDOW(fenetre), overlay);

    // 2. Filigrane vectoriel en arrière-plan
    GBytes *svg_bytes = g_bytes_new_static(SVG_MARIAL_DATA, strlen(SVG_MARIAL_DATA));
    GdkTexture *texture_mariale = gdk_texture_new_from_bytes(svg_bytes, NULL);
    g_bytes_unref(svg_bytes);

    if (texture_mariale) {
        GtkWidget *picture_bg = gtk_picture_new_for_paintable(GDK_PAINTABLE(texture_mariale));
        gtk_picture_set_can_shrink(GTK_PICTURE(picture_bg), TRUE);
        gtk_picture_set_content_fit(GTK_PICTURE(picture_bg), GTK_CONTENT_FIT_CONTAIN);
        gtk_overlay_set_child(GTK_OVERLAY(overlay), picture_bg);
        g_object_unref(texture_mariale);
    }

    // 3. Conteneur principal par-dessus le filigrane
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_margin_start(vbox, 30);
    gtk_widget_set_margin_end(vbox, 30);
    gtk_widget_set_margin_top(vbox, 24);
    gtk_widget_set_margin_bottom(vbox, 24);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), vbox);

    // Titres
    GtkWidget *box_titre = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_halign(box_titre, GTK_ALIGN_CENTER);

    GtkWidget *lbl_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_titre),
        "<span size='xx-large' weight='bold' foreground='#7A1C1C'>Labyrinthe de la Foi</span>");
    gtk_box_append(GTK_BOX(box_titre), lbl_titre);

    data->lbl_source = gtk_label_new("");
    gtk_widget_add_css_class(data->lbl_source, "dim-label");
    gtk_box_append(GTK_BOX(box_titre), data->lbl_source);
    gtk_box_append(GTK_BOX(vbox), box_titre);

    // Cadre de la question
    GtkWidget *cadre_q = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_add_css_class(cadre_q, "cadre-question");
    gtk_widget_set_vexpand(cadre_q, TRUE);
    gtk_widget_set_valign(cadre_q, GTK_ALIGN_CENTER);

    data->lbl_question = gtk_label_new(NULL);
    gtk_label_set_wrap(GTK_LABEL(data->lbl_question), TRUE);
    gtk_label_set_justify(GTK_LABEL(data->lbl_question), GTK_JUSTIFY_CENTER);
    gtk_widget_set_margin_top(data->lbl_question, 8);
    gtk_widget_set_margin_bottom(data->lbl_question, 16);
    gtk_box_append(GTK_BOX(cadre_q), data->lbl_question);

    // Bouton Choix 1
    data->btn_rep1 = gtk_button_new();
    gtk_widget_add_css_class(data->btn_rep1, "btn-reponse");
    GtkWidget *lbl_b1 = gtk_button_get_child(GTK_BUTTON(data->btn_rep1));
    if (GTK_IS_LABEL(lbl_b1)) gtk_label_set_wrap(GTK_LABEL(lbl_b1), TRUE);
    g_signal_connect(data->btn_rep1, "clicked", G_CALLBACK(on_reponse_choisie), data);
    gtk_box_append(GTK_BOX(cadre_q), data->btn_rep1);

    // Bouton Choix 2
    data->btn_rep2 = gtk_button_new();
    gtk_widget_add_css_class(data->btn_rep2, "btn-reponse");
    GtkWidget *lbl_b2 = gtk_button_get_child(GTK_BUTTON(data->btn_rep2));
    if (GTK_IS_LABEL(lbl_b2)) gtk_label_set_wrap(GTK_LABEL(lbl_b2), TRUE);
    g_signal_connect(data->btn_rep2, "clicked", G_CALLBACK(on_reponse_choisie), data);
    gtk_box_append(GTK_BOX(cadre_q), data->btn_rep2);

    gtk_box_append(GTK_BOX(vbox), cadre_q);

    // Première question
    charger_nouvelle_question(data);

    // Nettoyage mémoire lors de la destruction de la fenêtre
    g_object_set_data_full(G_OBJECT(fenetre), "labyrinthe-data", data, g_free);

    gtk_window_present(GTK_WINDOW(fenetre));


 //   printf("Banque chargée : %zu questions\n\n", NB_QUESTIONS_CATECHISME);
//printf("[%s] Q1: %s\n", QUESTIONS_CATECHISME[0].source, QUESTIONS_CATECHISME[0].question);
//printf("R: %s\n", QUESTIONS_CATECHISME[0].bonne_rep);


}







/* Gestion des boutons de la grille */
static void on_button_clicked(GtkButton *button, gpointer user_data)
{
    int numero = GPOINTER_TO_INT(user_data);
    GtkWidget *window = GTK_WIDGET(gtk_widget_get_root(GTK_WIDGET(button)));

    if (numero == 0)
    {
    ouvrir_fenetre_petit_office(window);
    }
    else if (numero == 1)
    {
        /* Bouton 1 : Révélations (Maria Valtorta) */
        ouvrir_revelations_valtorta(GTK_WINDOW(window));
    }
    else if(numero == 2)
    {
     ouvrir_fenetre_prieres (button,window);
    }
    else if(numero == 3)
    {
        ouvrir_fenetre_gregorien(button, window);
    }
    else if (numero == 4)
    {
        /* Bouton 4 : Infos du Pape */
        ouvrir_jeu_papes(button, window);
    }
    else if (numero == 5)
    {
        /* Bouton 5 : Langues de feu */
        ouvrir_fenetre_langues_de_feu(button, window);
    }
    else if(numero == 6)
    {
    ouvrir_fenetre_mysteres(button, window);
    }
    else if(numero == 7)
    {
        ouvrir_fenetre_mediatheque(button, window);
    }
    else if(numero == 8)
    {
    ouvrir_fenetre_au_secours(button, window);
    }
    else
    {
        g_print("Bouton numéro %d cliqué\n", numero + 1);
    }
}

/* Action Copier */
static void action_copier(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
    (void)action; (void)parameter;
    GtkWidget *window = GTK_WIDGET(user_data);
    GtkWidget *label = g_object_get_data(G_OBJECT(window), "label_accueil");
    if (label == NULL) return;

    const char *texte = gtk_label_get_text(GTK_LABEL(label));
    GdkClipboard *clipboard = gtk_widget_get_clipboard(window);
    gdk_clipboard_set_text(clipboard, texte);
    g_print("Texte copié : %s\n", texte);
}

/* Action Coller */
static void texte_colle(GObject *source, GAsyncResult *result, gpointer user_data)
{
    GtkWidget *window = GTK_WIDGET(user_data);
    GdkClipboard *clipboard = GDK_CLIPBOARD(source);
    GError *error = NULL;

    char *texte = gdk_clipboard_read_text_finish(clipboard, result, &error);
    if (error != NULL)
    {
        g_printerr("Erreur du presse-papiers : %s\n", error->message);
        g_error_free(error);
    }
    else if (texte != NULL)
    {
        GtkWidget *label = g_object_get_data(G_OBJECT(window), "label_accueil");
        if (label != NULL)
        {
            gtk_label_set_text(GTK_LABEL(label), texte);
            g_print("Texte collé : %s\n", texte);
        }
    }

    g_free(texte);
    g_object_unref(window);
}

static void action_coller(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
    (void)action; (void)parameter;
    GtkWidget *window = GTK_WIDGET(user_data);
    GdkClipboard *clipboard = gtk_widget_get_clipboard(window);
    gdk_clipboard_read_text_async(clipboard, NULL, texte_colle, g_object_ref(window));
}

static void ajouter_action(GtkWidget *window, const char *nom, GCallback callback)
{
    GSimpleAction *action = g_simple_action_new(nom, NULL);
    g_signal_connect(action, "activate", callback, window);
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(action));
    g_object_unref(action);
}

/* Creation de la fenetre principale */
static void activate(GtkApplication *app, gpointer user_data)
{
    (void)user_data;
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Tradi");
    gtk_window_set_default_size(GTK_WINDOW(window), 900, 500);

    /* Actions */
    ajouter_action(window, "nouveau",  G_CALLBACK(action_nouveau));
    ajouter_action(window, "ouvrir",   G_CALLBACK(action_ouvrir));
    ajouter_action(window, "quitter",  G_CALLBACK(action_quitter));
    ajouter_action(window, "copier",   G_CALLBACK(action_copier));
    ajouter_action(window, "coller",   G_CALLBACK(action_coller));
    ajouter_action(window, "apropos",  G_CALLBACK(action_apropos));
    ajouter_action(window, "francais", G_CALLBACK(action_langage));
    ajouter_action(window, "english",  G_CALLBACK(action_langage));
    ajouter_action(window, "espanol",  G_CALLBACK(action_langage));
    ajouter_action(window, "deutsch",  G_CALLBACK(action_langage));

    /* Menu principal */
    GMenu *menu_principal = creer_menus(LANG_FRANCAIS);
    GtkWidget *menubar = gtk_popover_menu_bar_new_from_model(G_MENU_MODEL(menu_principal));
    g_object_set_data(G_OBJECT(window), "barre_menus", menubar);
    g_object_unref(menu_principal);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_append(GTK_BOX(box), menubar);

    /* Grille de 9 boutons */
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_widget_set_halign(grid, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(grid, GTK_ALIGN_CENTER);
    gtk_widget_set_vexpand(grid, TRUE);

    GtkWidget **boutons = g_new0(GtkWidget *, 9);

    for (int ligne = 0; ligne < 3; ligne++)
    {
        for (int colonne = 0; colonne < 3; colonne++)
        {
            int numero = ligne * 3 + colonne;
            GtkWidget *button = gtk_button_new_with_label(traductions[LANG_FRANCAIS][numero]);
            boutons[numero] = button;

            gtk_widget_set_size_request(button, 275, 60);
            g_signal_connect(button, "clicked", G_CALLBACK(on_button_clicked), GINT_TO_POINTER(numero));
            gtk_grid_attach(GTK_GRID(grid), button, colonne, ligne, 1, 1);
        }
    }

    g_object_set_data_full(G_OBJECT(window), "boutons_principaux", boutons, g_free);
    gtk_box_append(GTK_BOX(box), grid);

    GtkWidget *label = gtk_label_new("Bienvenue dans Tradi, une application GTK4");
    gtk_widget_set_margin_bottom(label, 20);
    gtk_box_append(GTK_BOX(box), label);
    g_object_set_data(G_OBJECT(window), "label_accueil", label);

    gtk_window_set_child(GTK_WINDOW(window), box);
    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv)
{
    GtkApplication *app = gtk_application_new("org.exemple.gtk4.tradi", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
