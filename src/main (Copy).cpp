
/*
 * Advanced Web Browser - WebView2 Edition
 * Language: C++/CLI
 * GUI: Windows Forms
 * Engine: Microsoft Edge WebView2 (Chromium)
 *
 * Features:
 * 1. Google
 * 2. URL navigation
 * 3. Back / Forward
 * 4. New tab / Close tab
 * 5. Refresh
 * 6. Enter key navigation
 * 7. Address bar and tab title synchronization
 * 8. Modern HTML5, CSS3, JavaScript, DOM and BOM support
 *
 * Requirements:
 * Windows + Visual Studio + C++/CLI
 * Microsoft.Web.WebView2 NuGet package
 * Microsoft Edge WebView2 Runtime
 */

#include <windows.h>

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;
using namespace System::Threading::Tasks;

using namespace Microsoft::Web::WebView2::Core;
using namespace Microsoft::Web::WebView2::WinForms;

public ref class BrowserForm : public Form
{
private:
    TextBox^ textBox1;
    TabControl^ tabControl1;

    Button^ button1; // Go
    Button^ button2; // Back
    Button^ button3; // Forward
    Button^ button4; // New Tab
    Button^ button5; // Close Tab
    Button^ button6; // Refresh
    Button^ button7; // Google

    WebView2^ GetCurrentBrowser()
    {
        if (tabControl1->SelectedTab == nullptr)
            return nullptr;

        for each (Control^ control in
            tabControl1->SelectedTab->Controls)
        {
            WebView2^ browser =
                dynamic_cast<WebView2^>(control);

            if (browser != nullptr)
                return browser;
        }

        return nullptr;
    }

    String^ NormalizeUrl(String^ address)
    {
        if (String::IsNullOrWhiteSpace(address))
            return nullptr;

        address = address->Trim();

        if (!address->Contains("://") &&
            !address->StartsWith(
                "about:",
                StringComparison::OrdinalIgnoreCase))
        {
            address = "https://" + address;
        }

        Uri^ uri;

        if (Uri::TryCreate(
            address,
            UriKind::Absolute,
            uri))
        {
            if (uri->Scheme == "http" ||
                uri->Scheme == "https")
            {
                return uri->AbsoluteUri;
            }
        }

        MessageBox::Show(
            "Please enter a valid HTTP or HTTPS address.",
            "Invalid Address",
            MessageBoxButtons::OK,
            MessageBoxIcon::Warning);

        return nullptr;
    }

    WebView2^ CreateBrowser(TabPage^ tab, String^ url)
    {
        WebView2^ browser = gcnew WebView2();

        browser->Dock = DockStyle::Fill;
        browser->Tag = url;

        browser->CoreWebView2InitializationCompleted +=
            gcnew EventHandler<
                CoreWebView2InitializationCompletedEventArgs^>(
                    this,
                    &BrowserForm::Browser_Initialized);

        tab->Controls->Add(browser);

        // Initialization is asynchronous.
        browser->EnsureCoreWebView2Async();

        return browser;
    }

    void AddNewTab(String^ url)
    {
        TabPage^ tab = gcnew TabPage("Loading...");

        tabControl1->TabPages->Add(tab);
        tabControl1->SelectedTab = tab;

        CreateBrowser(tab, url);
    }

    void NavigateSelectedTab()
    {
        WebView2^ browser = GetCurrentBrowser();

        if (browser == nullptr ||
            browser->CoreWebView2 == nullptr)
            return;

        String^ url = NormalizeUrl(textBox1->Text);

        if (url == nullptr)
            return;

        browser->CoreWebView2->Navigate(url);
    }

    void UpdateCurrentTab()
    {
        WebView2^ browser = GetCurrentBrowser();

        if (browser == nullptr ||
            browser->CoreWebView2 == nullptr)
            return;

        if (browser->Source != nullptr)
            textBox1->Text = browser->Source->AbsoluteUri;

        String^ title = browser->CoreWebView2->DocumentTitle;

        if (!String::IsNullOrWhiteSpace(title))
            tabControl1->SelectedTab->Text = title;
        else if (browser->Source != nullptr)
            tabControl1->SelectedTab->Text =
                browser->Source->Host;
    }

    // Called when WebView2 initialization completes.
    System::Void Browser_Initialized(
        Object^ sender,
        CoreWebView2InitializationCompletedEventArgs^ e)
    {
        WebView2^ browser = dynamic_cast<WebView2^>(sender);

        if (browser == nullptr)
            return;

        if (!e->IsSuccess)
        {
            MessageBox::Show(
                "WebView2 initialization failed.\n" +
                (e->InitializationException == nullptr
                    ? "Check the WebView2 Runtime installation."
                    : e->InitializationException->Message),
                "WebView2 Error",
                MessageBoxButtons::OK,
                MessageBoxIcon::Error);

            return;
        }

        browser->CoreWebView2->SourceChanged +=
            gcnew EventHandler<
                CoreWebView2SourceChangedEventArgs^>(
                    this,
                    &BrowserForm::Browser_SourceChanged);

        browser->CoreWebView2->DocumentTitleChanged +=
            gcnew EventHandler(
                this,
                &BrowserForm::Browser_TitleChanged);

        browser->CoreWebView2->HistoryChanged +=
            gcnew EventHandler(
                this,
                &BrowserForm::Browser_HistoryChanged);

        String^ initialUrl = dynamic_cast<String^>(browser->Tag);

        if (!String::IsNullOrWhiteSpace(initialUrl))
            browser->CoreWebView2->Navigate(initialUrl);
    }

    System::Void Browser_SourceChanged(
        Object^ sender,
        CoreWebView2SourceChangedEventArgs^ e)
    {
        WebView2^ browser = GetCurrentBrowser();

        if (browser != nullptr &&
            browser->CoreWebView2 == sender)
        {
            UpdateCurrentTab();
        }
    }

    System::Void Browser_TitleChanged(
        Object^ sender,
        EventArgs^ e)
    {
        WebView2^ browser = GetCurrentBrowser();

        if (browser != nullptr &&
            browser->CoreWebView2 == sender)
        {
            UpdateCurrentTab();
        }
    }

    System::Void Browser_HistoryChanged(
        Object^ sender,
        EventArgs^ e)
    {
        WebView2^ browser = GetCurrentBrowser();

        if (browser == nullptr ||
            browser->CoreWebView2 == nullptr)
            return;

        button2->Enabled =
            browser->CoreWebView2->CanGoBack;

        button3->Enabled =
            browser->CoreWebView2->CanGoForward;
    }

    System::Void SelectedTab_Changed(
        Object^ sender,
        EventArgs^ e)
    {
        UpdateCurrentTab();

        WebView2^ browser = GetCurrentBrowser();

        button2->Enabled =
            browser != nullptr &&
            browser->CoreWebView2 != nullptr &&
            browser->CoreWebView2->CanGoBack;

        button3->Enabled =
            browser != nullptr &&
            browser->CoreWebView2 != nullptr &&
            browser->CoreWebView2->CanGoForward;
    }

    System::Void button1_Click(
        Object^ sender,
        EventArgs^ e)
    {
        NavigateSelectedTab();
    }

    System::Void button2_Click(
        Object^ sender,
        EventArgs^ e)
    {
        WebView2^ browser = GetCurrentBrowser();

        if (browser != nullptr &&
            browser->CoreWebView2 != nullptr &&
            browser->CoreWebView2->CanGoBack)
        {
            browser->CoreWebView2->GoBack();
        }
    }

    System::Void button3_Click(
        Object^ sender,
        EventArgs^ e)
    {
        WebView2^ browser = GetCurrentBrowser();

        if (browser != nullptr &&
            browser->CoreWebView2 != nullptr &&
            browser->CoreWebView2->CanGoForward)
        {
            browser->CoreWebView2->GoForward();
        }
    }

    System::Void button4_Click(
        Object^ sender,
        EventArgs^ e)
    {
        AddNewTab("https://www.google.com");
    }

    System::Void button5_Click(
        Object^ sender,
        EventArgs^ e)
    {
        if (tabControl1->TabPages->Count <= 1)
        {
            MessageBox::Show(
                "At least one tab must remain open.",
                "Browser",
                MessageBoxButtons::OK,
                MessageBoxIcon::Information);

            return;
        }

        TabPage^ tab = tabControl1->SelectedTab;

        tabControl1->TabPages->Remove(tab);
        delete tab;

        UpdateCurrentTab();
    }

    System::Void button6_Click(
        Object^ sender,
        EventArgs^ e)
    {
        WebView2^ browser = GetCurrentBrowser();

        if (browser != nullptr &&
            browser->CoreWebView2 != nullptr)
        {
            browser->CoreWebView2->Reload();
        }
    }

    System::Void button7_Click(
        Object^ sender,
        EventArgs^ e)
    {
        textBox1->Text = "https://www.google.com";
        NavigateSelectedTab();
    }

    System::Void textBox1_KeyDown(
        Object^ sender,
        KeyEventArgs^ e)
    {
        if (e->KeyCode == Keys::Enter)
        {
            e->SuppressKeyPress = true;
            NavigateSelectedTab();
        }
    }

    void InitializeBrowserInterface()
    {
        this->Text = "Advanced Web Browser - WebView2";
        this->StartPosition = FormStartPosition::CenterScreen;
        this->Size = Drawing::Size(1200, 800);
        this->MinimumSize = Drawing::Size(700, 450);

        textBox1 = gcnew TextBox();
        textBox1->Font = gcnew Drawing::Font("Segoe UI", 10);
        textBox1->Width = 350;

        textBox1->KeyDown +=
            gcnew KeyEventHandler(
                this,
                &BrowserForm::textBox1_KeyDown);

        button1 = gcnew Button();
        button1->Text = "Go";
        button1->AutoSize = true;

        button2 = gcnew Button();
        button2->Text = "Back";
        button2->AutoSize = true;

        button3 = gcnew Button();
        button3->Text = "Forward";
        button3->AutoSize = true;

        button4 = gcnew Button();
        button4->Text = "New Tab";
        button4->AutoSize = true;

        button5 = gcnew Button();
        button5->Text = "Close Tab";
        button5->AutoSize = true;

        button6 = gcnew Button();
        button6->Text = "Refresh";
        button6->AutoSize = true;

        button7 = gcnew Button();
        button7->Text = "Google";
        button7->AutoSize = true;

        button1->Click +=
            gcnew EventHandler(this, &BrowserForm::button1_Click);

        button2->Click +=
            gcnew EventHandler(this, &BrowserForm::button2_Click);

        button3->Click +=
            gcnew EventHandler(this, &BrowserForm::button3_Click);

        button4->Click +=
            gcnew EventHandler(this, &BrowserForm::button4_Click);

        button5->Click +=
            gcnew EventHandler(this, &BrowserForm::button5_Click);

        button6->Click +=
            gcnew EventHandler(this, &BrowserForm::button6_Click);

        button7->Click +=
            gcnew EventHandler(this, &BrowserForm::button7_Click);

        FlowLayoutPanel^ toolbar = gcnew FlowLayoutPanel();

        toolbar->Dock = DockStyle::Top;
        toolbar->Height = 42;
        toolbar->Padding = System::Windows::Forms::Padding(3);
        toolbar->WrapContents = false;

        toolbar->Controls->Add(button2);
        toolbar->Controls->Add(button3);
        toolbar->Controls->Add(button6);
        toolbar->Controls->Add(button7);
        toolbar->Controls->Add(textBox1);
        toolbar->Controls->Add(button1);
        toolbar->Controls->Add(button4);
        toolbar->Controls->Add(button5);

        tabControl1 = gcnew TabControl();
        tabControl1->Dock = DockStyle::Fill;

        tabControl1->SelectedIndexChanged +=
            gcnew EventHandler(
                this,
                &BrowserForm::SelectedTab_Changed);

        this->Controls->Add(tabControl1);
        this->Controls->Add(toolbar);

        AddNewTab("https://www.google.com");
    }

public:
    BrowserForm()
    {
        InitializeBrowserInterface();
    }
};

[STAThreadAttribute]
int main(array<String^>^ args)
{
    Application::EnableVisualStyles();

    Application::SetCompatibleTextRenderingDefault(false);

    Application::Run(gcnew BrowserForm());

    return 0;
}

