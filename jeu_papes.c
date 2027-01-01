#include <gtk/gtk.h>
#include <stdlib.h>
#include <time.h>

typedef struct {
    int id_chronologique; /* Ordre réel */
    const char *nom;
    const char *annees;
    const char *resume;
    const char *icone; /* Nom d'icône système ou chemin d'image */
} Pape;

/* Données d'exemple (XXe - XXIe siècle) */
static const Pape DONNEES_PAPES[] = {
    {1, "Saint Pie X", "1835 - 1914", "Restauration liturgique, communion fréquente et lutte antimoderniste.", "avatar-default"},
    {2, "Benoît XV", "1854 - 1922", "Pape de la paix pendant la Première Guerre mondiale et promulgateur du Code de 1917.", "avatar-default"},
    {3, "Pie XI", "1857 - 1939", "Accords du Latran créant la Cité du Vatican et encycliques contre le totalitarisme.", "avatar-default"},
    {4, "Vénérable Pie XII", "1876 - 1958", "Définition du dogme de l'Assomption et réformes liturgiques de la Semaine Sainte.", "avatar-default"},
    {5, "Saint Jean XXIII", "1881 - 1963", "Convocation du Concile Vatican II et encyclique Pacem in Terris.", "avatar-default"}
};

#define NB_PAPES 5

/* Variables globales pour l'interface du jeu */
static GtkWidget *list_box = NULL;
static GtkWidget *label_resultat = NULL;

/* --- Fonctions du Glisser-Déposer (Drag and Drop) --- */

/* Prépare la donnée transportée lors du clic prolongé sur une tuile */
static GdkContentProvider *on_drag_prepare(GtkDragSource *source, double x, double y, gpointer user_data) {
    GtkWidget *row = GTK_WIDGET(user_data);
    return gdk_content_provider_new_typed(GTK_TYPE_WIDGET, row);
}

/* Accepte le dépôt d'une tuile au-dessus ou en dessous d'une autre */
static gboolean on_drop(GtkDropTarget *target, const GValue *value, double x, double y, gpointer user_data) {
    if (!G_VALUE_HOLDS(value, GTK_TYPE_WIDGET)) return FALSE;

    GtkWidget *source_row = g_value_get_object(value);
    GtkWidget *target_row = GTK_WIDGET(user_data);

    if (source_row == target_row) return FALSE;

    int src_index = gtk_list_box_row_get_index(GTK_LIST_BOX_ROW(source_row));
    int tgt_index = gtk_list_box_row_get_index(GTK_LIST_BOX_ROW(target_row));

    /* Réorganisation dans le GtkListBox */
    g_object_ref(source_row);
    gtk_list_box_remove(GTK_LIST_BOX(list_box), source_row);
    gtk_list_box_insert(GTK_LIST_BOX(list_box), source_row, tgt_index);
    g_object_unref(source_row);

    /* Effacer le message de statut quand le joueur bouge une carte */
    gtk_label_set_text(GTK_LABEL(label_resultat), "Déplacez les tuiles pour trouver l'ordre exact.");
    return TRUE;
}

/* --- Création d'une tuile (GtkListBoxRow) --- */
static GtkWidget *creer_tuile_pape(const Pape *pape) {
    GtkWidget *row = gtk_list_box_row_new();
    gtk_widget_set_margin_top(row, 4);
    gtk_widget_set_margin_bottom(row, 4);

    /* Conteneur horizontal de la carte */
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_start(box, 8);
    gtk_widget_set_margin_end(box, 8);
    gtk_widget_set_margin_top(box, 8);
    gtk_widget_set_margin_bottom(box, 8);

    /* Poignée de déplacement visuelle */
    GtkWidget *handle = gtk_image_new_from_icon_name("open-menu-symbolic");
    gtk_box_append(GTK_BOX(box), handle);

    /* Image ou portrait du Pape */
    GtkWidget *image = gtk_image_new_from_icon_name(pape->icone);
    gtk_image_set_pixel_size(GTK_IMAGE(image), 48);
    gtk_box_append(GTK_BOX(box), image);

    /* Textes : Nom, Dates et Résumé */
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

    /* Stocke l'ID chronologique sur la ligne */
    g_object_set_data(G_OBJECT(row), "id_chrono", GINT_TO_POINTER(pape->id_chronologique));

    /* Attache le Drag Source (départ du glisser) */
    GtkDragSource *drag_source = gtk_drag_source_new();
    gtk_drag_source_set_actions(drag_source, GDK_ACTION_MOVE);
    g_signal_connect(drag_source, "prepare", G_CALLBACK(on_drag_prepare), row);
    gtk_widget_add_controller(row, GTK_EVENT_CONTROLLER(drag_source));

    /* Attache le Drop Target (arrivée du glisser) */
    GtkDropTarget *drop_target = gtk_drop_target_new(GTK_TYPE_WIDGET, GDK_ACTION_MOVE);
    g_signal_connect(drop_target, "drop", G_CALLBACK(on_drop), row);
    gtk_widget_add_controller(row, GTK_EVENT_CONTROLLER(drop_target));

    return row;
}

/* --- Vérification de l'ordre chronologique --- */
static void on_verifier_clique(GtkButton *btn, gpointer user_data) {
    int attendu = 1;
    gboolean gagne = TRUE;

    GtkWidget *child = gtk_widget_get_first_child(list_box);
    while (child != NULL) {
        if (GTK_IS_LIST_BOX_ROW(child)) {
            int id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(child), "id_chrono"));
            if (id != attendu) {
                gagne = FALSE;
                break;
            }
            attendu++;
        }
        child = gtk_widget_get_next_sibling(child);
    }

    if (gagne) {
        gtk_label_set_markup(GTK_LABEL(label_resultat),
            "<span foreground='darkgreen' weight='bold'>Bravo ! L'ordre chronologique est parfaitement respecté.</span>");
    } else {
        gtk_label_set_markup(GTK_LABEL(label_resultat),
            "<span foreground='red' weight='bold'>Ce n'est pas encore le bon ordre. Réessayez !</span>");
    }
}

/* --- Ouverture de la fenêtre du jeu (Nouvelles du Pape) --- */
void ouvrir_jeu_papes(GtkButton *btn_declencheur, gpointer user_data) {
    GtkWindow *parent = user_data ? GTK_WINDOW(user_data) : NULL;

    GtkWidget *fenetre = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(fenetre), "Chronologie des Papes");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 550, 480);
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

    /* Liste déroulante contenant les tuiles */
    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_box_append(GTK_BOX(vbox_main), scroll);

    list_box = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(list_box), GTK_SELECTION_NONE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), list_box);

    /* Mélange initial (Fisher-Yates) */
    int ordre[NB_PAPES];
    for (int i = 0; i < NB_PAPES; i++) ordre[i] = i;
    srand((unsigned int)time(NULL));
    for (int i = NB_PAPES - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = ordre[i];
        ordre[i] = ordre[j];
        ordre[j] = tmp;
    }

    /* Insertion des tuiles mélangées */
    for (int i = 0; i < NB_PAPES; i++) {
        GtkWidget *tuile = creer_tuile_pape(&DONNEES_PAPES[ordre[i]]);
        gtk_list_box_append(GTK_LIST_BOX(list_box), tuile);
    }

    /* Barre d'action inférieure */
    GtkWidget *barre_action = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_append(GTK_BOX(vbox_main), barre_action);

    GtkWidget *btn_verifier = gtk_button_new_with_label("Vérifier l'ordre");
    gtk_widget_add_css_class(btn_verifier, "suggested-action");
    g_signal_connect(btn_verifier, "clicked", G_CALLBACK(on_verifier_clique), NULL);
    gtk_box_append(GTK_BOX(barre_action), btn_verifier);

    label_resultat = gtk_label_new("Déplacez les tuiles pour trouver l'ordre exact.");
    gtk_box_append(GTK_BOX(barre_action), label_resultat);

    gtk_window_present(GTK_WINDOW(fenetre));
}

/* --- Application de test autonome --- */
static void on_app_activate(GtkApplication *app, gpointer user_data) {
    GtkWidget *main_win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(main_win), "Accueil");
    gtk_window_set_default_size(GTK_WINDOW(main_win), 300, 150);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    gtk_window_set_child(GTK_WINDOW(main_win), box);

    /* Bouton demandé : "Infos du Pape" */
    GtkWidget *btn_pape = gtk_button_new_with_label("Infos du Pape");
    g_signal_connect(btn_pape, "clicked", G_CALLBACK(ouvrir_jeu_papes), main_win);
    gtk_box_append(GTK_BOX(box), btn_pape);

    gtk_window_present(GTK_WINDOW(main_win));
}


