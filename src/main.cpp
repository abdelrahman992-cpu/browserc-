
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>

// Main application data
struct BrowserApp {
    GtkWidget *window;
    GtkWidget *notebook;
    GtkWidget *addressBar;

    GtkWidget *backButton;
    GtkWidget *forwardButton;
};

// Get the currently selected browser tab
WebKitWebView* getCurrentBrowser(BrowserApp *app)
{
    GtkWidget *page = gtk_notebook_get_nth_page(
        GTK_NOTEBOOK(app->notebook),
        gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook))
    );

    if (!page)
        return nullptr;

    return WEBKIT_WEB_VIEW(page);
}

// Update the address bar
void updateAddress(WebKitWebView *view,
                   GParamSpec *pspec,
                   gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);

    if (view != getCurrentBrowser(app))
        return;

    const gchar *uri = webkit_web_view_get_uri(view);

    if (uri)
        gtk_entry_set_text(
            GTK_ENTRY(app->addressBar), uri
        );
}

// Update tab title
void updateTitle(WebKitWebView *view,
                 GParamSpec *pspec,
                 gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);

    const gchar *title = webkit_web_view_get_title(view);

    GtkWidget *label = static_cast<GtkWidget*>(
        g_object_get_data(G_OBJECT(view), "tab-label")
    );

    if (label && title)
        gtk_label_set_text(GTK_LABEL(label), title);

    gtk_window_set_title(
        GTK_WINDOW(app->window),
        title ? title : "Advanced Browser"
    );
}

// Update Back and Forward buttons
void updateHistory(BrowserApp *app)
{
    WebKitWebView *browser = getCurrentBrowser(app);

    if (!browser)
        return;

    gtk_widget_set_sensitive(
        app->backButton,
        webkit_web_view_can_go_back(browser)
    );

    gtk_widget_set_sensitive(
        app->forwardButton,
        webkit_web_view_can_go_forward(browser)
    );
}

// Navigate to an address
void navigate(GtkWidget *widget, gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);

    WebKitWebView *browser = getCurrentBrowser(app);

    if (!browser)
        return;

    const gchar *input = gtk_entry_get_text(
        GTK_ENTRY(app->addressBar)
    );

    if (!input || !*input)
        return;

    gchar *url = nullptr;

    if (g_str_has_prefix(input, "http://") ||
        g_str_has_prefix(input, "https://"))
    {
        url = g_strdup(input);
    }
    else
    {
        url = g_strdup_printf("https://%s", input);
    }

    webkit_web_view_load_uri(browser, url);

    g_free(url);
}

// Back
void goBack(GtkWidget *widget, gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);
    WebKitWebView *browser = getCurrentBrowser(app);

    if (browser && webkit_web_view_can_go_back(browser))
        webkit_web_view_go_back(browser);
}

// Forward
void goForward(GtkWidget *widget, gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);
    WebKitWebView *browser = getCurrentBrowser(app);

    if (browser && webkit_web_view_can_go_forward(browser))
        webkit_web_view_go_forward(browser);
}

// Refresh
void refreshPage(GtkWidget *widget, gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);
    WebKitWebView *browser = getCurrentBrowser(app);

    if (browser)
        webkit_web_view_reload(browser);
}

// Google
void openGoogle(GtkWidget *widget, gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);

    gtk_entry_set_text(
        GTK_ENTRY(app->addressBar),
        "https://www.google.com"
    );

    navigate(widget, data);
}

// New tab
void addNewTab(BrowserApp *app, const gchar *url)
{
    WebKitWebView *browser = WEBKIT_WEB_VIEW(
        webkit_web_view_new()
    );

    GtkWidget *label = gtk_label_new("New Tab");

    g_object_set_data(
        G_OBJECT(browser),
        "tab-label",
        label
    );

    g_signal_connect(
        browser, "notify::uri",
        G_CALLBACK(updateAddress), app
    );

    g_signal_connect(
        browser, "notify::title",
        G_CALLBACK(updateTitle), app
    );

    g_signal_connect(
        browser, "notify::uri",
        G_CALLBACK(+[](GObject *object,
                       GParamSpec *pspec,
                       gpointer data) {
            BrowserApp *app = static_cast<BrowserApp*>(data);
            updateHistory(app);
        }),
        app
    );

    gint page = gtk_notebook_append_page(
        GTK_NOTEBOOK(app->notebook),
        GTK_WIDGET(browser),
        label
    );

    gtk_widget_show_all(GTK_WIDGET(browser));

    gtk_notebook_set_current_page(
        GTK_NOTEBOOK(app->notebook), page
    );

    webkit_web_view_load_uri(browser, url);

    gtk_entry_set_text(
        GTK_ENTRY(app->addressBar), url
    );

    updateHistory(app);
}

// Close current tab
void closeTab(GtkWidget *widget, gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);

    gint page = gtk_notebook_get_current_page(
        GTK_NOTEBOOK(app->notebook)
    );

    if (gtk_notebook_get_n_pages(
        GTK_NOTEBOOK(app->notebook)) > 1)
    {
        gtk_notebook_remove_page(
            GTK_NOTEBOOK(app->notebook), page
        );
    }

    updateHistory(app);
}

// Handle Enter key
void addressActivated(GtkWidget *widget, gpointer data)
{
    navigate(widget, data);
}

// When selected tab changes
void tabChanged(GtkNotebook *notebook,
                GtkWidget *page,
                guint pageNumber,
                gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);

    WebKitWebView *browser = getCurrentBrowser(app);

    if (!browser)
        return;

    const gchar *uri = webkit_web_view_get_uri(browser);

    if (uri)
        gtk_entry_set_text(
            GTK_ENTRY(app->addressBar), uri
        );
    else
        gtk_entry_set_text(
            GTK_ENTRY(app->addressBar), ""
        );

    updateHistory(app);
}

// New tab button callback
void newTab(GtkWidget *widget, gpointer data)
{
    BrowserApp *app = static_cast<BrowserApp*>(data);

    addNewTab(app, "https://www.google.com");
}

int main(int argc, char *argv[])
{
    gtk_init(&argc, &argv);

    BrowserApp app{};

    // Main window
    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);

    gtk_window_set_title(
        GTK_WINDOW(app.window),
        "Advanced Web Browser - C++"
    );

    gtk_window_set_default_size(
        GTK_WINDOW(app.window), 1200, 800
    );

    // Main layout
    GtkWidget *mainBox = gtk_box_new(
        GTK_ORIENTATION_VERTICAL, 5
    );

    // Toolbar
    GtkWidget *toolbar = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL, 5
    );

    app.backButton = gtk_button_new_with_label("Back");
    app.forwardButton = gtk_button_new_with_label("Forward");

    GtkWidget *refreshButton =
        gtk_button_new_with_label("Refresh");

    GtkWidget *googleButton =
        gtk_button_new_with_label("Google");

    GtkWidget *goButton =
        gtk_button_new_with_label("Go");

    GtkWidget *newTabButton =
        gtk_button_new_with_label("New Tab");

    GtkWidget *closeTabButton =
        gtk_button_new_with_label("Close Tab");

    app.addressBar = gtk_entry_new();

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(app.addressBar),
        "Enter website address..."
    );

    // Add toolbar widgets
    gtk_box_pack_start(GTK_BOX(toolbar),
        app.backButton, FALSE, FALSE, 2);

    gtk_box_pack_start(GTK_BOX(toolbar),
        app.forwardButton, FALSE, FALSE, 2);

    gtk_box_pack_start(GTK_BOX(toolbar),
        refreshButton, FALSE, FALSE, 2);

    gtk_box_pack_start(GTK_BOX(toolbar),
        googleButton, FALSE, FALSE, 2);

    gtk_box_pack_start(GTK_BOX(toolbar),
        app.addressBar, TRUE, TRUE, 2);

    gtk_box_pack_start(GTK_BOX(toolbar),
        goButton, FALSE, FALSE, 2);

    gtk_box_pack_start(GTK_BOX(toolbar),
        newTabButton, FALSE, FALSE, 2);

    gtk_box_pack_start(GTK_BOX(toolbar),
        closeTabButton, FALSE, FALSE, 2);

    // Browser tabs
    app.notebook = gtk_notebook_new();

    gtk_box_pack_start(
        GTK_BOX(mainBox), toolbar,
        FALSE, FALSE, 5
    );

    gtk_box_pack_start(
        GTK_BOX(mainBox), app.notebook,
        TRUE, TRUE, 0
    );

    gtk_container_add(
        GTK_CONTAINER(app.window), mainBox
    );

    // Connect buttons
    g_signal_connect(app.backButton, "clicked",
        G_CALLBACK(goBack), &app);

    g_signal_connect(app.forwardButton, "clicked",
        G_CALLBACK(goForward), &app);

    g_signal_connect(refreshButton, "clicked",
        G_CALLBACK(refreshPage), &app);

    g_signal_connect(googleButton, "clicked",
        G_CALLBACK(openGoogle), &app);

    g_signal_connect(goButton, "clicked",
        G_CALLBACK(navigate), &app);

    g_signal_connect(newTabButton, "clicked",
        G_CALLBACK(newTab), &app);

    g_signal_connect(closeTabButton, "clicked",
        G_CALLBACK(closeTab), &app);

    g_signal_connect(app.addressBar, "activate",
        G_CALLBACK(addressActivated), &app);

    g_signal_connect(app.notebook, "switch-page",
        G_CALLBACK(tabChanged), &app);

    g_signal_connect(app.window, "destroy",
        G_CALLBACK(gtk_main_quit), nullptr);

    // First tab
    addNewTab(&app, "https://www.google.com");

    gtk_widget_show_all(app.window);

    gtk_main();

    return 0;
}
