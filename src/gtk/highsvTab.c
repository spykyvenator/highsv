#include "highsvTab.h"
#include "highsvActions.h"
#include "../util.h"

static inline void
setSourceCompletion(GtkSourceView *v)
{
    GtkSourceCompletionWords *prv = gtk_source_completion_words_new(NULL);
    GtkSourceCompletion *sc = gtk_source_view_get_completion(v);
    GtkSourceSnippet *s = gtk_source_snippet_new_parsed("max", NULL);

    gtk_source_completion_words_register(prv, gtk_text_view_get_buffer(GTK_TEXT_VIEW(v)));
    gtk_source_completion_add_provider(sc, GTK_SOURCE_COMPLETION_PROVIDER(prv));
    gtk_source_view_push_snippet(v, s, NULL);
    gtk_source_view_set_enable_snippets(v, TRUE);
}

static inline GtkWidget*
getSourceView()
{
  GtkWidget *res = gtk_source_view_new();
  gtk_text_view_set_monospace(GTK_TEXT_VIEW(res), TRUE);
  gtk_text_view_set_editable(GTK_TEXT_VIEW(res), TRUE);
  gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(res), TRUE);
  gtk_text_view_set_left_margin(GTK_TEXT_VIEW(res), 10);
  gtk_text_view_set_top_margin(GTK_TEXT_VIEW(res), 10);
  gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(res), 10);
  gtk_text_view_set_right_margin(GTK_TEXT_VIEW(res), 10);
  gtk_text_view_set_input_hints(GTK_TEXT_VIEW(res), GTK_INPUT_HINT_SPELLCHECK);
  gtk_source_view_set_highlight_current_line(GTK_SOURCE_VIEW(res), TRUE);
  gtk_source_view_set_show_line_numbers(GTK_SOURCE_VIEW(res), TRUE);
  gtk_source_view_set_show_line_marks(GTK_SOURCE_VIEW(res), TRUE);

  gtk_source_view_set_background_pattern(GTK_SOURCE_VIEW(res), GTK_SOURCE_BACKGROUND_PATTERN_TYPE_ZEBRA);

  return res;
}

static inline GtkWidget*
getScrolledWin()
{
  GtkWidget *res = gtk_scrolled_window_new ();
  gtk_widget_set_hexpand(res, TRUE);
  gtk_widget_set_vexpand(res, TRUE);

  return res;
}

/*
 * TODO: replace with ui file
 */
static inline GtkWidget*
getSearchBar(GtkTextBuffer *buffer)
{
    GtkBuilder *b = gtk_builder_new_from_resource("/org/highsvapp/searchBar/searchBar.ui");

    GtkWidget *res = GTK_WIDGET(gtk_builder_get_object(b, "searchBar"));
    GtkWidget *entry = GTK_WIDGET(gtk_builder_get_object(b, "entry")); 
    GtkWidget *lbl = GTK_WIDGET(gtk_builder_get_object(b, "lbl")); 
    GtkWidget *upB = GTK_WIDGET(gtk_builder_get_object(b, "upB")); 
    GtkWidget *dwnB = GTK_WIDGET(gtk_builder_get_object(b, "dwnB")); 

    g_object_set_data(G_OBJECT(entry), "label", lbl);
    g_signal_connect(G_OBJECT(upB), "clicked",
                        G_CALLBACK(search_entry_dwn), entry);
    g_signal_connect(G_OBJECT(dwnB), "clicked",
                        G_CALLBACK(search_entry_up), entry);
    g_signal_connect(G_OBJECT(entry), "search-changed",
                        G_CALLBACK(search_changed_cb), buffer);
    g_signal_connect(G_OBJECT(res), "hide",
                        G_CALLBACK(search_disabled), buffer);

    g_object_ref(res);
    g_object_unref(b);
    return res;
}

void
setTabLabel(GtkNotebook *notebook, GtkWidget *overlay, GFile *file)
{
  char *basename;
  if (file)
      basename = g_file_get_basename (file);
  else
      basename = "unsaved";

  GtkWidget *box = gtk_notebook_get_tab_label(notebook, overlay);
  GtkWidget *label = gtk_widget_get_first_child(box);

  gtk_label_set_label(GTK_LABEL(label), basename);

  if (file) g_free(basename);
}

void
openTabSearchDialog(GtkWidget *tab)
{
    GtkWidget *entry, *searchBar, *view;
    GtkTextBuffer *buffer;

    searchBar = g_object_get_data(G_OBJECT(tab), "searchBar");
    if (searchBar) {
        entry = getSearchBarEntry(GTK_SEARCH_BAR(searchBar));
        gtk_search_bar_set_search_mode(GTK_SEARCH_BAR(searchBar), TRUE);
        gtk_widget_grab_focus(entry);
        return;
    }

    view = tabToScrolled(tab);
    view = gtk_scrolled_window_get_child(GTK_SCROLLED_WINDOW(view));
    buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));

    //gtk_widget_class_set_template_from_resource(GTK_WIDGET_CLASS(class), "/org/highsvapp/searchBar.ui");
    searchBar = getSearchBar(buffer);
    entry = getSearchBarEntry(GTK_SEARCH_BAR(searchBar));
    g_object_set_data(G_OBJECT(entry), "view", view);

    gtk_overlay_add_overlay(GTK_OVERLAY(tab), searchBar);
    gtk_widget_grab_focus(entry);
    g_object_set_data(G_OBJECT(tab), "searchBar", searchBar);
}

/*
 * file is NULLable
 */
GtkWidget*
getTabLabel(GtkWidget *t, GFile *file, GtkTextBuffer *b)
{
    GtkWidget *box, *label, *closeBtn, *saveBtn;
    char *basename;
    if (file)
        basename = g_file_get_basename (file);
    else
        basename = "unsaved";

    GtkBuilder *builder = gtk_builder_new_from_resource("/org/highsvapp/tabLabel/tabLabel.ui");
    box = GTK_WIDGET(gtk_builder_get_object(builder, "tabLabel"));
    closeBtn = GTK_WIDGET(gtk_builder_get_object(builder, "closeBtn")); 
    saveBtn = GTK_WIDGET(gtk_builder_get_object(builder, "saveBtn")); 
    label = GTK_WIDGET(gtk_builder_get_object(builder, "lbl")); 

#ifdef DEBUG
    g_assert(box != NULL);
    g_assert(closeBtn != NULL);
    g_assert(saveBtn != NULL);
    g_assert(label != NULL);
#endif //DEBUG

    gtk_label_set_text(GTK_LABEL(label), basename);
    g_signal_connect(G_OBJECT(closeBtn), "clicked", 
          G_CALLBACK(close_tab_by_pointer), t);
    g_signal_connect(G_OBJECT(saveBtn), "clicked", 
          G_CALLBACK(save_tab_by_pointer), t);

    gtk_text_buffer_add_commit_notify(b, GTK_TEXT_BUFFER_NOTIFY_AFTER_INSERT | GTK_TEXT_BUFFER_NOTIFY_AFTER_DELETE, 
          showSaveBtn, 
          GTK_WIDGET(saveBtn), NULL);

    g_object_set_data(G_OBJECT(t), "saveBtn", saveBtn);

    gtk_widget_set_visible(saveBtn, false);

    g_object_ref(box);
    g_object_unref(builder);
    if (file)
        g_free(basename);

    return box;
}

static GtkWidget*
makeTab(HighsvAppWindow *win)
{
    GtkWidget *scrolled, *view, *overlay;

    overlay = gtk_overlay_new();
    scrolled = getScrolledWin();
    view = getSourceView();

    g_object_set_data(G_OBJECT(scrolled), "parent_notebook", win->notebook);

    gtk_overlay_set_child(GTK_OVERLAY(overlay), scrolled);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), view);
    gtk_scrolled_window_set_policy(
    GTK_SCROLLED_WINDOW(scrolled),
    GTK_POLICY_AUTOMATIC,
    GTK_POLICY_AUTOMATIC
    );
    setSourceCompletion(GTK_SOURCE_VIEW(view));

    int index = gtk_notebook_append_page(GTK_NOTEBOOK(win->notebook), overlay, NULL);

    gtk_notebook_set_current_page(GTK_NOTEBOOK(win->notebook), index);
    gtk_notebook_set_tab_reorderable(GTK_NOTEBOOK(win->notebook), overlay, TRUE);

    return scrolled;
}

void
highsv_app_window_open_empty(HighsvAppWindow *win)
{
  GtkWidget *scrolled = makeTab(win);
  GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(gtk_scrolled_window_get_child(GTK_SCROLLED_WINDOW(scrolled))));
  GtkSourceLanguageManager *manager = gtk_source_language_manager_get_default();

  gtk_source_language_manager_prepend_search_path(manager, "./src/gtk/");
  GtkSourceLanguage *lang = gtk_source_language_manager_get_language(manager, "highsv");

  gtk_source_buffer_set_language(GTK_SOURCE_BUFFER(buffer), lang);
  gtk_notebook_set_tab_label(GTK_NOTEBOOK(win->notebook), gtk_widget_get_parent(scrolled), getTabLabel(scrolled, NULL, buffer));
}

GtkWidget*
highsv_app_window_open(HighsvAppWindow *win, GFile *file)
{
  GtkWidget *scrolled = makeTab(win);

  g_object_set_data_full(G_OBJECT(scrolled), "path", g_file_get_path(file), (GDestroyNotify) g_free);

  setViewContent(gtk_scrolled_window_get_child(GTK_SCROLLED_WINDOW(scrolled)), file);
  return scrolled;
}

int
freeEM(GtkWidget *msg)
{
    g_object_unref(msg);
    return 0;
}

/*
 * b is NULLABLE, will be handled in close_errormsg
 */
static GtkWidget*
makeErrorMsg(const char *msg, GtkTextBuffer *b)
{
    GtkWidget *revealer, *box, *label, *button;
    struct errMsgComb *em;

    em = (struct errMsgComb*) h_malloc(sizeof(struct errMsgComb));

    revealer = gtk_revealer_new();
    box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    label = gtk_label_new(msg);
    button = gtk_button_new_with_label("✕");

    gtk_button_set_can_shrink(GTK_BUTTON(button), TRUE);
    gtk_button_set_has_frame(GTK_BUTTON(button), TRUE);

    em->rev = revealer;
    em->b = b;
    g_signal_connect(G_OBJECT(button), "clicked", 
        G_CALLBACK(close_errormsg), em);
    gtk_widget_set_tooltip_text(button, "close tooltip");

    gtk_revealer_set_transition_type(GTK_REVEALER(revealer), GTK_REVEALER_TRANSITION_TYPE_SLIDE_DOWN);
    gtk_revealer_set_transition_duration(GTK_REVEALER(revealer), 500);

    gtk_box_append(GTK_BOX(box), label);
    gtk_box_append(GTK_BOX(box), button);
    gtk_box_set_spacing(GTK_BOX(box), 10);

    gtk_widget_add_css_class(box, "error-box");
    gtk_widget_add_css_class(button, "error-button");

    gtk_widget_set_halign(revealer, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(revealer, GTK_ALIGN_START);
    gtk_revealer_set_child(GTK_REVEALER(revealer), box);

    return revealer;
}

void
highsvShowGlblError(const char *msg)
{

}

/*
 * bfr is NULLABLE
 */
void
highsvShowError(const char *msg, GtkWidget *view, GtkTextBuffer *bfr, int x, int y, int x2, int y2)
{
    GtkWidget *msgb, *overlay;
    GtkSourceMarkAttributes *attrs;
    GtkSourceMark *mark;


    attrs = gtk_source_mark_attributes_new();
    overlay = gtk_widget_get_parent(gtk_widget_get_parent(view));

    if (bfr) 
    {
        GtkTextIter end;
    
        gtk_text_buffer_get_iter_at_line(bfr, &end, x);
        gtk_text_iter_backward_line(&end);

        mark = gtk_source_buffer_create_source_mark(GTK_SOURCE_BUFFER(bfr), 
                NULL, "gtr-err", &end);
    }


    gtk_source_mark_attributes_set_icon_name(
        attrs,
        "process-stop");

    gtk_source_view_set_mark_attributes(
        GTK_SOURCE_VIEW(view),
        "gtr-err",
        attrs,
        0);


    msgb = makeErrorMsg(msg, bfr);

    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), msgb);
    gtk_overlay_set_clip_overlay(GTK_OVERLAY(overlay), msgb, TRUE);
    gtk_revealer_set_reveal_child(GTK_REVEALER(msgb), TRUE);

    g_object_unref(attrs);
}

void
tabIsSol(GtkScrolledWindow *scrl)
{
    GtkWidget *view = gtk_scrolled_window_get_child(scrl);
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    int cnt = gtk_text_buffer_get_line_count(buffer);
    gtk_text_buffer_create_tag(buffer, 
            "line-coloring", 
            "background", "#10101010", 
            NULL);

    for (int i = 0; i < cnt; i+=2) {
        GtkTextIter line, lineE;
        gtk_text_buffer_get_iter_at_line(buffer, &line, i);
        gtk_text_buffer_get_iter_at_line(buffer, &lineE, i);
        gtk_text_iter_forward_line(&lineE);

        gtk_text_buffer_apply_tag_by_name(buffer, "line-coloring",
                &line, &lineE);
    }
}
